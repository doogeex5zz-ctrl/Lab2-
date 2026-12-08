cmake_minimum_required(VERSION 3.8)
project(lab2_nodes)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(std_msgs REQUIRED)
find_package(lab2_interfaces REQUIRED)

add_executable(data_filter src/data_filter.cpp)
ament_target_dependencies(data_filter rclcpp std_msgs lab2_interfaces)

add_executable(reset_client src/reset_client.cpp)
ament_target_dependencies(reset_client rclcpp lab2_interfaces)

add_executable(array_action_server src/array_action_server.cpp)
ament_target_dependencies(array_action_server rclcpp rclcpp_action lab2_interfaces)

install(TARGETS
  data_filter
  reset_client
  array_action_server
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()