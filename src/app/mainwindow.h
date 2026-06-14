#pragma once

#include "core/scenario.h"

#include <QElapsedTimer>
#include <QMainWindow>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSlider;
class QTableWidget;
class QTimer;

namespace qpss::widgets { class PolarView; }

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void newScenario();
    void openScenario();
    void saveScenario();
    void saveScenarioAs();
    void addTarget();
    void removeTarget();
    void duplicateTarget();
    void chooseTargetColor();
    void playPause();
    void resetPlayback();
    void tickPlayback();
    void targetSelectionChanged(int row);
    void waypointSelectionChanged(int row);
    void waypointCellChanged(int row, int column);
    void targetPropertyChanged();
    void refreshAll();

private:
    QWidget *buildLeftPanel();
    QWidget *buildRightPanel();
    QWidget *buildBottomBar();
    void createMenus();
    void applyTheme();
    void refreshTargetList();
    void refreshWaypointTable();
    void refreshTargetEditor();
    void refreshStats();
    void setScenario(qpss::Scenario scenario);
    qpss::Target *selectedTarget();
    const qpss::Target *selectedTarget() const;
    QString formatTime(double seconds) const;
    void markDirty();

    qpss::Scenario m_scenario;
    QString m_currentFile;
    bool m_dirty = false;
    bool m_playing = false;
    double m_playbackSeconds = 0.0;
    QElapsedTimer m_elapsed;

    qpss::widgets::PolarView *m_polarView = nullptr;
    QListWidget *m_targetList = nullptr;
    QTableWidget *m_waypointTable = nullptr;
    QLineEdit *m_targetName = nullptr;
    QComboBox *m_interpolation = nullptr;
    QCheckBox *m_targetVisible = nullptr;
    QCheckBox *m_targetEnabled = nullptr;
    QCheckBox *m_targetLocked = nullptr;
    QDoubleSpinBox *m_markerSize = nullptr;
    QPushButton *m_colorButton = nullptr;
    QPushButton *m_playButton = nullptr;
    QSlider *m_timeline = nullptr;
    QLabel *m_timeLabel = nullptr;
    QLabel *m_targetCount = nullptr;
    QLabel *m_waypointCount = nullptr;
    QLabel *m_distanceLabel = nullptr;
    QLabel *m_durationLabel = nullptr;
    QLabel *m_rateLabel = nullptr;
    QLabel *m_hoverLabel = nullptr;
    QTimer *m_timer = nullptr;
};
