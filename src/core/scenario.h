#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace qpss {

struct Vec2 {
    double x = 0.0;
    double y = 0.0;
};

struct Waypoint {
    Vec2 position;
    double timeSeconds = 0.0;
};

enum class InterpolationMode {
    Linear,
    CatmullRom
};

struct Target {
    std::string id;
    std::string name;
    std::string color = "#42d6ff";
    bool enabled = true;
    bool visible = true;
    bool locked = false;
    double markerSize = 12.0;
    InterpolationMode interpolation = InterpolationMode::CatmullRom;
    std::vector<Waypoint> waypoints;
};

struct Scenario {
    int formatVersion = 1;
    std::string name = "Untitled Scenario";
    double updateRateHz = 60.0;
    std::vector<Target> targets;
};

class ScenarioMath final {
public:
    static double distance(const Vec2 &a, const Vec2 &b);
    static double pathLength(const Target &target);
    static double duration(const Target &target);
    static double duration(const Scenario &scenario);
    static std::size_t waypointCount(const Scenario &scenario);
    static Vec2 sample(const Target &target, double timeSeconds);
    static double bearingDegrees(const Vec2 &point);
    static double range(const Vec2 &point);

private:
    static Vec2 linear(const Vec2 &a, const Vec2 &b, double t);
    static Vec2 catmullRom(const Vec2 &p0, const Vec2 &p1,
                           const Vec2 &p2, const Vec2 &p3, double t);
};

} // namespace qpss
