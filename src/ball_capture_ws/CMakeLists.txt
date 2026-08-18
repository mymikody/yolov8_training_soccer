cmake_minimum_required(VERSION 3.16)
project(ball_capture_ws CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_BUILD_TYPE Release)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)

include_directories(${OpenCV_INCLUDE_DIRS})

add_executable(image_capture_tool src/ImageCaptureTool.cpp)
ament_target_dependencies(image_capture_tool rclcpp sensor_msgs cv_bridge)
target_link_libraries(image_capture_tool ${OpenCV_LIBS})

install(TARGETS image_capture_tool DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config DESTINATION share/${PROJECT_NAME})

ament_package()