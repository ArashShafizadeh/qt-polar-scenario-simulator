#pragma once

#include "core/scenario.h"

#include <QString>

namespace qpss::qt {

class ScenarioJson final {
public:
    static bool save(const Scenario &scenario, const QString &fileName, QString *error = nullptr);
    static bool load(const QString &fileName, Scenario *scenario, QString *error = nullptr);
};

} // namespace qpss::qt
