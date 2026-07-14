#include <memory>
#include <chrono>
#include <thread>
#include <mutex>
#include <deque>
#include <string>
#include <atomic>
#include <rclcpp/rclcpp.hpp>
#include "camera_demo/msg/zero_copy_frame_image.hpp"
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

class NV12Subscriber : public rclcpp::Node {
public:
    NV12Subscriber()
    : Node("nv12_subscriber"), running_(true) {
        subscription_ = this->create_subscription<camera_demo::msg::ZeroCopyFrameImage>(
            "camera/image_frame_zerocopy", rclcpp::SensorDataQoS(),
            std::bind(&NV12Subscriber::listener_callback, this, std::placeholders::_1));

        display_thread_ = std::thread(&NV12Subscriber::display_loop, this);
    }

    ~NV12Subscriber() {
        running_ = false;
        if (display_thread_.joinable()) display_thread_.join();
        cv::destroyAllWindows();
    }

private:
    void listener_callback(const std::shared_ptr<const camera_demo::msg::ZeroCopyFrameImage> msg) {
        auto t0 = std::chrono::steady_clock::now();
        int w = msg->width, h = msg->height;

        // 直接使用共享内存数据（无拷贝）
        cv::Mat y_plane(h, w, CV_8UC1, const_cast<uint8_t*>(msg->data.data()));
        cv::Mat uv_plane(h/2, w/2, CV_8UC2, const_cast<uint8_t*>(msg->data.data() + w*h));
        cv::Mat bgr;
        cv::cvtColorTwoPlane(y_plane, uv_plane, bgr, cv::COLOR_YUV420sp2BGR);

        auto now = this->get_clock()->now();
        double delay_ms = (now - msg->stamp).seconds() * 1000.0;

        frame_timestamps_.push_back(now);
        if (frame_timestamps_.size() > 50) frame_timestamps_.pop_front();
        double fps = 0.0;
        if (frame_timestamps_.size() >= 2) {
            double dur = (frame_timestamps_.back() - frame_timestamps_.front()).seconds();
            if (dur > 0) fps = (frame_timestamps_.size() - 1) / dur;
        }

        cv::putText(bgr, "Frame: " + std::to_string(msg->frame_number),
                    cv::Point(20,60), cv::FONT_HERSHEY_SIMPLEX, 1.5, cv::Scalar(0,255,0), 2);
        cv::putText(bgr, "Delay: " + std::to_string(delay_ms) + " ms",
                    cv::Point(20,120), cv::FONT_HERSHEY_SIMPLEX, 1.5, cv::Scalar(0,255,0), 2);
        cv::putText(bgr, "FPS: " + std::to_string(fps),
                    cv::Point(20,180), cv::FONT_HERSHEY_SIMPLEX, 1.5, cv::Scalar(0,255,0), 2);

        {
            std::lock_guard<std::mutex> lock(display_mutex_);
            display_frame_ = std::make_shared<cv::Mat>(bgr.clone());
        }

        double process_ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - t0).count();
        RCLCPP_INFO(this->get_logger(), "frame=%u process=%.2fms delay=%.2fms",
                    msg->frame_number, process_ms, delay_ms);
    }

    void display_loop() {
        cv::namedWindow("NV12 Camera Stream", cv::WINDOW_NORMAL);
        cv::resizeWindow("NV12 Camera Stream", 1440, 1080);
        while (running_ && rclcpp::ok()) {
            std::shared_ptr<cv::Mat> frame;
            {
                std::lock_guard<std::mutex> lock(display_mutex_);
                if (display_frame_) frame = display_frame_;
            }
            if (frame) cv::imshow("NV12 Camera Stream", *frame);
            int key = cv::waitKey(30);
            if (key == 'q') { rclcpp::shutdown(); break; }
        }
        cv::destroyWindow("NV12 Camera Stream");
    }

    rclcpp::Subscription<camera_demo::msg::ZeroCopyFrameImage>::SharedPtr subscription_;
    std::thread display_thread_;
    std::atomic<bool> running_;
    std::mutex display_mutex_;
    std::shared_ptr<cv::Mat> display_frame_;
    std::deque<rclcpp::Time> frame_timestamps_;
};

int main(int argc, char * argv[]) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<NV12Subscriber>());
    rclcpp::shutdown();
    return 0;
}