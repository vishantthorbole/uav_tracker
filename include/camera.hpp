#pragma once

#include <atomic>
#include <mutex>
#include <opencv2/opencv.hpp>
#include <thread>

class CameraCapture {
public:
    explicit CameraCapture(int camera_index = 0);
    ~CameraCapture();

    bool is_opened() const;
    bool get_latest_frame(cv::Mat& out_frame);

private:
    void capture_loop();

    cv::VideoCapture cap_;
    cv::Mat latest_frame_;
    bool has_frame_ = false;

    std::mutex mtx_;
    std::atomic<bool> running_{false};
    std::thread worker_;
};