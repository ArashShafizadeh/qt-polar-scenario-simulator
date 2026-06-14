#include "core/scenario.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace qpss {
namespace {
constexpr double kPi = 3.14159265358979323846;
}

double ScenarioMath::distance(const Vec2 &a, const Vec2 &b)
{
    return std::hypot(b.x - a.x, b.y - a.y);
}

double ScenarioMath::pathLength(const Target &target)
{
    double total = 0.0;
    for (std::size_t i = 1; i < target.waypoints.size(); ++i) {
        total += distance(target.waypoints[i - 1].position,
                          target.waypoints[i].position);
    }
    return total;
}

double ScenarioMath::duration(const Target &target)
{
    if (target.waypoints.empty()) {
        return 0.0;
    }
    return std::max(0.0, target.waypoints.back().timeSeconds);
}

double ScenarioMath::duration(const Scenario &scenario)
{
    double result = 0.0;
    for (const auto &target : scenario.targets) {
        result = std::max(result, duration(target));
    }
    return result;
}

std::size_t ScenarioMath::waypointCount(const Scenario &scenario)
{
    std::size_t count = 0;
    for (const auto &target : scenario.targets) {
        count += target.waypoints.size();
    }
    return count;
}

Vec2 ScenarioMath::sample(const Target &target, const double timeSeconds)
{
    if (target.waypoints.empty()) {
        return {};
    }
    if (target.waypoints.size() == 1 || timeSeconds <= target.waypoints.front().timeSeconds) {
        return target.waypoints.front().position;
    }
    if (timeSeconds >= target.waypoints.back().timeSeconds) {
        return target.waypoints.back().position;
    }

    std::size_t right = 1;
    while (right < target.waypoints.size()
           && target.waypoints[right].timeSeconds < timeSeconds) {
        ++right;
    }
    right = std::min(right, target.waypoints.size() - 1);
    const std::size_t left = right - 1;

    const auto &a = target.waypoints[left];
    const auto &b = target.waypoints[right];
    const double interval = std::max(b.timeSeconds - a.timeSeconds,
                                     std::numeric_limits<double>::epsilon());
    const double t = std::clamp((timeSeconds - a.timeSeconds) / interval, 0.0, 1.0);

    if (target.interpolation == InterpolationMode::Linear || target.waypoints.size() < 3) {
        return linear(a.position, b.position, t);
    }

    const std::size_t i0 = left == 0 ? left : left - 1;
    const std::size_t i3 = std::min(right + 1, target.waypoints.size() - 1);
    return catmullRom(target.waypoints[i0].position,
                      a.position,
                      b.position,
                      target.waypoints[i3].position,
                      t);
}

double ScenarioMath::bearingDegrees(const Vec2 &point)
{
    double degrees = std::atan2(point.x, point.y) * 180.0 / kPi;
    if (degrees < 0.0) {
        degrees += 360.0;
    }
    return degrees;
}

double ScenarioMath::range(const Vec2 &point)
{
    return std::hypot(point.x, point.y);
}

Vec2 ScenarioMath::linear(const Vec2 &a, const Vec2 &b, const double t)
{
    return {a.x + (b.x - a.x) * t,
            a.y + (b.y - a.y) * t};
}

Vec2 ScenarioMath::catmullRom(const Vec2 &p0, const Vec2 &p1,
                              const Vec2 &p2, const Vec2 &p3,
                              const double t)
{
    const double t2 = t * t;
    const double t3 = t2 * t;
    auto interpolate = [t, t2, t3](double a, double b, double c, double d) {
        return 0.5 * ((2.0 * b)
            + (-a + c) * t
            + (2.0 * a - 5.0 * b + 4.0 * c - d) * t2
            + (-a + 3.0 * b - 3.0 * c + d) * t3);
    };
    return {interpolate(p0.x, p1.x, p2.x, p3.x),
            interpolate(p0.y, p1.y, p2.y, p3.y)};
}

} // namespace qpss
