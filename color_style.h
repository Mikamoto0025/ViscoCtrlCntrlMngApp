#ifndef COLOR_STYLE_H
#define COLOR_STYLE_H
#pragma once
#include <QMap>
#include <QString>
#include "color_def.h"

namespace ColorStyle {

// 背景用（ラベル・ボタン共通）
inline QMap<PrintColor, QString> backgroundStyle = {
    { PrintColor::Cyan,    "background-color:#00B7EB;" },
    { PrintColor::Magenta, "background-color:#E4007F;" },
    { PrintColor::Yellow,  "background-color:#FFF100;" },
    { PrintColor::Black,   "background-color:#000000;" },
    { PrintColor::White,   "background-color:#FFFFFF;" },
    { PrintColor::Red,     "background-color:#E60012;" },
    { PrintColor::Green,   "background-color:#009944;" },
    { PrintColor::Blue,    "background-color:#0068B7;" },
    { PrintColor::Orange,  "background-color:#F39800;" },
    { PrintColor::Purple,  "background-color:#8F2E90;" },
    { PrintColor::Brown,   "background-color:#8B4513;" },
    { PrintColor::Gray,    "background-color:#888888;" },

    // 金・銀（グラデーション）
    { PrintColor::Gold,
     "background-color: qlineargradient("
     "x1:0,y1:0,x2:1,y2:1,"
     "stop:0 #FFF2B2,"
     "stop:0.5 #D4AF37,"
     "stop:1 #8C6B1F);" },

    { PrintColor::Silver,
     "background-color: qlineargradient("
     "x1:0,y1:0,x2:1,y2:1,"
     "stop:0 #F5F5F5,"
     "stop:0.5 #C0C0C0,"
     "stop:1 #8A8A8A);" }
};

}

#endif // COLOR_STYLE_H
