#pragma once

// Theme.h
// -------
// One place for the app's colours, fonts and corner radii, so every window
// looks like part of the same product. Follows Windows' light/dark setting
// (Qt 6.5+) and falls back to light on older Qt versions.

#include <QColor>
#include <QFont>
#include <QString>

namespace desktoppet {

struct Theme {
    bool dark = false;
    QColor window;       // card background
    QColor surface;      // inputs, list rows
    QColor surfaceHover;
    QColor border;
    QColor text;
    QColor muted;
    QColor accent;       // buttons, ticks, progress
    QColor accentSoft;   // pill backgrounds
    QColor success;
    QColor shadow;
    int radius = 16;

    static const Theme& current();
    static QFont uiFont(int pixelSize, int weight = QFont::Normal);
    static QString rgba(const QColor& c);  // "rgba(r,g,b,a)" for style sheets
};

}  // namespace desktoppet
