#include "CharacterLibrary.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSvgRenderer>

#include <algorithm>

namespace desktoppet {

namespace {

QPointF readPoint(const QJsonValue& value, QPointF fallback)
{
    const QJsonArray arr = value.toArray();
    if (arr.size() != 2) {
        return fallback;
    }
    return {arr.at(0).toDouble(), arr.at(1).toDouble()};
}

bool checkSvg(const QString& path, QString* error)
{
    if (!QFileInfo::exists(path)) {
        *error = QStringLiteral("missing file %1").arg(path);
        return false;
    }
    QSvgRenderer renderer(path);
    if (!renderer.isValid()) {
        *error = QStringLiteral("invalid SVG %1").arg(path);
        return false;
    }
    return true;
}

}  // namespace

bool CharacterLibrary::loadCharacter(const QString& folder, CharacterAsset* out, QString* error)
{
    QFile file(QDir(folder).filePath(QStringLiteral("character.json")));
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("cannot open %1").arg(file.fileName());
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        *error = QStringLiteral("%1: %2").arg(file.fileName(), parseError.errorString());
        return false;
    }
    const QJsonObject root = doc.object();
    const QDir dir(folder);

    CharacterAsset c;
    c.folder = dir.absolutePath();
    c.id = root.value(QStringLiteral("id")).toString(dir.dirName());
    c.name = root.value(QStringLiteral("name")).toString(c.id);
    c.species = root.value(QStringLiteral("species")).toString();
    c.order = root.value(QStringLiteral("order")).toInt(1000);

    const QJsonArray vb = root.value(QStringLiteral("viewBox")).toArray();
    if (vb.size() == 2) {
        c.viewBox = QSizeF(vb.at(0).toDouble(200), vb.at(1).toDouble(200));
    }

    const QJsonObject layers = root.value(QStringLiteral("layers")).toObject();
    auto layer = [&](const char* key, const char* fallback) {
        return dir.filePath(layers.value(QLatin1String(key)).toString(QLatin1String(fallback)));
    };
    c.tailSvg = layer("tail", "tail.svg");
    c.bodySvg = layer("body", "body.svg");
    c.headSvg = layer("head", "head.svg");
    c.headBlinkSvg = layer("headBlink", "head_blink.svg");
    c.sleepSvg = layer("sleep", "sleep.svg");
    for (const QString& svg : {c.tailSvg, c.bodySvg, c.headSvg, c.headBlinkSvg, c.sleepSvg}) {
        if (!checkSvg(svg, error)) {
            return false;
        }
    }

    const QJsonObject pivots = root.value(QStringLiteral("pivots")).toObject();
    c.tailPivot = readPoint(pivots.value(QStringLiteral("tail")), c.tailPivot);
    c.headPivot = readPoint(pivots.value(QStringLiteral("head")), c.headPivot);
    const QJsonObject motion = root.value(QStringLiteral("motion")).toObject();
    c.tailWagDegrees = motion.value(QStringLiteral("tailWagDegrees")).toDouble(c.tailWagDegrees);
    c.tailWagHz = motion.value(QStringLiteral("tailWagHz")).toDouble(c.tailWagHz);
    c.headTiltDegrees = motion.value(QStringLiteral("headTiltDegrees")).toDouble(c.headTiltDegrees);

    const QJsonObject eyes = root.value(QStringLiteral("eyes")).toObject();
    for (const QJsonValue& v : eyes.value(QStringLiteral("centers")).toArray()) {
        c.eyeCenters.push_back(readPoint(v, {}));
    }
    const QPointF radii = readPoint(eyes.value(QStringLiteral("whiteRadii")),
                                    QPointF(c.eyeWhiteRadii.width(), c.eyeWhiteRadii.height()));
    c.eyeWhiteRadii = QSizeF(radii.x(), radii.y());
    c.irisRadius = eyes.value(QStringLiteral("irisRadius")).toDouble(c.irisRadius);
    c.pupilRadius = eyes.value(QStringLiteral("pupilRadius")).toDouble(c.pupilRadius);
    c.maxPupilOffset = eyes.value(QStringLiteral("maxOffset")).toDouble(c.maxPupilOffset);
    c.irisColor = QColor(eyes.value(QStringLiteral("irisColor")).toString(QStringLiteral("#3A7D44")));
    c.pupilColor = QColor(eyes.value(QStringLiteral("pupilColor")).toString(QStringLiteral("#111111")));
    c.sleepBubbleAnchor = readPoint(root.value(QStringLiteral("sleepBubbleAnchor")), c.sleepBubbleAnchor);

    *out = c;
    return true;
}

QVector<CharacterAsset> CharacterLibrary::loadAll(const QString& assetsRoot, QStringList* errors)
{
    QVector<CharacterAsset> result;
    QDirIterator it(assetsRoot, {QStringLiteral("character.json")}, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString folder = QFileInfo(it.next()).absolutePath();
        CharacterAsset c;
        QString error;
        if (loadCharacter(folder, &c, &error)) {
            result.push_back(c);
        } else if (errors) {
            errors->push_back(error);
        }
    }
    std::sort(result.begin(), result.end(), [](const CharacterAsset& a, const CharacterAsset& b) {
        return a.order != b.order ? a.order < b.order : a.id < b.id;
    });
    return result;
}

QString CharacterLibrary::findAssetsRoot(const QString& overridePath)
{
    QStringList candidates;
    if (!overridePath.isEmpty()) {
        candidates << overridePath;
    }
    const QString envPath = qEnvironmentVariable("DESKTOPPET_ASSETS");
    if (!envPath.isEmpty()) {
        candidates << envPath;
    }
    const QString exeDir = QCoreApplication::applicationDirPath();
    candidates << exeDir + QStringLiteral("/assets")                        // build dir / portable zip
               << exeDir + QStringLiteral("/../share/desktoppet/assets");   // installed layout
#ifdef DESKTOPPET_SOURCE_ASSETS
    candidates << QStringLiteral(DESKTOPPET_SOURCE_ASSETS);                  // running from the source tree
#endif
    for (const QString& path : candidates) {
        if (QDir(path).exists()) {
            return QDir(path).absolutePath();
        }
    }
    return {};
}

}  // namespace desktoppet
