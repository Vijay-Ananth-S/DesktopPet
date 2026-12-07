#include "Theme.h"

#include <QGuiApplication>
#include <QStyleHints>

namespace desktoppet {

namespace {

Theme makeLight()
{
    Theme t;
    t.dark = false;
    t.window = QColor(0xFF, 0xFF, 0xFF, 250);
    t.surface = QColor(0xF5, 0xF6, 0xFA);
    t.surfaceHover = QColor(0xEE, 0xEF, 0xF6);
    t.border = QColor(0xE4, 0xE6, 0xEF);
    t.text = QColor(0x1C, 0x1F, 0x2B);
    t.muted = QColor(0x7A, 0x80, 0x94);
    t.accent = QColor(0x6D, 0x5D, 0xF6);
    t.accentSoft = QColor(0xEE, 0xEB, 0xFF);
    t.success = QColor(0x22, 0xB5, 0x73);
    t.shadow = QColor(20, 22, 40, 60);
    return t;
}

Theme makeDark()
{
    Theme t;
    t.dark = true;
    t.window = QColor(0x1E, 0x20, 0x2B, 250);
    t.surface = QColor(0x27, 0x2A, 0x37);
    t.surfaceHover = QColor(0x30, 0x33, 0x42);
    t.border = QColor(0x34, 0x37, 0x47);
    t.text = QColor(0xEC, 0xED, 0xF3);
    t.muted = QColor(0x9A, 0x9F, 0xB3);
    t.accent = QColor(0x8B, 0x7C, 0xFF);
    t.accentSoft = QColor(0x34, 0x30, 0x5C);
    t.success = QColor(0x3D, 0xD6, 0x8C);
    t.shadow = QColor(0, 0, 0, 120);
    return t;
}

}  // namespace

const Theme& Theme::current()
{
    static const Theme light = makeLight();
    static const Theme dark = makeDark();
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark) {
        return dark;
    }
#else
    Q_UNUSED(dark);  // Qt < 6.5 cannot report the system colour scheme
#endif
    return light;
}

QFont Theme::uiFont(int pixelSize, int weight)
{
    // Segoe UI Variable is the Windows 11 system font; Qt falls back to the
    // next family that exists (Segoe UI on Windows 10, Inter/sans elsewhere).
    QFont f;
    f.setFamilies({QStringLiteral("Segoe UI Variable Text"), QStringLiteral("Segoe UI"),
                   QStringLiteral("Inter"), QStringLiteral("Noto Sans"), QStringLiteral("sans-serif")});
    f.setPixelSize(pixelSize);
    f.setWeight(QFont::Weight(weight));
    f.setStyleStrategy(QFont::PreferAntialias);
    return f;
}

QString Theme::rgba(const QColor& c)
{
    return QStringLiteral("rgba(%1,%2,%3,%4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.alpha());
}

}  // namespace desktoppet
