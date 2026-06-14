#include "qt/scenario_json.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace qpss::qt {
namespace {
QString interpolationToString(const InterpolationMode mode)
{
    return mode == InterpolationMode::Linear ? QStringLiteral("linear")
                                              : QStringLiteral("catmull-rom");
}

InterpolationMode interpolationFromString(const QString &value)
{
    return value.compare(QStringLiteral("linear"), Qt::CaseInsensitive) == 0
        ? InterpolationMode::Linear
        : InterpolationMode::CatmullRom;
}
}

bool ScenarioJson::save(const Scenario &scenario, const QString &fileName, QString *error)
{
    QJsonObject root;
    root.insert(QStringLiteral("formatVersion"), scenario.formatVersion);
    root.insert(QStringLiteral("name"), QString::fromStdString(scenario.name));
    root.insert(QStringLiteral("updateRateHz"), scenario.updateRateHz);

    QJsonArray targetArray;
    for (const auto &target : scenario.targets) {
        QJsonObject targetObject;
        targetObject.insert(QStringLiteral("id"), QString::fromStdString(target.id));
        targetObject.insert(QStringLiteral("name"), QString::fromStdString(target.name));
        targetObject.insert(QStringLiteral("color"), QString::fromStdString(target.color));
        targetObject.insert(QStringLiteral("enabled"), target.enabled);
        targetObject.insert(QStringLiteral("visible"), target.visible);
        targetObject.insert(QStringLiteral("locked"), target.locked);
        targetObject.insert(QStringLiteral("markerSize"), target.markerSize);
        targetObject.insert(QStringLiteral("interpolation"), interpolationToString(target.interpolation));

        QJsonArray waypointArray;
        for (const auto &waypoint : target.waypoints) {
            QJsonObject waypointObject;
            waypointObject.insert(QStringLiteral("x"), waypoint.position.x);
            waypointObject.insert(QStringLiteral("y"), waypoint.position.y);
            waypointObject.insert(QStringLiteral("timeSeconds"), waypoint.timeSeconds);
            waypointArray.append(waypointObject);
        }
        targetObject.insert(QStringLiteral("waypoints"), waypointArray);
        targetArray.append(targetObject);
    }
    root.insert(QStringLiteral("targets"), targetArray);

    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

bool ScenarioJson::load(const QString &fileName, Scenario *scenario, QString *error)
{
    if (!scenario) {
        if (error) *error = QStringLiteral("Scenario output pointer is null.");
        return false;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }

    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) *error = parseError.errorString();
        return false;
    }

    const auto root = document.object();
    Scenario result;
    result.formatVersion = root.value(QStringLiteral("formatVersion")).toInt(1);
    result.name = root.value(QStringLiteral("name")).toString(QStringLiteral("Untitled Scenario")).toStdString();
    result.updateRateHz = root.value(QStringLiteral("updateRateHz")).toDouble(60.0);

    const auto targetArray = root.value(QStringLiteral("targets")).toArray();
    for (const auto &targetValue : targetArray) {
        if (!targetValue.isObject()) continue;
        const auto targetObject = targetValue.toObject();
        Target target;
        target.id = targetObject.value(QStringLiteral("id")).toString().toStdString();
        target.name = targetObject.value(QStringLiteral("name")).toString(QStringLiteral("Target")).toStdString();
        target.color = targetObject.value(QStringLiteral("color")).toString(QStringLiteral("#42d6ff")).toStdString();
        target.enabled = targetObject.value(QStringLiteral("enabled")).toBool(true);
        target.visible = targetObject.value(QStringLiteral("visible")).toBool(true);
        target.locked = targetObject.value(QStringLiteral("locked")).toBool(false);
        target.markerSize = targetObject.value(QStringLiteral("markerSize")).toDouble(12.0);
        target.interpolation = interpolationFromString(targetObject.value(QStringLiteral("interpolation")).toString());

        const auto waypointArray = targetObject.value(QStringLiteral("waypoints")).toArray();
        for (const auto &waypointValue : waypointArray) {
            if (!waypointValue.isObject()) continue;
            const auto waypointObject = waypointValue.toObject();
            target.waypoints.push_back({
                {waypointObject.value(QStringLiteral("x")).toDouble(),
                 waypointObject.value(QStringLiteral("y")).toDouble()},
                waypointObject.value(QStringLiteral("timeSeconds")).toDouble()
            });
        }
        if (target.id.empty()) {
            target.id = "target-" + std::to_string(result.targets.size() + 1);
        }
        result.targets.push_back(std::move(target));
    }

    *scenario = std::move(result);
    return true;
}

} // namespace qpss::qt
