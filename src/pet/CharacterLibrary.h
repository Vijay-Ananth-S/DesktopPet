#pragma once

// CharacterLibrary.h
// ------------------
// Discovers character folders on disk and reads their character.json files.
// Every folder below assets/ that contains a character.json is a character,
// so adding a new cat or dog means adding a folder - no C++ changes.
//
//   assets/cats/cat_01/character.json   <- metadata (name, pivots, eye positions...)
//   assets/cats/cat_01/tail.svg         <- tail layer (wags around its pivot)
//   assets/cats/cat_01/body.svg         <- body layer (breathes)
//   assets/cats/cat_01/head.svg         <- head layer, eye whites only (tilts, looks around)
//   assets/cats/cat_01/head_blink.svg   <- head with eyes closed
//   assets/cats/cat_01/sleep.svg        <- whole curled-up sleeping pose
//
// The awake pet is drawn as three separately animated layers (tail, body,
// head) so it moves like a cartoon instead of sliding a single picture.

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
    QString tailSvg;
    QString bodySvg;
    QString headSvg;
    QString headBlinkSvg;
    QString sleepSvg;

    // Animation pivots (viewBox coordinates) and motion amounts.
    QPointF tailPivot{140, 178};
    QPointF headPivot{100, 122};
    double tailWagDegrees = 10.0;
    double tailWagHz = 0.5;
    double headTiltDegrees = 4.0;

    // Eye tracking: iris and pupil are drawn by code inside the eye whites.
    QVector<QPointF> eyeCenters;
    QSizeF eyeWhiteRadii{14, 15};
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
