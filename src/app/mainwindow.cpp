#include "app/mainwindow.h"

#include "core/demo_scenario.h"
#include "qt/scenario_json.h"
#include "widgets/polar_view.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QIcon>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QKeySequence>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSlider>
#include <QSplitter>
#include <QStatusBar>
#include <QTableWidget>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
QFrame *card(const QString &title)
{
    auto *frame = new QFrame();
    frame->setObjectName(QStringLiteral("card"));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(9);
    auto *label = new QLabel(title);
    label->setObjectName(QStringLiteral("cardTitle"));
    layout->addWidget(label);
    return frame;
}

QLabel *metricLabel(const QString &value)
{
    auto *label = new QLabel(value);
    label->setObjectName(QStringLiteral("metricValue"));
    return label;
}

QString makeTargetId()
{
    return QStringLiteral("target-%1").arg(QRandomGenerator::global()->generate(), 8, 16, QLatin1Char('0'));
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_scenario(qpss::makeDemoScenario())
    , m_polarView(new qpss::widgets::PolarView())
    , m_targetList(new QListWidget())
    , m_waypointTable(new QTableWidget())
    , m_targetName(new QLineEdit())
    , m_interpolation(new QComboBox())
    , m_targetVisible(new QCheckBox(QStringLiteral("Visible")))
    , m_targetEnabled(new QCheckBox(QStringLiteral("Enabled")))
    , m_targetLocked(new QCheckBox(QStringLiteral("Lock editing")))
    , m_markerSize(new QDoubleSpinBox())
    , m_colorButton(new QPushButton(QStringLiteral("Choose color")))
    , m_playButton(new QPushButton(QStringLiteral("▶ Play")))
    , m_timeline(new QSlider(Qt::Horizontal))
    , m_timeLabel(new QLabel(QStringLiteral("00:00 / 00:00")))
    , m_targetCount(metricLabel(QStringLiteral("0")))
    , m_waypointCount(metricLabel(QStringLiteral("0")))
    , m_distanceLabel(metricLabel(QStringLiteral("0.0 km")))
    , m_durationLabel(metricLabel(QStringLiteral("00:00")))
    , m_rateLabel(metricLabel(QStringLiteral("60 FPS")))
    , m_hoverLabel(new QLabel(QStringLiteral("R 0.00 km   BRG 000.0°")))
    , m_timer(new QTimer(this))
{
    setWindowTitle(QStringLiteral("Qt Polar Scenario Simulator"));
    resize(1560, 940);
    setMinimumSize(1180, 720);

    createMenus();

    auto *toolbar = addToolBar(QStringLiteral("Scenario"));
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolbar->addAction(QStringLiteral("New"), this, &MainWindow::newScenario);
    toolbar->addAction(QStringLiteral("Open"), this, &MainWindow::openScenario);
    toolbar->addAction(QStringLiteral("Save"), this, &MainWindow::saveScenario);
    toolbar->addSeparator();
    toolbar->addAction(QStringLiteral("Add Target"), this, &MainWindow::addTarget);
    toolbar->addAction(QStringLiteral("Duplicate"), this, &MainWindow::duplicateTarget);
    toolbar->addAction(QStringLiteral("Remove"), this, &MainWindow::removeTarget);
    toolbar->addSeparator();
    toolbar->addWidget(m_playButton);
    auto *resetButton = new QPushButton(QStringLiteral("↻ Reset"));
    toolbar->addWidget(resetButton);

    auto *central = new QWidget();
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(12, 10, 12, 12);
    root->setSpacing(10);

    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(buildLeftPanel());
    splitter->addWidget(m_polarView);
    splitter->addWidget(buildRightPanel());
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setStretchFactor(2, 0);
    splitter->setSizes({270, 880, 360});
    root->addWidget(splitter, 1);
    root->addWidget(buildBottomBar());
    setCentralWidget(central);

    m_interpolation->addItems({QStringLiteral("Catmull-Rom"), QStringLiteral("Linear")});
    m_markerSize->setRange(6.0, 32.0);
    m_markerSize->setValue(12.0);
    m_markerSize->setSuffix(QStringLiteral(" px"));
    m_markerSize->setKeyboardTracking(false);

    m_waypointTable->setColumnCount(4);
    m_waypointTable->setHorizontalHeaderLabels({QStringLiteral("#"), QStringLiteral("X (km)"),
                                                 QStringLiteral("Y (km)"), QStringLiteral("Time (s)")});
    m_waypointTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_waypointTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_waypointTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_waypointTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_waypointTable->verticalHeader()->hide();
    m_waypointTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_waypointTable->setAlternatingRowColors(true);

    connect(m_playButton, &QPushButton::clicked, this, &MainWindow::playPause);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::resetPlayback);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::tickPlayback);
    connect(m_targetList, &QListWidget::currentRowChanged, this, &MainWindow::targetSelectionChanged);
    connect(m_waypointTable, &QTableWidget::currentCellChanged, this,
            [this](int row, int, int, int) { waypointSelectionChanged(row); });
    connect(m_waypointTable, &QTableWidget::cellChanged, this, &MainWindow::waypointCellChanged);
    connect(m_targetName, &QLineEdit::editingFinished, this, &MainWindow::targetPropertyChanged);
    connect(m_interpolation, qOverload<int>(&QComboBox::currentIndexChanged), this, &MainWindow::targetPropertyChanged);
    connect(m_targetVisible, &QCheckBox::toggled, this, &MainWindow::targetPropertyChanged);
    connect(m_targetEnabled, &QCheckBox::toggled, this, &MainWindow::targetPropertyChanged);
    connect(m_targetLocked, &QCheckBox::toggled, this, &MainWindow::targetPropertyChanged);
    connect(m_markerSize, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &MainWindow::targetPropertyChanged);
    connect(m_colorButton, &QPushButton::clicked, this, &MainWindow::chooseTargetColor);
    connect(m_timeline, &QSlider::valueChanged, this, [this](int value) {
        if (m_timeline->isSliderDown() || !m_playing) {
            const double duration = qpss::ScenarioMath::duration(m_scenario);
            m_playbackSeconds = duration * value / 1000.0;
            m_polarView->setPlaybackTime(m_playbackSeconds);
            refreshStats();
        }
    });
    connect(m_polarView, &qpss::widgets::PolarView::selectedTargetChanged,
            this, [this](int row) {
                m_targetList->setCurrentRow(row);
            });
    connect(m_polarView, &qpss::widgets::PolarView::selectedWaypointChanged,
            this, [this](int row) {
                if (row >= 0) m_waypointTable->selectRow(row);
                else m_waypointTable->clearSelection();
            });
    connect(m_polarView, &qpss::widgets::PolarView::scenarioEdited, this, [this] {
        markDirty();
        refreshWaypointTable();
        refreshStats();
    });
    connect(m_polarView, &qpss::widgets::PolarView::hoverChanged, this,
            [this](double range, double bearing) {
                m_hoverLabel->setText(QStringLiteral("R %1 km   BRG %2°")
                                      .arg(range, 0, 'f', 2)
                                      .arg(bearing, 0, 'f', 1));
            });

    m_timer->start(16);
    applyTheme();
    setScenario(m_scenario);
    statusBar()->showMessage(QStringLiteral("Ready — edit waypoints directly on the polar view."));
}

QWidget *MainWindow::buildLeftPanel()
{
    auto *panel = new QFrame();
    panel->setObjectName(QStringLiteral("sidePanel"));
    panel->setMinimumWidth(245);
    panel->setMaximumWidth(330);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("TARGETS"));
    title->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(title);
    layout->addWidget(m_targetList, 1);

    auto *buttons = new QHBoxLayout();
    auto *add = new QPushButton(QStringLiteral("+ Add"));
    auto *duplicate = new QPushButton(QStringLiteral("Duplicate"));
    auto *remove = new QPushButton(QStringLiteral("Remove"));
    buttons->addWidget(add);
    buttons->addWidget(duplicate);
    buttons->addWidget(remove);
    layout->addLayout(buttons);

    connect(add, &QPushButton::clicked, this, &MainWindow::addTarget);
    connect(duplicate, &QPushButton::clicked, this, &MainWindow::duplicateTarget);
    connect(remove, &QPushButton::clicked, this, &MainWindow::removeTarget);

    auto *tips = new QLabel(QStringLiteral("Double-click the polar view to add a waypoint.\nDrag a waypoint to move it. Right-click to remove it."));
    tips->setWordWrap(true);
    tips->setObjectName(QStringLiteral("hintLabel"));
    layout->addWidget(tips);
    return panel;
}

QWidget *MainWindow::buildRightPanel()
{
    auto *panel = new QFrame();
    panel->setObjectName(QStringLiteral("sidePanel"));
    panel->setMinimumWidth(320);
    panel->setMaximumWidth(430);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    auto *properties = card(QStringLiteral("TARGET PROPERTIES"));
    auto *form = new QFormLayout();
    form->setHorizontalSpacing(12);
    form->addRow(QStringLiteral("Name"), m_targetName);
    form->addRow(QStringLiteral("Interpolation"), m_interpolation);
    form->addRow(QStringLiteral("Marker size"), m_markerSize);
    form->addRow(QStringLiteral("Color"), m_colorButton);
    auto *flags = new QHBoxLayout();
    flags->addWidget(m_targetVisible);
    flags->addWidget(m_targetEnabled);
    flags->addWidget(m_targetLocked);
    form->addRow(flags);
    static_cast<QVBoxLayout*>(properties->layout())->addLayout(form);
    layout->addWidget(properties);

    auto *waypoints = card(QStringLiteral("WAYPOINT EDITOR"));
    static_cast<QVBoxLayout*>(waypoints->layout())->addWidget(m_waypointTable, 1);
    auto *waypointButtons = new QHBoxLayout();
    auto *append = new QPushButton(QStringLiteral("+ Append"));
    auto *remove = new QPushButton(QStringLiteral("Remove"));
    waypointButtons->addWidget(append);
    waypointButtons->addWidget(remove);
    static_cast<QVBoxLayout*>(waypoints->layout())->addLayout(waypointButtons);
    layout->addWidget(waypoints, 1);

    connect(append, &QPushButton::clicked, this, [this] {
        auto *target = selectedTarget();
        if (!target || target->locked) return;
        qpss::Vec2 position{1.0, 1.0};
        double time = 0.0;
        if (!target->waypoints.empty()) {
            position = target->waypoints.back().position;
            position.x += 0.7;
            position.y += 0.4;
            time = target->waypoints.back().timeSeconds + 2.0;
        }
        target->waypoints.push_back({position, time});
        markDirty();
        refreshWaypointTable();
        refreshStats();
        m_polarView->update();
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        auto *target = selectedTarget();
        const int row = m_waypointTable->currentRow();
        if (!target || target->locked || row < 0 || target->waypoints.size() <= 1) return;
        target->waypoints.erase(target->waypoints.begin() + row);
        markDirty();
        refreshWaypointTable();
        refreshStats();
        m_polarView->update();
    });

    auto *navigation = card(QStringLiteral("VIEW & NAVIGATION"));
    auto *navLayout = new QHBoxLayout();
    auto *reset = new QPushButton(QStringLiteral("Reset view"));
    navLayout->addWidget(reset);
    navLayout->addWidget(m_hoverLabel, 1);
    static_cast<QVBoxLayout*>(navigation->layout())->addLayout(navLayout);
    connect(reset, &QPushButton::clicked, m_polarView, &qpss::widgets::PolarView::resetView);
    layout->addWidget(navigation);
    return panel;
}

QWidget *MainWindow::buildBottomBar()
{
    auto *bar = new QFrame();
    bar->setObjectName(QStringLiteral("bottomBar"));
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(18);

    auto addMetric = [layout](const QString &name, QLabel *value) {
        auto *box = new QVBoxLayout();
        auto *label = new QLabel(name);
        label->setObjectName(QStringLiteral("metricName"));
        box->addWidget(label);
        box->addWidget(value);
        layout->addLayout(box);
    };
    addMetric(QStringLiteral("Targets"), m_targetCount);
    addMetric(QStringLiteral("Waypoints"), m_waypointCount);
    addMetric(QStringLiteral("Total distance"), m_distanceLabel);
    addMetric(QStringLiteral("Scenario time"), m_durationLabel);
    addMetric(QStringLiteral("Update rate"), m_rateLabel);

    layout->addSpacing(10);
    layout->addWidget(m_timeline, 1);
    layout->addWidget(m_timeLabel);
    return bar;
}

void MainWindow::createMenus()
{
    auto *file = menuBar()->addMenu(QStringLiteral("File"));

    auto addShortcutAction = [](QMenu *menu,
                                const QString &text,
                                const QKeySequence &shortcut,
                                QObject *receiver,
                                auto slot) {
        auto *action = menu->addAction(text);
        action->setShortcut(shortcut);
        QObject::connect(action, &QAction::triggered, receiver, slot);
        return action;
    };

    addShortcutAction(file, QStringLiteral("New Scenario"), QKeySequence::New,
                      this, &MainWindow::newScenario);
    addShortcutAction(file, QStringLiteral("Open…"), QKeySequence::Open,
                      this, &MainWindow::openScenario);
    addShortcutAction(file, QStringLiteral("Save"), QKeySequence::Save,
                      this, &MainWindow::saveScenario);
    addShortcutAction(file, QStringLiteral("Save As…"), QKeySequence::SaveAs,
                      this, &MainWindow::saveScenarioAs);
    file->addSeparator();
    file->addAction(QStringLiteral("Exit"), this, &QWidget::close);

    auto *scenario = menuBar()->addMenu(QStringLiteral("Scenario"));
    scenario->addAction(QStringLiteral("Add Target"), this, &MainWindow::addTarget);
    scenario->addAction(QStringLiteral("Duplicate Target"), this, &MainWindow::duplicateTarget);
    scenario->addAction(QStringLiteral("Remove Target"), this, &MainWindow::removeTarget);
    scenario->addSeparator();
    addShortcutAction(scenario, QStringLiteral("Play / Pause"), QKeySequence(Qt::Key_Space),
                      this, &MainWindow::playPause);
    scenario->addAction(QStringLiteral("Reset Playback"), this, &MainWindow::resetPlayback);

    auto *view = menuBar()->addMenu(QStringLiteral("View"));
    view->addAction(QStringLiteral("Reset Polar View"), m_polarView, &qpss::widgets::PolarView::resetView);
}

void MainWindow::applyTheme()
{
    qApp->setStyleSheet(QStringLiteral(R"(
QWidget { background:#07131f; color:#dcecff; font-family:'Segoe UI'; font-size:13px; }
QMainWindow, QMenuBar, QMenu, QToolBar, QStatusBar { background:#06111d; }
QMenuBar::item:selected, QMenu::item:selected { background:#12314b; }
QToolBar { border:none; spacing:7px; padding:7px; border-bottom:1px solid #18344d; }
QPushButton, QComboBox, QDoubleSpinBox, QLineEdit {
    background:#0d2235; border:1px solid #24506d; border-radius:7px; padding:6px 9px; min-height:25px;
}
QPushButton:hover, QComboBox:hover, QDoubleSpinBox:hover, QLineEdit:hover { border-color:#2bd4ff; }
QPushButton:pressed { background:#14344e; }
QListWidget, QTableWidget {
    background:#081a2a; alternate-background-color:#0b2032; border:1px solid #1e405b; border-radius:8px;
    selection-background-color:#124769; selection-color:#ffffff; gridline-color:#17354c;
}
QHeaderView::section { background:#0d2639; color:#7ce9ff; border:none; padding:7px; }
QFrame#sidePanel, QFrame#card, QFrame#bottomBar {
    background:#081827; border:1px solid #183d57; border-radius:12px;
}
QLabel#sectionTitle, QLabel#cardTitle { color:#43dfff; font-weight:700; letter-spacing:1px; }
QLabel#hintLabel, QLabel#metricName { color:#88a9bf; }
QLabel#metricValue { color:#72f36b; font-size:17px; font-weight:700; }
QSlider::groove:horizontal { background:#17364c; height:6px; border-radius:3px; }
QSlider::handle:horizontal { background:#35dfff; width:16px; margin:-5px 0; border-radius:8px; }
QScrollBar:vertical { background:#07131f; width:10px; }
QScrollBar::handle:vertical { background:#24506d; border-radius:5px; min-height:30px; }
QCheckBox::indicator { width:15px; height:15px; border:1px solid #357096; border-radius:3px; }
QCheckBox::indicator:checked { background:#2bd4ff; }
)"));
}

void MainWindow::newScenario()
{
    qpss::Scenario scenario;
    scenario.name = "Untitled Scenario";
    setScenario(std::move(scenario));
    m_currentFile.clear();
    markDirty();
}

void MainWindow::openScenario()
{
    const QString fileName = QFileDialog::getOpenFileName(this, QStringLiteral("Open scenario"), {}, QStringLiteral("Scenario JSON (*.json)"));
    if (fileName.isEmpty()) return;
    qpss::Scenario scenario;
    QString error;
    if (!qpss::qt::ScenarioJson::load(fileName, &scenario, &error)) {
        QMessageBox::warning(this, QStringLiteral("Open failed"), error);
        return;
    }
    setScenario(std::move(scenario));
    m_currentFile = fileName;
    m_dirty = false;
    setWindowTitle(QStringLiteral("Qt Polar Scenario Simulator — %1").arg(QFileInfo(fileName).fileName()));
}

void MainWindow::saveScenario()
{
    if (m_currentFile.isEmpty()) {
        saveScenarioAs();
        return;
    }
    QString error;
    if (!qpss::qt::ScenarioJson::save(m_scenario, m_currentFile, &error)) {
        QMessageBox::warning(this, QStringLiteral("Save failed"), error);
        return;
    }
    m_dirty = false;
    statusBar()->showMessage(QStringLiteral("Saved %1").arg(m_currentFile), 3000);
}

void MainWindow::saveScenarioAs()
{
    const QString fileName = QFileDialog::getSaveFileName(this, QStringLiteral("Save scenario"),
                                                           QStringLiteral("scenario.json"),
                                                           QStringLiteral("Scenario JSON (*.json)"));
    if (fileName.isEmpty()) return;
    m_currentFile = fileName;
    saveScenario();
}

void MainWindow::addTarget()
{
    qpss::Target target;
    target.id = makeTargetId().toStdString();
    target.name = QStringLiteral("TARGET-%1").arg(m_scenario.targets.size() + 1, 2, 10, QLatin1Char('0')).toStdString();
    const QStringList colors{QStringLiteral("#43dfff"), QStringLiteral("#78f55b"), QStringLiteral("#ffbf32"),
                             QStringLiteral("#ff5f59"), QStringLiteral("#b065ff")};
    target.color = colors.at(static_cast<int>(m_scenario.targets.size() % colors.size())).toStdString();
    target.waypoints = {{{0.0, 0.0}, 0.0}, {{1.3, 1.7}, 2.0}, {{2.5, 2.8}, 4.0}};
    m_scenario.targets.push_back(std::move(target));
    markDirty();
    refreshAll();
    m_targetList->setCurrentRow(static_cast<int>(m_scenario.targets.size() - 1));
}

void MainWindow::removeTarget()
{
    const int row = m_targetList->currentRow();
    if (row < 0 || row >= static_cast<int>(m_scenario.targets.size())) return;
    m_scenario.targets.erase(m_scenario.targets.begin() + row);
    markDirty();
    refreshAll();
}

void MainWindow::duplicateTarget()
{
    const auto *target = selectedTarget();
    if (!target) return;
    qpss::Target copy = *target;
    copy.id = makeTargetId().toStdString();
    copy.name += " COPY";
    for (auto &waypoint : copy.waypoints) {
        waypoint.position.x += 0.35;
        waypoint.position.y += 0.35;
    }
    m_scenario.targets.push_back(std::move(copy));
    markDirty();
    refreshAll();
    m_targetList->setCurrentRow(static_cast<int>(m_scenario.targets.size() - 1));
}

void MainWindow::chooseTargetColor()
{
    auto *target = selectedTarget();
    if (!target) return;
    const QColor initial(QString::fromStdString(target->color));
    const QColor color = QColorDialog::getColor(initial, this, QStringLiteral("Target color"));
    if (!color.isValid()) return;
    target->color = color.name().toStdString();
    markDirty();
    refreshAll();
}

void MainWindow::playPause()
{
    m_playing = !m_playing;
    if (m_playing) {
        if (m_playbackSeconds >= qpss::ScenarioMath::duration(m_scenario)) m_playbackSeconds = 0.0;
        m_elapsed.restart();
        m_playButton->setText(QStringLiteral("Ⅱ Pause"));
    } else {
        m_playButton->setText(QStringLiteral("▶ Play"));
    }
}

void MainWindow::resetPlayback()
{
    m_playing = false;
    m_playbackSeconds = 0.0;
    m_playButton->setText(QStringLiteral("▶ Play"));
    m_polarView->setPlaybackTime(0.0);
    m_timeline->setValue(0);
    refreshStats();
}

void MainWindow::tickPlayback()
{
    if (!m_playing) return;
    const double duration = qpss::ScenarioMath::duration(m_scenario);
    if (duration <= 0.0) return;
    const double delta = m_elapsed.restart() / 1000.0;
    m_playbackSeconds += delta;
    if (m_playbackSeconds >= duration) {
        m_playbackSeconds = duration;
        m_playing = false;
        m_playButton->setText(QStringLiteral("▶ Play"));
    }
    m_polarView->setPlaybackTime(m_playbackSeconds);
    m_timeline->blockSignals(true);
    m_timeline->setValue(static_cast<int>(1000.0 * m_playbackSeconds / duration));
    m_timeline->blockSignals(false);
    refreshStats();
}

void MainWindow::targetSelectionChanged(const int row)
{
    m_polarView->setSelectedTarget(row);
    refreshTargetEditor();
    refreshWaypointTable();
}

void MainWindow::waypointSelectionChanged(const int row)
{
    Q_UNUSED(row)
}

void MainWindow::waypointCellChanged(const int row, const int column)
{
    auto *target = selectedTarget();
    if (!target || row < 0 || row >= static_cast<int>(target->waypoints.size()) || column == 0) return;
    bool ok = false;
    const double value = m_waypointTable->item(row, column)->text().toDouble(&ok);
    if (!ok) return;
    auto &waypoint = target->waypoints[static_cast<std::size_t>(row)];
    if (column == 1) waypoint.position.x = value;
    if (column == 2) waypoint.position.y = value;
    if (column == 3) waypoint.timeSeconds = std::max(0.0, value);
    markDirty();
    refreshStats();
    m_polarView->update();
}

void MainWindow::targetPropertyChanged()
{
    auto *target = selectedTarget();
    if (!target) return;
    target->name = m_targetName->text().toStdString();
    target->interpolation = m_interpolation->currentIndex() == 1
        ? qpss::InterpolationMode::Linear
        : qpss::InterpolationMode::CatmullRom;
    target->visible = m_targetVisible->isChecked();
    target->enabled = m_targetEnabled->isChecked();
    target->locked = m_targetLocked->isChecked();
    target->markerSize = m_markerSize->value();
    markDirty();
    refreshTargetList();
    m_polarView->update();
}

void MainWindow::refreshAll()
{
    m_polarView->setScenario(&m_scenario);
    refreshTargetList();
    refreshTargetEditor();
    refreshWaypointTable();
    refreshStats();
}

void MainWindow::refreshTargetList()
{
    const int previous = m_targetList->currentRow();
    m_targetList->blockSignals(true);
    m_targetList->clear();
    for (const auto &target : m_scenario.targets) {
        auto *item = new QListWidgetItem(QString::fromStdString(target.name));
        item->setForeground(QColor(QString::fromStdString(target.color)));
        item->setIcon(QIcon());
        if (!target.visible) item->setText(item->text() + QStringLiteral("  (hidden)"));
        m_targetList->addItem(item);
    }
    m_targetList->blockSignals(false);
    if (!m_scenario.targets.empty()) {
        m_targetList->setCurrentRow(std::clamp(previous, 0, static_cast<int>(m_scenario.targets.size() - 1)));
    }
}

void MainWindow::refreshWaypointTable()
{
    const auto *target = selectedTarget();
    m_waypointTable->blockSignals(true);
    m_waypointTable->setRowCount(target ? static_cast<int>(target->waypoints.size()) : 0);
    if (target) {
        for (std::size_t i = 0; i < target->waypoints.size(); ++i) {
            const auto &waypoint = target->waypoints[i];
            auto *indexItem = new QTableWidgetItem(QString::number(i + 1));
            indexItem->setFlags(indexItem->flags() & ~Qt::ItemIsEditable);
            m_waypointTable->setItem(static_cast<int>(i), 0, indexItem);
            m_waypointTable->setItem(static_cast<int>(i), 1, new QTableWidgetItem(QString::number(waypoint.position.x, 'f', 3)));
            m_waypointTable->setItem(static_cast<int>(i), 2, new QTableWidgetItem(QString::number(waypoint.position.y, 'f', 3)));
            m_waypointTable->setItem(static_cast<int>(i), 3, new QTableWidgetItem(QString::number(waypoint.timeSeconds, 'f', 2)));
        }
    }
    m_waypointTable->blockSignals(false);
}

void MainWindow::refreshTargetEditor()
{
    const auto *target = selectedTarget();
    const bool enabled = target != nullptr;
    for (QWidget *widget : {static_cast<QWidget*>(m_targetName), static_cast<QWidget*>(m_interpolation),
                            static_cast<QWidget*>(m_targetVisible), static_cast<QWidget*>(m_targetEnabled),
                            static_cast<QWidget*>(m_targetLocked), static_cast<QWidget*>(m_markerSize),
                            static_cast<QWidget*>(m_colorButton)}) {
        widget->setEnabled(enabled);
    }
    if (!target) return;

    m_targetName->blockSignals(true);
    m_interpolation->blockSignals(true);
    m_targetVisible->blockSignals(true);
    m_targetEnabled->blockSignals(true);
    m_targetLocked->blockSignals(true);
    m_markerSize->blockSignals(true);

    m_targetName->setText(QString::fromStdString(target->name));
    m_interpolation->setCurrentIndex(target->interpolation == qpss::InterpolationMode::Linear ? 1 : 0);
    m_targetVisible->setChecked(target->visible);
    m_targetEnabled->setChecked(target->enabled);
    m_targetLocked->setChecked(target->locked);
    m_markerSize->setValue(target->markerSize);
    m_colorButton->setStyleSheet(QStringLiteral("background:%1; color:#06111d; font-weight:700;")
                                 .arg(QString::fromStdString(target->color)));

    m_targetName->blockSignals(false);
    m_interpolation->blockSignals(false);
    m_targetVisible->blockSignals(false);
    m_targetEnabled->blockSignals(false);
    m_targetLocked->blockSignals(false);
    m_markerSize->blockSignals(false);
}

void MainWindow::refreshStats()
{
    m_targetCount->setText(QString::number(m_scenario.targets.size()));
    m_waypointCount->setText(QString::number(qpss::ScenarioMath::waypointCount(m_scenario)));
    double distance = 0.0;
    for (const auto &target : m_scenario.targets) distance += qpss::ScenarioMath::pathLength(target);
    m_distanceLabel->setText(QStringLiteral("%1 km").arg(distance, 0, 'f', 1));
    const double duration = qpss::ScenarioMath::duration(m_scenario);
    m_durationLabel->setText(formatTime(duration));
    m_rateLabel->setText(QStringLiteral("%1 FPS").arg(m_scenario.updateRateHz, 0, 'f', 0));
    m_timeLabel->setText(QStringLiteral("%1 / %2").arg(formatTime(m_playbackSeconds), formatTime(duration)));
}

void MainWindow::setScenario(qpss::Scenario scenario)
{
    m_scenario = std::move(scenario);
    m_playbackSeconds = 0.0;
    m_playing = false;
    m_playButton->setText(QStringLiteral("▶ Play"));
    m_polarView->setScenario(&m_scenario);
    refreshAll();
    if (!m_scenario.targets.empty()) m_targetList->setCurrentRow(0);
}

qpss::Target *MainWindow::selectedTarget()
{
    const int row = m_targetList->currentRow();
    return row >= 0 && row < static_cast<int>(m_scenario.targets.size())
        ? &m_scenario.targets[static_cast<std::size_t>(row)] : nullptr;
}

const qpss::Target *MainWindow::selectedTarget() const
{
    const int row = m_targetList->currentRow();
    return row >= 0 && row < static_cast<int>(m_scenario.targets.size())
        ? &m_scenario.targets[static_cast<std::size_t>(row)] : nullptr;
}

QString MainWindow::formatTime(const double seconds) const
{
    const int whole = std::max(0, static_cast<int>(std::round(seconds)));
    return QStringLiteral("%1:%2").arg(whole / 60, 2, 10, QLatin1Char('0'))
                                   .arg(whole % 60, 2, 10, QLatin1Char('0'));
}

void MainWindow::markDirty()
{
    m_dirty = true;
    if (!windowTitle().endsWith(QLatin1Char('*'))) setWindowTitle(windowTitle() + QLatin1Char('*'));
}
