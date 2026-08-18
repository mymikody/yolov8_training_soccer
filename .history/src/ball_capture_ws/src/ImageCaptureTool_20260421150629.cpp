// ImageCaptureTool.cpp
// It subscribes to the robot's colour camera and saves frames on spacebar press.
// Usage: ./image_capture --ros-args -p topic:=/camera/color/image_raw
//                                   -p output_dir:=/home/you/ball_dataset/images

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <filesystem>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

class ImageCaptureTool : public rclcpp::Node
{
public:
    ImageCaptureTool() : Node("image_capture_tool")
    {
        topic_      = declare_parameter<std::string>("topic",      "/camera/color/image_raw");
        output_dir_ = declare_parameter<std::string>("output_dir", "/tmp/ball_dataset/images");
        auto_save_  = declare_parameter<bool>       ("auto_save",  false);
        auto_fps_   = declare_parameter<double>     ("auto_fps",   2.0);

        fs::create_directories(output_dir_);

        sub_ = create_subscription<sensor_msgs::msg::Image>(
            topic_, 10,
            std::bind(&ImageCaptureTool::imageCallback, this, std::placeholders::_1));

        if (auto_save_) {
            double interval_ms = 1000.0 / auto_fps_;
            timer_ = create_wall_timer(
                std::chrono::milliseconds((int)interval_ms),
                [this]() { save_next_ = true; });
            RCLCPP_INFO(get_logger(),
                "Auto-save mode: %.1f fps → saving to %s", auto_fps_, output_dir_.c_str());
        } else {
            RCLCPP_INFO(get_logger(),
                "Manual mode: press SPACE in the preview window to capture. "
                "Topic: %s  →  %s", topic_.c_str(), output_dir_.c_str());
        }
    }

private:
    std::string topic_, output_dir_;
    bool auto_save_, save_next_ = false;
    double auto_fps_;
    int frame_count_ = 0;
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr sub_;
    rclcpp::TimerBase::SharedPtr timer_;

    std::string timestampedFilename()
    {
        auto now = std::chrono::system_clock::now();
        auto t   = std::chrono::system_clock::to_time_t(now);
        std::ostringstream ss;
        ss << output_dir_ << "/frame_"
           << std::put_time(std::localtime(&t), "%Y%m%d_%H%M%S")
           << "_" << std::setw(5) << std::setfill('0') << frame_count_++
           << ".jpg";
        return ss.str();
    }

    void imageCallback(const sensor_msgs::msg::Image::ConstSharedPtr& msg)
    {
        cv::Mat frame;
        try {
            frame = cv_bridge::toCvShare(msg, "bgr8")->image.clone();
        } catch (cv_bridge::Exception& e) {
            RCLCPP_ERROR(get_logger(), "cv_bridge: %s", e.what());
            return;
        }

        // Show live preview (works on your dev machine's display)
        cv::putText(frame,
            "SPACE=save  A=auto toggle  Q=quit  Saved: " + std::to_string(frame_count_),
            {10, 30}, cv::FONT_HERSHEY_SIMPLEX, 0.7, {0,255,0}, 2);
        cv::imshow("K1 Camera — Ball Capture", frame);

        int key = cv::waitKey(1) & 0xFF;
        if (key == ' ' || save_next_) {
            save_next_ = false;
            std::string path = timestampedFilename();
            cv::imwrite(path, frame);
            RCLCPP_INFO(get_logger(), "Saved: %s", path.c_str());
        } else if (key == 'q' || key == 'Q') {
            rclcpp::shutdown();
        }
    }
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<ImageCaptureTool>());
    cv::destroyAllWindows();
    rclcpp::shutdown();
    return 0;
}