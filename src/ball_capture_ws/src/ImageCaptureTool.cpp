#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <filesystem>

class ImageCaptureTool : public rclcpp::Node
{
public:
    ImageCaptureTool() : Node("image_capture_tool"), frame_count_(0)
    {
        this->declare_parameter<std::string>("topic", "/StereoNetNode/rectified_image");
        this->declare_parameter<std::string>("output_dir", "/tmp/images");

        topic_ = this->get_parameter("topic").as_string();
        output_dir_ = this->get_parameter("output_dir").as_string();

        std::filesystem::create_directories(output_dir_);

        subscription_ = this->create_subscription<sensor_msgs::msg::Image>(
            topic_, 10,
            std::bind(&ImageCaptureTool::callback, this, std::placeholders::_1));

        RCLCPP_INFO(this->get_logger(), "Saving images to: %s", output_dir_.c_str());
    }

private:
    void callback(const sensor_msgs::msg::Image::SharedPtr msg)
    {
        cv::Mat frame = cv_bridge::toCvCopy(msg, "bgr8")->image;

        std::string filename = output_dir_ + "/frame_" + std::to_string(frame_count_++) + ".jpg";
        cv::imwrite(filename, frame);

        RCLCPP_INFO(this->get_logger(), "Saved %s", filename.c_str());
    }

    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr subscription_;
    std::string topic_;
    std::string output_dir_;
    int frame_count_;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<ImageCaptureTool>());
    rclcpp::shutdown();
    return 0;
}