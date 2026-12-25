#pragma once

#include <optional>
#include <opencv2/opencv.hpp>

struct Target {
    cv::Rect box;      // Bounding box around the object
    cv::Point center;  // Center pixel of the object
    int dx;            // Horizontal error from crosshair (+ right, - left)
    int dy;            // Vertical error from crosshair (+ down, - up)
};

std::optional<Target> detect_blue_target(const cv::Mat& frame);