#include "paths.h"
#include <QtWidgets>
#include "speech.h"
#ifdef GLAS_PORT
#include "hotkey.h"
#else
#include "activation.h"
#include "portal.h"
#include <KGlobalAccel>
#endif

int main(int argc, char **argv) {
    if (argc==4 && QByteArray(argv[1])=="--file") {
        QCoreApplication app(argc,argv);
        Speech engine;
        engine.begin(argv[2],QFileInfo(QString::fromLocal8Bit(argv[3])).absoluteFilePath(),{});
        engine.wait();
        if (!engine.error.isEmpty()) { QTextStream(stderr)<<engine.error<<Qt::endl; return 1; }
        QTextStream(stdout)<<engine.result<<Qt::endl;
        return 0;
    }
    QApplication app(argc,argv);
    app.setApplicationName("glas");
    app.setOrganizationName("Glas");
    app.setDesktopFileName("glas");
    app.setApplicationDisplayName("Глас");
    app.setStyle("Fusion");
    QIcon logo(resources()+"glas.svg");
    app.setWindowIcon(logo);
    QSettings prefs;
#ifndef GLAS_PORT
    auto bus=QDBusConnection::sessionBus();
    if (!bus.registerService("org.local.Glas")) {
        bus.send(QDBusMessage::createMethodCall("org.local.Glas","/Window","org.local.Glas","show"));
        return 0;
    }
#endif
    class Window : public QWidget {
        void closeEvent(QCloseEvent *e) override {
            if (QSystemTrayIcon::isSystemTrayAvailable()) { hide(); e->ignore(); }
            else QApplication::quit();
        }
    } win;
#ifndef GLAS_PORT
    Activation activation;
    bus.registerObject("/Window","org.local.Glas",&activation,QDBusConnection::ExportAllSlots);
#endif
    win.resize(610,530);
    win.setWindowTitle("Глас • Диктовка");
    win.setStyleSheet(R"(
        QWidget {background:#131b23; color:#f1f5f9; font: 15px "Noto Sans";}
        QLabel#brand {font-size:26px; font-weight:700;}
        QLabel#note {color:#a1b4c5;font-size:13px;}
        QLabel#state {color:#7eeac7;font-weight:600;}
        QPushButton, QComboBox, QLineEdit, QPlainTextEdit {
            background:#202d39; border:1px solid #354452; border-radius:10px; padding:10px;}
        QPushButton:hover,QComboBox:hover {background:#304251;}
        QPushButton:disabled {color:#8694a0;}
        QPushButton#main {background:#74edc2;color:#102521;font-weight:700;border:0;padding:13px;}
        QPushButton#main:hover {background:#9df6d6;}
        QPushButton#main:disabled {background:#74998c;}
        QPlainTextEdit {font-size:18px;padding:14px;background:#19242f;}
        QProgressBar {background:#2c3944;border:none;border-radius:3px;}
        QProgressBar::chunk {background:#74edc2;border-radius:3px;}
    )");
    auto layout=new QVBoxLayout(&win);
    layout->setContentsMargins(26,22,26,22);
    layout->setSpacing(14);
    auto row=[&] {
        auto box=new QHBoxLayout;
        box->setSpacing(10);
        layout->addLayout(box);
        return box;
    };
    auto top=row();
    auto mark=new QLabel;
    mark->setPixmap(logo.pixmap(44,44));
    top->addWidget(mark);
    auto title=new QLabel("Глас");
    title->setObjectName("brand");
    top->addWidget(title);
    top->addStretch();
    auto local=new QLabel("TinyASR  •  Локально");
    local->setObjectName("note");
    top->addWidget(local);
    auto lang=new QComboBox;
    lang->addItem("Русский","ru");
    lang->addItem("English","en");
    lang->addItem("Українська","uk");
    lang->setCurrentIndex(qMax(0,lang->findData(prefs.value("language","ru"))));
    top->addWidget(lang);
    auto actions=row();
    auto record=new QPushButton;
    record->setObjectName("main");
    actions->addWidget(record,1);
    auto file=new QPushButton("Открыть аудио…");
    actions->addWidget(file);
    auto meter=new QProgressBar;
    meter->setTextVisible(false);
    meter->setFixedHeight(6);
    meter->setValue(0);
    layout->addWidget(meter);
    auto state=new QLabel("Готов к диктовке");
    state->setTextFormat(Qt::PlainText);
    state->setWordWrap(true);
    state->setObjectName("state");
    layout->addWidget(state);
    auto editor=new QPlainTextEdit;
    editor->setPlaceholderText("Начните говорить, и здесь появится текст. После записи его можно отредактировать.");
    layout->addWidget(editor,1);
    auto tools=row();
    auto copy=new QPushButton("Копировать");
    auto clear=new QPushButton("Очистить");
    auto settings=new QPushButton("Настройки");
    settings->setCheckable(true);
    tools->addWidget(copy);
    tools->addWidget(clear);
    tools->addStretch();
    tools->addWidget(settings);
    auto hints=new QLineEdit(prefs.value("terms").toString());
    hints->setPlaceholderText("Подсказки для модели — имена, названия, термины");
    hints->setMaxLength(500);
    layout->addWidget(hints);
    auto paste=new QCheckBox("Автовставка по горячей клавише (разрешение KDE)");
    layout->addWidget(paste);
    hints->hide();
    paste->hide();
    auto note=new QLabel("Диктовка копируется в буфер обмена. Закрытие окна сворачивает Глас в трей.");
    note->setObjectName("note");
    note->setWordWrap(true);
    layout->addWidget(note);
    QObject::connect(settings,&QPushButton::toggled,hints,&QWidget::setVisible);
#ifndef GLAS_PORT
    QObject::connect(settings,&QPushButton::toggled,paste,&QWidget::setVisible);
#endif
    QObject::connect(hints,&QLineEdit::editingFinished,[&]{prefs.setValue("terms",hints->text());});
    QObject::connect(lang,&QComboBox::currentIndexChanged,[&]{prefs.setValue("language",lang->currentData());});

#ifndef GLAS_PORT
    Portal portal;
    QObject::connect(paste,&QCheckBox::clicked,[&](bool on){
        if (on) {
            state->setText("Ожидаю разрешения KDE на ввод с клавиатуры");
            portal.open();
        } else portal.close();
    });
    QObject::connect(&portal,&Portal::ready,[&](bool enabled){
        paste->setChecked(enabled);
        state->setText(enabled ? "Автовставка включена до выхода из приложения" : "Автовставка выключена");
    });
#endif
    QMenu menu;
    QSystemTrayIcon tray(logo);
    tray.setToolTip("Глас");
    tray.setContextMenu(&menu);
    auto show=[&]{win.showNormal();win.raise();win.activateWindow();};
#ifndef GLAS_PORT
    QObject::connect(&activation,&Activation::requested,&win,show);
#endif
    menu.addAction("Открыть Глас",show);
    auto toggle=menu.addAction("Начать диктовку");
    menu.addSeparator();
    menu.addAction("Выйти",&app,&QCoreApplication::quit);
    QObject::connect(&tray,&QSystemTrayIcon::activated,[&](auto reason){
        if (reason==QSystemTrayIcon::Trigger) show();
    });
    tray.show();
    auto shortcut=new QAction("Начать или завершить диктовку",&win);
    shortcut->setObjectName("dictate");
    shortcut->setAutoRepeat(false);
#ifndef GLAS_PORT
    auto accel=KGlobalAccel::self();
    QList<QKeySequence> keys{QKeySequence("Meta+Alt+V")};
    accel->setDefaultShortcut(shortcut,keys);
    accel->setShortcut(shortcut,keys);
#else
    Hotkey global(shortcut);
#endif
    Speech engine;
    bool busy=false, live=false, external=false;
    auto label=[&]{
#ifdef GLAS_PORT
#ifdef Q_OS_MACOS
        QString key=global.ok ? "⌃⌥V" : "";
#else
        QString key=global.ok ? "Ctrl+Alt+V" : "";
#endif
#else
        auto key=accel->shortcut(shortcut).value(0).toString();
#endif
        QString text=busy ? (live ? "Остановить" : "Отменить") : "Начать диктовку";
        toggle->setText(text);
        if (!key.isEmpty() && (!busy || live)) text+="    "+key;
        record->setText(text);
    };
    label();
#ifndef GLAS_PORT
    QObject::connect(accel,&KGlobalAccel::globalShortcutChanged,&win,[&](QAction *a,const QKeySequence &){
        if (a==shortcut) label();
    });
#endif
    auto lock=[&](bool value){
        busy=value;
        for (auto w: QList<QWidget*>{lang,hints,copy,clear,file,paste}) w->setEnabled(!busy);
        editor->setReadOnly(busy);
        record->setEnabled(true);
        toggle->setEnabled(true);
        meter->setValue(0);
        label();
    };
    auto start=[&](QString path,bool hotkey){
        if (busy) {
            if (!live && hotkey) return;
            engine.stop();
            record->setEnabled(false);
            toggle->setEnabled(false);
            state->setText(live ? "Завершаю распознавание…" : "Отменяю…");
            return;
        }
        live=path.isEmpty();
        external=hotkey && !win.isActiveWindow();
        lock(true);
        editor->clear();
        state->setText(live ? "Идёт запись…" : "Распознаю файл…");
        tray.setToolTip(state->text());
        if (live) {
            QPixmap dot(48,48);
            dot.fill(Qt::transparent);
            QPainter p(&dot);
            p.setRenderHint(QPainter::Antialiasing);
            p.setBrush(QColor("#ff626d"));
            p.setPen(Qt::NoPen);
            p.drawEllipse(4,4,40,40);
            p.end();
            tray.setIcon(QIcon(dot));
            if (!win.isActiveWindow()) tray.showMessage("Глас","Идёт запись",QSystemTrayIcon::NoIcon,1200);
        }
        engine.begin(lang->currentData().toString(),path,hints->text());
    };
    QObject::connect(record,&QPushButton::clicked,[&]{start({},false);});
    QObject::connect(toggle,&QAction::triggered,[&]{start({},false);});
    QObject::connect(shortcut,&QAction::triggered,[&]{start({},true);});
    QObject::connect(file,&QPushButton::clicked,[&]{
        auto path=QFileDialog::getOpenFileName(&win,"Распознать аудио",{},"Аудио (*.wav *.mp3 *.ogg *.flac *.opus);;Все файлы (*)");
        if (!path.isEmpty() && !busy) start(path,false);
    });
    QObject::connect(copy,&QPushButton::clicked,[&]{
        if (editor->toPlainText().isEmpty()) return;
        app.clipboard()->setText(editor->toPlainText());
        state->setText("Текст скопирован");
    });
    QObject::connect(clear,&QPushButton::clicked,editor,&QPlainTextEdit::clear);
    QObject::connect(&engine,&Speech::level,meter,&QProgressBar::setValue);
    QObject::connect(&engine,&Speech::preview,&win,[&](QString text){
        editor->setPlainText(text);
        editor->moveCursor(QTextCursor::End);
    });
    QObject::connect(&engine,&QThread::finished,&win,[&]{
        lock(false);
        tray.setIcon(logo);
        tray.setToolTip("Глас");
        editor->setPlainText(engine.result);
        QString status=engine.error;
        if (status.isEmpty()) {
            status="Файл распознан";
            if (live) {
                auto text=engine.result;
#ifndef GLAS_PORT
                QDBusInterface klipper("org.kde.klipper","/klipper","org.kde.klipper.klipper");
                bool ok=klipper.isValid() && klipper.call("setClipboardContents",text).type()==QDBusMessage::ReplyMessage;
                if (!ok) app.clipboard()->setText(text);
                status="Текст скопирован  •  Ctrl+V";
                if (external && portal.active() && ok) {
                    status="Текст скопирован";
                    QTimer::singleShot(240,&win,[&,text]{
                        if (busy || win.isActiveWindow() || !portal.active()) return;
                        QDBusInterface clipboard("org.kde.klipper","/klipper","org.kde.klipper.klipper");
                        QDBusReply<QString> current=clipboard.call("getClipboardContents");
                        if (current.isValid() && current.value()==text) portal.paste();
                    });
                }
#else
                app.clipboard()->setText(text);
                status="Текст скопирован";
#endif
            }
        }
        state->setText(status);
        if (!win.isActiveWindow()) tray.showMessage("Глас",status,QSystemTrayIcon::NoIcon,1800);
    });
    win.show();
    return app.exec();
}
