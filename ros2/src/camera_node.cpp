#include <algorithm>
#include <atomic>
#include <cctype>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include <camera_info_manager/camera_info_manager.hpp>
#include <image_transport/camera_publisher.hpp>
#include <image_transport/image_transport.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rmw/qos_profiles.h>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include "daheng/daheng.hpp"
#include "hik/hik.hpp"
#include "sdk.h"

namespace {
std::string Lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

std::string CameraName(const std::string& brand, const std::string& serial_number) {
    std::string name = brand + "_" + serial_number;
    std::replace_if(name.begin(), name.end(), [](unsigned char character) {
        return !std::isalnum(character) && character != '_';
    }, '_');
    return name;
}
}  // namespace

class CameraNode : public rclcpp::Node {
public:
    CameraNode() : Node("rb26_camera") {
        brand_ = Lowercase(declare_parameter<std::string>("camera_brand", "hik"));
        serial_number_ = declare_parameter<std::string>("serial_number", "");
        topic_ = declare_parameter<std::string>("image_topic", "image_raw");
        frame_id_ = declare_parameter<std::string>("frame_id", "camera_optical_frame");
        const std::string camera_info_url =
            declare_parameter<std::string>("camera_info_url", "");
        flip_ = declare_parameter<bool>("flip", false);
        mirror_ = declare_parameter<bool>("mirror", false);
        const bool auto_white_balance =
            declare_parameter<bool>("auto_white_balance", false);
        const int exposure_time = declare_parameter<int>("exposure_time", 2000);
        const double gain = declare_parameter<double>("gain", 1.0);
        const double gamma = declare_parameter<double>("gamma", 1.0);
        const int qos_depth = declare_parameter<int>("qos_depth", 5);

        if (serial_number_.empty()) {
            throw std::invalid_argument("parameter 'serial_number' must not be empty");
        }
        if (brand_ != "hik" && brand_ != "daheng") {
            throw std::invalid_argument("parameter 'camera_brand' must be 'hik' or 'daheng'");
        }
        if (gain < 0.0 || gain > 1.0) {
            throw std::invalid_argument("parameter 'gain' must be in [0.0, 1.0]");
        }
        if (exposure_time <= 0 || gamma <= 0.0 || qos_depth <= 0) {
            throw std::invalid_argument("exposure_time, gamma and qos_depth must be positive");
        }

        bool sdk_initialized = false;
        if (brand_ == "hik") {
            sdk_initialized = sdk::HikCamera::CameraSDKInit();
            camera_ = std::make_unique<sdk::HikCamera>();
        } else {
            sdk_initialized = sdk::DahengCamera::CameraSDKInit();
            camera_ = std::make_unique<sdk::DahengCamera>();
        }
        if (!sdk_initialized) {
            throw std::runtime_error(brand_ + " camera SDK initialization failed");
        }
        if (!camera_->CameraInit(
                serial_number_.data(), auto_white_balance, exposure_time, gain, gamma)) {
            throw std::runtime_error(
                "failed to open " + brand_ + " camera with serial number " + serial_number_);
        }

        rmw_qos_profile_t qos = rmw_qos_profile_sensor_data;
        qos.depth = static_cast<size_t>(qos_depth);
        publisher_ = image_transport::create_camera_publisher(this, topic_, qos);
        camera_info_manager_ = std::make_unique<camera_info_manager::CameraInfoManager>(
            this, CameraName(brand_, serial_number_), camera_info_url);

        running_ = true;
        capture_thread_ = std::thread(&CameraNode::CaptureLoop, this);
        RCLCPP_INFO(
            get_logger(), "publishing %s camera %s on %s (camera info: %s)",
            brand_.c_str(), serial_number_.c_str(), publisher_.getTopic().c_str(),
            publisher_.getInfoTopic().c_str());
    }

    ~CameraNode() override {
        running_ = false;
        if (capture_thread_.joinable()) {
            capture_thread_.join();
        }
        camera_.reset();
    }

private:
    void CaptureLoop() {
        while (rclcpp::ok() && running_) {
            sdk::CameraFrame frame;
            if (!camera_->getFrameResult(frame, flip_, mirror_)) {
                RCLCPP_WARN_THROTTLE(
                    get_logger(), *get_clock(), 5000, "camera frame acquisition timed out");
                continue;
            }

            sensor_msgs::msg::Image image;
            image.header.stamp = now();
            image.header.frame_id = frame_id_;
            image.height = frame.height;
            image.width = frame.width;
            image.encoding = frame.encoding;
            image.is_bigendian = false;
            image.step = frame.step;
            image.data = std::move(frame.data);

            sensor_msgs::msg::CameraInfo info = camera_info_manager_->getCameraInfo();
            info.header = image.header;
            info.width = image.width;
            info.height = image.height;
            publisher_.publish(image, info);
        }
    }

    std::string brand_;
    std::string serial_number_;
    std::string topic_;
    std::string frame_id_;
    bool flip_ = false;
    bool mirror_ = false;
    std::unique_ptr<sdk::Camera> camera_;
    image_transport::CameraPublisher publisher_;
    std::unique_ptr<camera_info_manager::CameraInfoManager> camera_info_manager_;
    std::atomic_bool running_{false};
    std::thread capture_thread_;
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    try {
        rclcpp::spin(std::make_shared<CameraNode>());
    } catch (const std::exception& error) {
        RCLCPP_FATAL(rclcpp::get_logger("rb26_camera"), "%s", error.what());
        rclcpp::shutdown();
        return 1;
    }
    rclcpp::shutdown();
    return 0;
}
