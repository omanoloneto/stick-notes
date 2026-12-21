#pragma once

#include <QLocale>
#include <QString>

inline QString label(const char *english, const char *portuguese) {
    static const bool pt = QLocale::system().language() == QLocale::Portuguese;
    return QString::fromUtf8(pt ? portuguese : english);
}
