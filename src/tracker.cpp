#include "tracker.hpp"

#include <vector>

std::optional<Target> detect_blue_target(const cv::Mat& frame) {
    // 1. Convert BGR image to HSV so lighting changes matter less
    cv::Mat hsv;
    cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);

    // 2. Keep only blue pixels (creates a black-and-white mask: white = blue)
    cv::Mat mask;
    cv::inRange(hsv, cv::Scalar(100, 120, 70), cv::Scalar(130, 255, 255), mask);

    // 3. Remove tiny random speckles of noise
    cv::erode(mask, mask, cv::Mat(), cv::Point(-1, -1), 2);
    cv::dilate(mask, mask, cv::Mat(), cv::Point(-1, -1), 2);

    // 4. Find outlines (contours) of every white blob in the mask
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // 5. Pick the largest blue object (ignore anything smaller than 800 pixels)
    double max_area = 800.0;
    std::optional<std::size_t> best_idx;

    for (std::size_t i = 0; i < contours.size(); ++i) {
        double area = cv::contourArea(contours[i]);
        if (area > max_area) {
            max_area = area;
            best_idx = i;
        }
    }

    if (!best_idx) {
        return std::nullopt; // No target found in this frame
    }

    cv::Rect box = cv::boundingRect(contours[*best_idx]);
    cv::Point target_center(box.x + box.width / 2, box.y + box.height / 2);
    cv::Point frame_center(frame.cols / 2, frame.rows / 2);

    return Target{
        .box = box,
        .center = target_center,
        .dx = target_center.x - frame_center.x,
        .dy = target_center.y - frame_center.y
    };
}