#ifndef COLOR_UTIL_H
#define COLOR_UTIL_H
#pragma once
#include <QColor>

// 背景色から自動で文字色を決定
inline QColor autoTextColor(const QColor& bg)
{
    // YIQ 輝度計算
    int yiq = (bg.red()   * 299 +
               bg.green() * 587 +
               bg.blue()  * 114) / 1000;

    // 暗い背景 → 白文字
    // 明るい背景 → 濃いグレー
    return (yiq < 140)
               ? QColor(Qt::white)
               : QColor(60, 60, 60);
}

inline QColor darkerColor(const QColor& c, qreal factor = 0.57)
{
    return QColor(
        qBound(0, int(c.red()   * factor), 255),
        qBound(0, int(c.green() * factor), 255),
        qBound(0, int(c.blue()  * factor), 255)
        );
}

inline bool isGoldStyle(const QString& style)
{
    return style.contains("#D4AF37", Qt::CaseInsensitive) ||
           style.contains("Gold", Qt::CaseInsensitive);
}

inline bool isSilverStyle(const QString& style)
{
    return style.contains("#C0C0C0", Qt::CaseInsensitive) ||
           style.contains("Silver", Qt::CaseInsensitive);
}

#endif // COLOR_UTIL_H
