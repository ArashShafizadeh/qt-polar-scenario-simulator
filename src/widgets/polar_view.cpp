#include "widgets/polar_view.h"

#include <QMouseEvent>
#include <QLineF>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace qpss::widgets {
namespace {
constexpr double kPi = 3.14159265358979323846;
QColor colorOf(const Target &target)
{
    const QColor color(QString::fromStdString(target.color));
    return color.isValid() ? color : QColor(QStringLiteral("#42d6ff"));
}
}

PolarView::PolarView(QWidget *parent)
    : QOpenGLWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(600, 600);
}

void PolarView::setScenario(Scenario *scenario)
{
    m_scenario = scenario;
    if (!m_scenario || m_scenario->targets.empty()) {
        m_selectedTarget = -1;
    } else if (m_selectedTarget < 0 || m_selectedTarget >= static_cast<int>(m_scenario->targets.size())) {
        m_selectedTarget = 0;
    }
    m_selectedWaypoint = -1;
    update();
}

void PolarView::setPlaybackTime(const double seconds)
{
    m_playbackTime = seconds;
    update();
}

void PolarView::setSelectedTarget(const int index)
{
    m_selectedTarget = index;
    m_selectedWaypoint = -1;
    update();
}

int PolarView::selectedTarget() const { return m_selectedTarget; }
int PolarView::selectedWaypoint() const { return m_selectedWaypoint; }

void PolarView::resetView()
{
    m_zoom = 1.0;
    m_viewCenter = {};
    update();
}

void PolarView::initializeGL()
{
}

void PolarView::paintGL()
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QLinearGradient background(rect().topLeft(), rect().bottomRight());
    background.setColorAt(0.0, QColor(QStringLiteral("#06111f")));
    background.setColorAt(0.55, QColor(QStringLiteral("#071827")));
    background.setColorAt(1.0, QColor(QStringLiteral("#03101c")));
    painter.fillRect(rect(), background);

    drawGrid(painter);
    drawTargets(painter);
    drawCrosshair(painter);

    painter.setPen(QColor(125, 231, 255, 210));
    painter.setFont(QFont(QStringLiteral("Segoe UI"), 9));
    painter.drawText(QRect(14, 12, width() - 28, 22), Qt::AlignLeft,
                     QStringLiteral("POLAR SCENARIO VIEW  •  Wheel: zoom  •  Middle-drag: pan  •  Double-click: add waypoint  •  Right-click: remove"));
}

double PolarView::pixelsPerWorldUnit() const
{
    const double radiusPixels = 0.44 * static_cast<double>(std::min(width(), height()));
    constexpr double baseRadius = 6.0;
    return radiusPixels / baseRadius * m_zoom;
}

QPointF PolarView::worldToScreen(const Vec2 &point) const
{
    const double scale = pixelsPerWorldUnit();
    const QPointF center(width() / 2.0, height() / 2.0);
    return {center.x() + (point.x - m_viewCenter.x) * scale,
            center.y() - (point.y - m_viewCenter.y) * scale};
}

Vec2 PolarView::screenToWorld(const QPointF &point) const
{
    const double scale = pixelsPerWorldUnit();
    const QPointF center(width() / 2.0, height() / 2.0);
    return {m_viewCenter.x + (point.x() - center.x()) / scale,
            m_viewCenter.y - (point.y() - center.y()) / scale};
}

void PolarView::drawGrid(QPainter &painter)
{
    const QPointF origin = worldToScreen({0.0, 0.0});
    const double scale = pixelsPerWorldUnit();

    painter.save();
    painter.setPen(QPen(QColor(27, 112, 143, 115), 1.0));
    for (int ring = 1; ring <= 6; ++ring) {
        const double radius = scale * ring;
        painter.drawEllipse(origin, radius, radius);
    }

    painter.setFont(QFont(QStringLiteral("Segoe UI"), 8));
    for (int degrees = 0; degrees < 360; degrees += 15) {
        const double radians = degrees * kPi / 180.0;
        const QPointF endpoint(origin.x() + std::sin(radians) * scale * 6.0,
                               origin.y() - std::cos(radians) * scale * 6.0);
        const bool major = degrees % 45 == 0;
        painter.setPen(QPen(major ? QColor(48, 158, 189, 155)
                                  : QColor(25, 91, 119, 80),
                            major ? 1.25 : 0.75,
                            major ? Qt::SolidLine : Qt::DashLine));
        painter.drawLine(origin, endpoint);

        if (major) {
            const QPointF labelPoint(origin.x() + std::sin(radians) * scale * 6.45,
                                     origin.y() - std::cos(radians) * scale * 6.45);
            painter.setPen(QColor(174, 220, 239));
            painter.drawText(QRectF(labelPoint.x() - 24, labelPoint.y() - 10, 48, 20),
                             Qt::AlignCenter,
                             QStringLiteral("%1°").arg(degrees, 3, 10, QLatin1Char('0')));
        }
    }

    painter.setPen(QPen(QColor(62, 214, 232, 180), 1.3));
    painter.drawEllipse(origin, 9.0, 9.0);
    painter.drawLine(origin + QPointF(-15, 0), origin + QPointF(15, 0));
    painter.drawLine(origin + QPointF(0, -15), origin + QPointF(0, 15));

    for (int ring = 1; ring <= 6; ++ring) {
        const QPointF label = worldToScreen({0.0, static_cast<double>(ring)});
        painter.setPen(QColor(79, 176, 199, 190));
        painter.drawText(label + QPointF(7, 4), QStringLiteral("%1 km").arg(ring));
    }
    painter.restore();
}

void PolarView::drawTargets(QPainter &painter)
{
    if (!m_scenario) return;

    for (std::size_t targetIndex = 0; targetIndex < m_scenario->targets.size(); ++targetIndex) {
        auto &target = m_scenario->targets[targetIndex];
        if (!target.visible || target.waypoints.empty()) continue;

        const QColor color = colorOf(target);
        const bool selected = static_cast<int>(targetIndex) == m_selectedTarget;

        QPainterPath path;
        const double duration = std::max(ScenarioMath::duration(target), 0.001);
        constexpr int sampleCount = 100;
        for (int sampleIndex = 0; sampleIndex <= sampleCount; ++sampleIndex) {
            const double time = duration * sampleIndex / sampleCount;
            const QPointF point = worldToScreen(ScenarioMath::sample(target, time));
            if (sampleIndex == 0) path.moveTo(point);
            else path.lineTo(point);
        }

        painter.save();
        painter.setPen(QPen(QColor(color.red(), color.green(), color.blue(), 80), selected ? 8.0 : 5.0));
        painter.drawPath(path);
        painter.setPen(QPen(color, selected ? 2.6 : 1.8, Qt::DashLine));
        painter.drawPath(path);

        for (std::size_t waypointIndex = 0; waypointIndex < target.waypoints.size(); ++waypointIndex) {
            const QPointF point = worldToScreen(target.waypoints[waypointIndex].position);
            const bool waypointSelected = selected && static_cast<int>(waypointIndex) == m_selectedWaypoint;
            painter.setPen(QPen(waypointSelected ? Qt::white : color, waypointSelected ? 3.0 : 1.8));
            painter.setBrush(QColor(4, 22, 37, 235));
            const double radius = waypointSelected ? 7.0 : 5.0;
            painter.drawEllipse(point, radius, radius);
        }

        const Vec2 moving = ScenarioMath::sample(target, m_playbackTime);
        const QPointF marker = worldToScreen(moving);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(color.red(), color.green(), color.blue(), 42));
        painter.drawEllipse(marker, 24.0, 24.0);
        painter.setBrush(QColor(color.red(), color.green(), color.blue(), 100));
        painter.drawEllipse(marker, 16.0, 16.0);
        painter.setPen(QPen(color, 3.0));
        painter.setBrush(QColor(QStringLiteral("#071827")));
        painter.drawEllipse(marker, target.markerSize / 2.0, target.markerSize / 2.0);
        painter.setPen(QColor(230, 248, 255));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 8, QFont::DemiBold));
        painter.drawText(marker + QPointF(12, -10), QString::fromStdString(target.name));
        painter.restore();
    }
}

void PolarView::drawCrosshair(QPainter &painter)
{
    if (!m_hasHover) return;
    painter.save();
    painter.setPen(QPen(QColor(73, 220, 255, 125), 1.0, Qt::DashLine));
    painter.drawLine(QPoint(0, m_hoverPoint.y()), QPoint(width(), m_hoverPoint.y()));
    painter.drawLine(QPoint(m_hoverPoint.x(), 0), QPoint(m_hoverPoint.x(), height()));
    const Vec2 world = screenToWorld(m_hoverPoint);
    const QString text = QStringLiteral("R %1 km   BRG %2°")
        .arg(ScenarioMath::range(world), 0, 'f', 2)
        .arg(ScenarioMath::bearingDegrees(world), 0, 'f', 1);
    const QRect labelRect(m_hoverPoint + QPoint(12, 12), QSize(150, 26));
    painter.setBrush(QColor(6, 22, 38, 230));
    painter.setPen(QColor(55, 172, 211));
    painter.drawRoundedRect(labelRect, 7, 7);
    painter.setPen(QColor(203, 237, 250));
    painter.drawText(labelRect, Qt::AlignCenter, text);
    painter.restore();
}

int PolarView::hitWaypoint(const QPoint &position, const int targetIndex) const
{
    if (!m_scenario || targetIndex < 0 || targetIndex >= static_cast<int>(m_scenario->targets.size())) return -1;
    const auto &target = m_scenario->targets[static_cast<std::size_t>(targetIndex)];
    for (std::size_t i = 0; i < target.waypoints.size(); ++i) {
        if (QLineF(position, worldToScreen(target.waypoints[i].position)).length() <= 12.0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int PolarView::hitTargetMarker(const QPoint &position) const
{
    if (!m_scenario) return -1;
    for (std::size_t i = 0; i < m_scenario->targets.size(); ++i) {
        const auto &target = m_scenario->targets[i];
        if (!target.visible || target.waypoints.empty()) continue;
        if (QLineF(position, worldToScreen(ScenarioMath::sample(target, m_playbackTime))).length() <= 18.0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void PolarView::mousePressEvent(QMouseEvent *event)
{
    m_lastMouse = event->pos();
    if (event->button() == Qt::MiddleButton) {
        m_panning = true;
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton) {
        const int waypoint = hitWaypoint(event->pos(), m_selectedTarget);
        if (waypoint >= 0) {
            m_selectedWaypoint = waypoint;
            const bool locked = m_scenario && m_selectedTarget >= 0
                ? m_scenario->targets[static_cast<std::size_t>(m_selectedTarget)].locked
                : true;
            m_draggingWaypoint = !locked;
            emit selectedWaypointChanged(waypoint);
            update();
            return;
        }
        const int target = hitTargetMarker(event->pos());
        if (target >= 0) {
            m_selectedTarget = target;
            m_selectedWaypoint = -1;
            emit selectedTargetChanged(target);
            update();
            return;
        }
    }

    if (event->button() == Qt::RightButton) {
        const int waypoint = hitWaypoint(event->pos(), m_selectedTarget);
        if (waypoint >= 0 && m_scenario && m_selectedTarget >= 0) {
            auto &target = m_scenario->targets[static_cast<std::size_t>(m_selectedTarget)];
            if (!target.locked && target.waypoints.size() > 1) {
                target.waypoints.erase(target.waypoints.begin() + waypoint);
                m_selectedWaypoint = -1;
                emit selectedWaypointChanged(-1);
                emit scenarioEdited();
                update();
            }
        }
    }
}

void PolarView::mouseMoveEvent(QMouseEvent *event)
{
    m_hoverPoint = event->pos();
    m_hasHover = true;
    const Vec2 hover = screenToWorld(event->pos());
    emit hoverChanged(ScenarioMath::range(hover), ScenarioMath::bearingDegrees(hover));

    if (m_panning) {
        const Vec2 before = screenToWorld(m_lastMouse);
        const Vec2 after = screenToWorld(event->pos());
        m_viewCenter.x += before.x - after.x;
        m_viewCenter.y += before.y - after.y;
        m_lastMouse = event->pos();
    } else if (m_draggingWaypoint && m_scenario && m_selectedTarget >= 0 && m_selectedWaypoint >= 0) {
        auto &target = m_scenario->targets[static_cast<std::size_t>(m_selectedTarget)];
        target.waypoints[static_cast<std::size_t>(m_selectedWaypoint)].position = screenToWorld(event->pos());
        emit scenarioEdited();
    }
    update();
}

void PolarView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton) {
        m_panning = false;
        unsetCursor();
    }
    if (event->button() == Qt::LeftButton) {
        m_draggingWaypoint = false;
    }
}

void PolarView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (!m_scenario || m_selectedTarget < 0 || m_selectedTarget >= static_cast<int>(m_scenario->targets.size())) return;
    auto &target = m_scenario->targets[static_cast<std::size_t>(m_selectedTarget)];
    if (target.locked) return;
    const double time = target.waypoints.empty() ? 0.0 : target.waypoints.back().timeSeconds + 2.0;
    target.waypoints.push_back({screenToWorld(event->pos()), time});
    m_selectedWaypoint = static_cast<int>(target.waypoints.size() - 1);
    emit selectedWaypointChanged(m_selectedWaypoint);
    emit scenarioEdited();
    update();
}

void PolarView::wheelEvent(QWheelEvent *event)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF cursorPosition = event->position();
#else
    const QPointF cursorPosition = event->posF();
#endif
    const Vec2 before = screenToWorld(cursorPosition);
    const double factor = event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
    m_zoom = std::clamp(m_zoom * factor, 0.45, 8.0);
    const Vec2 after = screenToWorld(cursorPosition);
    m_viewCenter.x += before.x - after.x;
    m_viewCenter.y += before.y - after.y;
    update();
    event->accept();
}

} // namespace qpss::widgets
