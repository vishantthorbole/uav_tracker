#include <chrono>
#include <format>
#include "tracker.hpp"


#include <iostream>
#include <opencv2/opencv.hpp>
#include "camera.hpp"
#include <thread>

int main() {
  CameraCapture camera(0);
if (!camera.is_opened()) {
    std::cerr << "Error: Could not open webcam.\n";
    return 1;
}



    cv::Mat frame;
    auto prev_time = std::chrono::steady_clock::now();

    std::cout << "UAV Tracker Online. Hold up a blue object. Press 'q' to quit.\n";

    while (true) {
       if (!camera.get_latest_frame(frame)) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    continue;
}
        // Run target detection
       auto t_start = std::chrono::steady_clock::now();
auto target = detect_blue_target(frame);
auto t_end = std::chrono::steady_clock::now();

double vision_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();

        // Measure speed
        auto now = std::chrono::steady_clock::now();
        double dt_ms = std::chrono::duration<double, std::milli>(now - prev_time).count();
        prev_time = now;
        double fps = (dt_ms > 0.0) ? (1000.0 / dt_ms) : 0.0;

        // Draw center drone crosshair
        const cv::Scalar hud_green(0, 255, 0);
        const cv::Scalar alert_red(0, 0, 255);
        const cv::Scalar lock_yellow(0, 255, 255);
        const cv::Point center(frame.cols / 2, frame.rows / 2);

        cv::circle(frame, center, 25, hud_green, 2);
        cv::line(frame, {center.x - 40, center.y}, {center.x + 40, center.y}, hud_green, 1);
        cv::line(frame, {center.x, center.y - 40}, {center.x, center.y + 40}, hud_green, 1);

        // Draw target box and steering vector if locked
        if (target) {
            cv::rectangle(frame, target->box, lock_yellow, 2);
            cv::circle(frame, target->center, 5, alert_red, -1);
            cv::line(frame, center, target->center, alert_red, 2);

            std::string lock_msg = std::format("LOCKED | dx: {:+}  dy: {:+}",
                                               target->dx, target->dy);
            cv::putText(frame, lock_msg, {15, 70},
                        cv::FONT_HERSHEY_SIMPLEX, 0.75, lock_yellow, 2);
        } else {
            cv::putText(frame, "STATUS: SEARCHING...", {15, 70},
                        cv::FONT_HERSHEY_SIMPLEX, 0.75, alert_red, 2);
        }

        // Draw live FPS and Frame Time
        std::string stats = std::format("FPS: {:.1f} | Frame: {:.1f} ms", fps, dt_ms);
       std::string latency_text = std::format("Vision: {:.2f} ms", vision_ms);
cv::putText(frame, latency_text, {15, 65}, cv::FONT_HERSHEY_SIMPLEX, 0.6, {0, 255, 255}, 2);

        cv::imshow("UAV Tracker - Step 2 Target Lock", frame);

        int key = cv::waitKey(1);
        if (key == 'q' || key == 27) {
            break;
        }
    }

    return 0;
}