#pragma once
#include <QtDBus>
#include <linux/input-event-codes.h>

// Request keyboard access only when explicitly enabled in the window.
class Portal : public QObject {
    Q_OBJECT
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString service = "org.freedesktop.portal.Desktop";
    const QString api = service + ".RemoteDesktop";
    const QString root = "/org/freedesktop/portal/desktop";
    QString session, request;
    enum Stage { Create, Select, Start, Active } stage = Create;

    void call(QString method, QVariantList args, QVariantMap options = {}) {
        auto token = "glas" + QString::number(QRandomGenerator::global()->generate());
        auto sender = bus.baseService().mid(1).replace('.', '_');
        request = root + "/request/" + sender + "/" + token;
        options.insert("handle_token", token);
        args << options;
        bus.connect(service,request,service+".Request","Response",this,SLOT(response(uint,QVariantMap)));
        auto msg = QDBusMessage::createMethodCall(service,root,api,method);
        msg.setArguments(args);
        auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(msg),this);
        connect(watcher,&QDBusPendingCallWatcher::finished,this,[this,watcher,id=request] {
            if (watcher->isError() && id==request) close();
            watcher->deleteLater();
        });
    }
    void detach() {
        if (request.isEmpty()) return;
        bus.disconnect(service,request,service+".Request","Response",this,SLOT(response(uint,QVariantMap)));
        request.clear();
    }
private slots:
    void response(uint code, QVariantMap data) {
        detach();
        if (code) return close();
        if (stage==Create) {
            session = data.value("session_handle").toString();
            if (!session.startsWith(root+"/session/")) { session.clear(); return close(); }
            bus.connect(service,session,service+".Session","Closed",this,SLOT(close()));
            stage=Select;
            call("SelectDevices",{QVariant::fromValue(QDBusObjectPath(session))},{{"types",1u}});
        } else if (stage==Select) {
            stage=Start;
            call("Start",{QVariant::fromValue(QDBusObjectPath(session)),QString()});
        } else if (stage==Start && (data.value("devices").toUInt() & 1)) {
            stage=Active;
            emit ready(true);
        } else close();
    }
public slots:
    void close() {
        if (!request.isEmpty()) {
            bus.send(QDBusMessage::createMethodCall(service,request,service+".Request","Close"));
            detach();
        }
        if (!session.isEmpty()) {
            bus.disconnect(service,session,service+".Session","Closed",this,SLOT(close()));
            bus.send(QDBusMessage::createMethodCall(service,session,service+".Session","Close"));
            session.clear();
        }
        stage=Create;
        emit ready(false);
    }
public:
    bool active() const { return stage==Active; }
    void open() {
        call("CreateSession",{},{{"session_handle_token","glas"+QString::number(QRandomGenerator::global()->generate())}});
    }
    void paste() {
        if (!active()) return;
        for (int key : {KEY_LEFTCTRL, KEY_V, -KEY_V, -KEY_LEFTCTRL}) {
            auto msg=QDBusMessage::createMethodCall(service,root,api,"NotifyKeyboardKeycode");
            msg << QDBusObjectPath(session) << QVariantMap{} << abs(key) << uint(key>0);
            bus.send(msg);
        }
    }
signals:
    void ready(bool);
};
