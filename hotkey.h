#pragma once
#include <QtWidgets>
#ifdef Q_OS_WIN
#include <windows.h>
class Hotkey : public QAbstractNativeEventFilter {
    QAction *action;
public:
    bool ok;
    explicit Hotkey(QAction *a) : action(a), ok(RegisterHotKey(nullptr,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,'V')) {
        if (ok) qApp->installNativeEventFilter(this);
    }
    ~Hotkey() {
        if (ok) { qApp->removeNativeEventFilter(this); UnregisterHotKey(nullptr,1); }
    }
    bool nativeEventFilter(const QByteArray &,void *data,qintptr *) override {
        auto msg=static_cast<MSG*>(data);
        if (msg->message!=WM_HOTKEY || msg->wParam!=1) return false;
        action->trigger();
        return true;
    }
};
#elif defined(Q_OS_MACOS)
#include <Carbon/Carbon.h>
class Hotkey {
    EventHotKeyRef key=nullptr;
    EventHandlerRef handler=nullptr;
    static OSStatus pressed(EventHandlerCallRef,EventRef event,void *context) {
        EventHotKeyID id{};
        GetEventParameter(event,kEventParamDirectObject,typeEventHotKeyID,nullptr,sizeof(id),nullptr,&id);
        if (id.signature!=0x474c4153) return eventNotHandledErr;
        static_cast<QAction*>(context)->trigger();
        return noErr;
    }
public:
    bool ok;
    explicit Hotkey(QAction *a) {
        EventTypeSpec spec{kEventClassKeyboard,kEventHotKeyPressed};
        ok=InstallApplicationEventHandler(pressed,1,&spec,a,&handler)==noErr &&
           RegisterEventHotKey(kVK_ANSI_V,controlKey|optionKey,{0x474c4153,1},GetApplicationEventTarget(),0,&key)==noErr;
    }
    ~Hotkey() {
        if (key) UnregisterEventHotKey(key);
        if (handler) RemoveEventHandler(handler);
    }
};
#else
struct Hotkey { explicit Hotkey(QAction*) {} bool ok=false; };
#endif
