#include <chrono>
#include <memory>
#include <random>
#include <cstring>
#include "rclcpp/rclcpp.hpp"
#include "camera_demo/msg/zero_copy_frame_image.hpp"
#include "rclcpp/loaned_message.hpp"

using namespace std::chrono_literals;

class NV12Publisher : public rclcpp::Node {
public:
  NV12Publisher()
  : Node("nv12_publisher"), frame_number_(0) {
    publisher_ = this->create_publisher<camera_demo::msg::ZeroCopyFrameImage>(
        "camera/image_frame_zerocopy", rclcpp::SensorDataQoS());

    timer_ = this->create_wall_timer(33ms, std::bind(&NV12Publisher::timer_callback, this));

    width_ = 1440; height_ = 1080;
    y_size_ = width_ * height_;
    data_size_ = y_size_ * 3 / 2;

    base_data_.resize(data_size_);
    std::memset(base_data_.data(), 128, y_size_);
    std::memset(base_data_.data() + y_size_, 128, data_size_ - y_size_);

    rd_ = std::random_device{}();
    gen_ = std::mt19937(rd_);
    color_dist_ = std::uniform_int_distribution<uint8_t>(16, 239);
  }

private:
  void timer_callback() {
    auto loaned_msg = publisher_->borrow_loaned_message();
    if (!loaned_msg.is_valid()) {
      RCLCPP_WARN(this->get_logger(), "Borrow loan failed, skip");
      return;
    }

    // get() 返回引用，用 . 访问成员
    auto &msg = loaned_msg.get();
    msg.frame_number = frame_number_;
    msg.stamp = this->get_clock()->now();
    msg.height = height_;
    msg.width = width_;
    msg.step = width_;

    std::vector<uint8_t> frame_data = base_data_;
    update_pixels(frame_data, frame_number_);
    std::memcpy(msg.data.data(), frame_data.data(), data_size_);

    publisher_->publish(std::move(loaned_msg));

    RCLCPP_INFO(this->get_logger(), "Publish frame %u", frame_number_);
    frame_number_++;
  }

  void update_pixels(std::vector<uint8_t>& data, uint32_t frame_num) {
    const int block_size = 40;
    int x = (frame_num * 5) % (width_ - block_size);
    int y = (frame_num * 3) % (height_ - block_size);
    uint8_t y_color = color_dist_(gen_);
    for (int dy = 0; dy < block_size && (y+dy) < height_; ++dy) {
      int row_start = (y+dy) * width_ + x;
      std::memset(&data[row_start], y_color, block_size);
    }
    int uv_x = x/2, uv_y = y/2;
    int uv_block = block_size/2;
    for (int dy = 0; dy < uv_block && (uv_y+dy) < height_/2; ++dy) {
      int row_start = y_size_ + (uv_y+dy) * width_ + uv_x*2;
      for (int dx = 0; dx < uv_block; ++dx) {
        data[row_start + dx*2] = 128;
        data[row_start + dx*2 + 1] = 128;
      }
    }
  }

  rclcpp::Publisher<camera_demo::msg::ZeroCopyFrameImage>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
  uint32_t frame_number_;
  uint32_t width_, height_;
  size_t y_size_, data_size_;
  std::vector<uint8_t> base_data_;
  uint32_t rd_;
  std::mt19937 gen_;
  std::uniform_int_distribution<uint8_t> color_dist_;
};

int main(int argc, char * argv[]) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<NV12Publisher>());
  rclcpp::shutdown();
  return 0;
}