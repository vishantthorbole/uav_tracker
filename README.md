# UAV Vision Tracker (C++20 & OpenCV)

A modular, multithreaded real-time computer vision tracker written in Modern C++20 on Ubuntu Linux. Designed as the onboard perception module for autonomous UAV target following, computing live pixel steering errors (`dx`, `dy`) from the camera frame center.

## Multithreaded Architecture

To prevent blocking webcam I/O (~33 ms at 30 FPS) from stalling target detection, frame capture and vision processing run on separate threads using a **latest-frame producer-consumer pattern**:

    [ Webcam (640x480) ]
            |
            v
    +------------------------------+
    |  CameraCapture Worker Thread |  std::thread continuously reads frames
    |      (src/camera.cpp)        |  outside the lock into a local buffer
    +--------------+---------------+
                   |  std::lock_guard<std::mutex>
                   v
           [ latest_frame_ ]          Single-slot shared buffer (freshest frame)
                   |  std::lock_guard<std::mutex>
                   v
    +------------------------------+
    |    Main Processing Thread    |  detect_blue_target() -> std::optional<Target>
    |  (src/main.cpp, tracker.cpp) |  Computes (dx, dy) steering error & HUD
    +------------------------------+

### Concurrency & Safety Design
* **Minimal lock contention:** `cap_.read(temp)` runs outside the mutex; the lock is only held for the fast copy into `latest_frame_`.
* **Fresh-frame guarantee:** `has_frame_` resets after consumption so the tracker never wastes CPU re-processing stale frames.
* **RAII deterministic shutdown:** `~CameraCapture()` flips `std::atomic<bool> running_` to `false` before calling `worker_.join()`, preventing shutdown deadlocks and dangling threads.
* **Type-safe detection results:** `detect_blue_target()` returns `std::optional<Target>` instead of sentinel coordinates or raw pointers when no target is visible.

## Performance Benchmarks

Measured using `std::chrono::steady_clock` around `detect_blue_target()` on a live 640x480 feed (Ubuntu Linux, GCC):

| Build Configuration | CMake Flags | Vision Latency | Theoretical Throughput |
| :--- | :--- | :---: | :---: |
| Default Build | *(none)* | 2.34 - 2.67 ms | ~400 FPS |
| Release Build | `-DCMAKE_BUILD_TYPE=Release` (`-O3 -DNDEBUG`) | **~1.87 ms** | **~535 FPS** |

At standard 30-60 FPS UAV camera rates (16.7-33.3 ms frame budget), sub-2 ms detection leaves over **85% CPU headroom** for guidance, telemetry, and flight control loops.

## Project Structure

    uav_tracker/
    ├── CMakeLists.txt        # Target-centric build (uav_vision static lib + Threads)
    ├── include/
    │   ├── camera.hpp        # Multithreaded CameraCapture class interface
    │   └── tracker.hpp       # Target struct & HSV detection API
    └── src/
        ├── camera.cpp        # Background capture loop, mutex sync, RAII teardown
        ├── tracker.cpp       # HSV segmentation & centroid steering error logic
        └── main.cpp          # Processing loop, latency timing, HUD visualization

## Build & Run

### Dependencies (Ubuntu / Debian)

    sudo apt update
    sudo apt install build-essential cmake libopencv-dev

### Compile & Run (Release)

    cmake -S . -B build_release -DCMAKE_BUILD_TYPE=Release
    cmake --build build_release
    ./build_release/uav_tracker

Hold a blue object in front of the camera to lock onto the target and display live `(dx, dy)` steering offsets. Press **q** to shut down cleanly.

## Next Phase (Roadmap)
* Integrate with **PX4 SITL + Gazebo** simulation.
* Feed real-time `(dx, dy)` steering errors into an offboard flight controller (MAVSDK / ROS 2) for autonomous target tracking.
