# Qt Polar Scenario Simulator

![Qt Polar Scenario Simulator social preview](docs/assets/social-preview.png)

A reusable Qt 5/6 and C++17 desktop application for building, editing, and replaying multi-target trajectories on an interactive polar view.

The project turns a complex internal visualization workflow into a clean, generic simulator suitable for robotics, UAVs, vehicle routes, navigation experiments, and engineering dashboards. The public version contains no hardware packet format, production address, jammer logic, radar tuning value, or company-specific calculation.

## Highlights

- Modern dark engineering interface
- OpenGL-backed polar canvas using `QOpenGLWidget`
- Multiple color-coded targets
- Direct waypoint editing on the polar view
- Drag waypoints to move them
- Double-click to append a waypoint
- Right-click to remove a waypoint
- Mouse-wheel zoom centered on the cursor
- Middle-button panning
- Linear and Catmull–Rom trajectory interpolation
- Play, pause, reset, and timeline scrubbing
- Live target markers during playback
- Editable waypoint table
- Target visibility, enable, lock, color, and marker-size controls
- Scenario statistics for targets, waypoints, distance, time, and update rate
- Versioned JSON scenario import and export
- Dependency-free C++17 trajectory core with unit tests
- Qt 5 and Qt 6 support

## Application preview

![Qt Polar Scenario Simulator preview](docs/screenshots/main-window-preview.png)

> The image above is a design preview matched by the included UI implementation. Replace it with a real screenshot after building on your system.

## Interaction model

| Action | Result |
|---|---|
| Mouse wheel | Zoom around the cursor |
| Middle-button drag | Pan the polar view |
| Left-click marker | Select a target |
| Left-click waypoint | Select a waypoint |
| Drag waypoint | Move the selected waypoint |
| Double-click | Add a waypoint to the selected target |
| Right-click waypoint | Remove the waypoint |

## Architecture

```text
Qt Widgets application
├── MainWindow
│   ├── target list and target properties
│   ├── waypoint table
│   ├── playback toolbar and timeline
│   └── scenario statistics
├── PolarView (QOpenGLWidget)
│   ├── polar grid and labels
│   ├── trajectory rendering
│   ├── moving target markers
│   └── zoom, pan, selection, and editing
├── Scenario JSON
│   ├── versioned import
│   └── atomic export with QSaveFile
└── C++17 core
    ├── scenario and target data model
    ├── path length and duration
    ├── range and bearing
    └── linear / Catmull–Rom sampling
```

## Repository structure

```text
qt-polar-scenario-simulator/
├── src/
│   ├── app/                 # Main window and application entry point
│   ├── core/                # Dependency-free scenario math
│   ├── qt/                  # JSON adapter
│   └── widgets/             # Interactive polar view
├── tests/                   # Core unit tests
├── examples/scenarios/      # Example JSON scenario
├── docs/assets/             # Social preview
├── docs/screenshots/        # Application preview
├── CMakeLists.txt
├── LICENSE
└── README.md
```

## Requirements

- CMake 3.21 or newer
- C++17 compiler
- Qt 5.15 or Qt 6.x
- Qt Widgets
- Qt OpenGL Widgets when using Qt 6

## Build in Qt Creator

1. Open `CMakeLists.txt`.
2. Select a Qt 5 or Qt 6 desktop kit.
3. Configure the project.
4. Build and run `qt-polar-scenario-simulator`.

## Build from a terminal

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Build only the dependency-free core tests

This is useful on machines where Qt is not installed:

```bash
cmake -S . -B build-core \
  -DQPSS_BUILD_GUI=OFF \
  -DQPSS_BUILD_TESTS=ON
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

## Scenario JSON format

```json
{
  "formatVersion": 1,
  "name": "Example Scenario",
  "updateRateHz": 60,
  "targets": [
    {
      "id": "alpha",
      "name": "ALPHA-01",
      "color": "#78f55b",
      "enabled": true,
      "visible": true,
      "locked": false,
      "markerSize": 12,
      "interpolation": "catmull-rom",
      "waypoints": [
        {"x": 1.0, "y": 1.2, "timeSeconds": 0.0},
        {"x": 2.0, "y": 2.5, "timeSeconds": 2.0}
      ]
    }
  ]
}
```

A ready-to-load example is included at:

```text
examples/scenarios/demo.json
```

## Core test coverage

- Euclidean distance
- Cardinal bearing conversion
- Linear trajectory sampling
- Catmull–Rom trajectory sampling
- Target path length
- Target and scenario duration
- Demo-scenario target and waypoint counts

The dependency-free core was built and tested successfully before packaging.

## Public-project boundary

The repository intentionally excludes:

- Private hardware protocols
- Production IP addresses and ports
- Radar-specific power, Doppler, delay, or amplitude formulas
- Jammer and clutter simulation
- Servo and FPGA control logic
- Company-specific names, values, and scenario files
- The original GPL spline dependency

The interpolation implementation in this repository is a new permissive C++17 implementation.

## Use cases

- UAV and drone mission visualization
- Robotics and autonomous vehicle paths
- Marine and navigation route rehearsal
- Multi-agent simulation
- Engineering control-room dashboards
- Qt/OpenGL portfolio projects

## GitHub topics

```text
qt qt6 qt5 cpp opengl simulation trajectory path-planning polar-plot waypoint-editor multi-agent desktop-application robotics uav json cmake
```

## License

MIT
