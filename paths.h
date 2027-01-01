#pragma once
#include <QCoreApplication>
inline QString resources() {
#ifdef Q_OS_MACOS
    return QCoreApplication::applicationDirPath()+"/../Resources/";
#elif defined(Q_OS_WIN)
    return QCoreApplication::applicationDirPath()+"/";
#else
    return QCoreApplication::applicationDirPath()+"/../";
#endif
}
