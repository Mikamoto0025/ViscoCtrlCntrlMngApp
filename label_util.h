#ifndef LABEL_UTIL_H
#define LABEL_UTIL_H
#include "label_style.h"
#include "color_util.h"

#include <QLabel>

// bgStyle : "background-color:..." or "background-color: qlineargradient(...)"
inline void applyColorToLabel(QLabel* label, const QString& bgStyle)
{
    QString style = bgStyle;

    // 単色の場合のみ自動文字色
    if (bgStyle.contains("background-color:#")) {
        QColor bg(bgStyle.mid(bgStyle.indexOf('#'), 7));
        QColor text = autoTextColor(bg);
        style += QString("color:%1;").arg(text.name());
    }
    else {
        // 金銀グラデーション用（固定色）
        style += "color:#333333;";
    }

    // 枠線は常に固定
    style += LabelStyle::Border;

    label->setStyleSheet(style);
}

#endif // LABEL_UTIL_H
