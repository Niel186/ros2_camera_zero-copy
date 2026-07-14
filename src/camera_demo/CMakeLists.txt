cmake_minimum_required(VERSION 3.8)
project(camera_demo)

# 默认使用 C++17
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(OpenCV REQUIRED)
find_package(builtin_interfaces REQUIRED)

# 自定义消息
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/FrameImage.msg"
  "msg/ZeroCopyFrameImage.msg"
  DEPENDENCIES std_msgs sensor_msgs builtin_interfaces
)

# 发布者节点
add_executable(publisher_node src/publisher_node.cpp)
ament_target_dependencies(publisher_node rclcpp std_msgs sensor_msgs)
target_link_libraries(publisher_node ${OpenCV_LIBS})  # 发布者未使用，但无妨
rosidl_target_interfaces(publisher_node ${PROJECT_NAME} "rosidl_typesupport_cpp")

# 订阅者节点
add_executable(subscriber_node src/subscriber_node.cpp)
ament_target_dependencies(subscriber_node rclcpp std_msgs sensor_msgs OpenCV)
target_link_libraries(subscriber_node ${OpenCV_LIBS})
rosidl_target_interfaces(subscriber_node ${PROJECT_NAME} "rosidl_typesupport_cpp")

install(TARGETS
  publisher_node
  subscriber_node
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()