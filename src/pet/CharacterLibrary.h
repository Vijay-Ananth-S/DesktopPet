#pragma once

// CharacterLibrary.h
// ------------------
// Discovers character folders on disk and reads their character.json files.
// Every folder below assets/ that contains a character.json is a character,
// so adding a new cat or dog means adding a folder - no C++ changes.
//
//   assets/cats/cat_01/character.json   <- metadata (name, eye positions...)
//   assets/cats/cat_01/awake.svg        <- idle frame (eye whites, no pupils)
//   assets/cats/cat_01/blink.svg        <- eyes closed while awake
//   assets/cats/cat_01/sleep.svg        <- sleeping pose

#include <QColor>
#include <QPointF>
#include <QSizeF>
#include <QString>
#include <QStringList>
#include <QVector>

namespace desktoppet {

struct CharacterAsset {
    QString id;        // stable identifier, e.g. "cat_01" (saved in settings later)
    QString name;      // display name, e.g. "Mochi"
    QString species;   // "cat" or "dog"
    int order = 0;     // position in the rotation
    QString folder;    // absolute folder path

    QSizeF viewBox{200, 200};  // coordinate system used by the SVGs and the JSON
    QString awakeSvg;
    QString blinkSvg;
    QString sleepSvg;

    // Eye tracking: pupils are drawn by code on top of the awake frame.
    QVector<QPointF> eyeCenters;
    double irisRadius = 8.0;
    double pupilRadius = 4.0;
    double maxPupilOffset = 3.0;
    QColor irisColor{Qt::darkGreen};
    QColor pupilColor{Qt::black};

    QPointF sleepBubbleAnchor{100, 100};  // where the "z"s start
};

class CharacterLibrary {
public:
    // Load every character below `assetsRoot`, sorted by (order, id).
    // Problems with individual characters are reported in `errors` and that
    // character is skipped; the rest still load.
    static QVector<CharacterAsset> loadAll(const QString& assetsRoot, QStringList* errors = nullptr);

    // Parse one character folder. Returns false and fills `error` on failure.
    static bool loadCharacter(const QString& folder, CharacterAsset* out, QString* error);

    // Locate the assets folder: explicit override, next to the executable,
    // the install layout (../share/desktoppet/assets) or the source tree.
    static QString findAssetsRoot(const QString& overridePath = {});
};

}  // namespace desktoppet
