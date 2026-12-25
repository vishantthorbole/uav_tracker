#include "camera.hpp"

CameraCapture::CameraCapture(int camera_index) : cap_(camera_index) {
    if (cap_.isOpened()) {
        cap_.set(cv::CAP_PROP_FRAME_WIDTH, 640);
        cap_.set(cv::CAP_PROP_FRAME_HEIGHT, 480);

        running_ = true;
        worker_ = std::thread(&CameraCapture::capture_loop, this);
    }
}

CameraCapture::~CameraCapture() {
    running_ = false;
    if (worker_.joinable()) {
        worker_.join();
    }
}

bool CameraCapture::is_opened() const {
    return cap_.isOpened();
}

void CameraCapture::capture_loop() {
    cv::Mat temp;
    while (running_) {
        if (cap_.read(temp) && !temp.empty()) {
            std::lock_guard<std::mutex> lock(mtx_);
            temp.copyTo(latest_frame_);
            has_frame_ = true;
        }
    }
}

bool CameraCapture::get_latest_frame(cv::Mat& out_frame) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (!has_frame_) {
        return false;
    }
    latest_frame_.copyTo(out_frame);
    has_frame_ = false;
    return true;
}