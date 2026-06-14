#pragma once

#include "core/scenario.h"

#include <QOpenGLWidget>
#include <QPoint>

class QMouseEvent;
class QWheelEvent;

namespace qpss::widgets {

class PolarView final : public QOpenGLWidget {
    Q_OBJECT

public:
    explicit PolarView(QWidget *parent = nullptr);

    void setScenario(Scenario *scenario);
    void setPlaybackTime(double seconds);
    void setSelectedTarget(int index);
    int selectedTarget() const;
    int selectedWaypoint() const;
    void resetView();

signals:
    void selectedTargetChanged(int index);
    void selectedWaypointChanged(int index);
    void scenarioEdited();
    void hoverChanged(double range, double bearingDegrees);

protected:
    void initializeGL() override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QPointF worldToScreen(const Vec2 &point) const;
    Vec2 screenToWorld(const QPointF &point) const;
    double pixelsPerWorldUnit() const;
    int hitWaypoint(const QPoint &position, int targetIndex) const;
    int hitTargetMarker(const QPoint &position) const;
    void drawGrid(QPainter &painter);
    void drawTargets(QPainter &painter);
    void drawCrosshair(QPainter &painter);

    Scenario *m_scenario = nullptr;
    double m_playbackTime = 0.0;
    int m_selectedTarget = -1;
    int m_selectedWaypoint = -1;
    double m_zoom = 1.0;
    Vec2 m_viewCenter;
    bool m_draggingWaypoint = false;
    bool m_panning = false;
    QPoint m_lastMouse;
    QPoint m_hoverPoint;
    bool m_hasHover = false;
};

} // namespace qpss::widgets
