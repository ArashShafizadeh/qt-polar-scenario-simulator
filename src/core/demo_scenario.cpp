#include "core/demo_scenario.h"

#include <array>
#include <utility>

namespace qpss {
namespace {
Target makeTarget(std::string id, std::string name, std::string color,
                  const std::vector<Vec2> &points, double stepSeconds)
{
    Target target;
    target.id = std::move(id);
    target.name = std::move(name);
    target.color = std::move(color);
    target.interpolation = InterpolationMode::CatmullRom;
    for (std::size_t i = 0; i < points.size(); ++i) {
        target.waypoints.push_back({points[i], static_cast<double>(i) * stepSeconds});
    }
    return target;
}
}

Scenario makeDemoScenario()
{
    Scenario scenario;
    scenario.name = "Harbor Approach Demo";
    scenario.updateRateHz = 60.0;
    scenario.targets = {
        makeTarget("alpha", "ALPHA-01", "#78f55b",
                   {{1.1, 1.2}, {1.7, 2.0}, {2.3, 3.0}, {3.0, 4.2}, {3.8, 5.5}}, 2.0),
        makeTarget("bravo", "BRAVO-02", "#ffbf32",
                   {{1.5, -4.7}, {2.4, -3.8}, {3.4, -3.2}, {4.2, -2.0}}, 2.4),
        makeTarget("charlie", "CHARLIE-03", "#ff5f59",
                   {{-5.0, 1.1}, {-4.0, 0.9}, {-3.1, 0.3}, {-2.0, -0.5}}, 2.2),
        makeTarget("delta", "DELTA-04", "#3fa7ff",
                   {{-2.5, 4.9}, {-2.0, 4.0}, {-1.5, 3.0}, {-0.9, 2.0}}, 2.1),
        makeTarget("echo", "ECHO-05", "#b065ff",
                   {{-1.5, -4.8}, {-1.2, -3.6}, {-0.6, -2.6}, {-0.2, -1.5}}, 2.3)
    };
    return scenario;
}

} // namespace qpss
