#include "core/demo_scenario.h"
#include "core/scenario.h"

#include <cassert>
#include <cmath>
#include <iostream>

namespace {
bool near(double a, double b, double epsilon = 1e-8)
{
    return std::abs(a - b) <= epsilon;
}
}

int main()
{
    using namespace qpss;

    assert(near(ScenarioMath::distance({0.0, 0.0}, {3.0, 4.0}), 5.0));
    assert(near(ScenarioMath::bearingDegrees({0.0, 1.0}), 0.0));
    assert(near(ScenarioMath::bearingDegrees({1.0, 0.0}), 90.0));
    assert(near(ScenarioMath::bearingDegrees({0.0, -1.0}), 180.0));

    Target linear;
    linear.interpolation = InterpolationMode::Linear;
    linear.waypoints = {{{0.0, 0.0}, 0.0}, {{10.0, 0.0}, 10.0}};
    const Vec2 midpoint = ScenarioMath::sample(linear, 5.0);
    assert(near(midpoint.x, 5.0));
    assert(near(midpoint.y, 0.0));
    assert(near(ScenarioMath::pathLength(linear), 10.0));
    assert(near(ScenarioMath::duration(linear), 10.0));

    Target curved;
    curved.interpolation = InterpolationMode::CatmullRom;
    curved.waypoints = {
        {{0.0, 0.0}, 0.0},
        {{1.0, 1.0}, 1.0},
        {{2.0, 0.0}, 2.0},
        {{3.0, 1.0}, 3.0}
    };
    const Vec2 curvedSample = ScenarioMath::sample(curved, 1.5);
    assert(curvedSample.x > 1.0 && curvedSample.x < 2.0);

    const Scenario demo = makeDemoScenario();
    assert(demo.targets.size() == 5);
    assert(ScenarioMath::waypointCount(demo) == 21);
    assert(ScenarioMath::duration(demo) > 0.0);

    std::cout << "All scenario-core tests passed.\n";
    return 0;
}
