cmake_minimum_required(VERSION 3.16)
project(rb26_camera)

set(CMAKE_CXX_STANDARD 17)

include_directories(rb26SDK)
add_subdirectory(rb26SDK)

find_package(OpenCV REQUIRED)

add_executable(demo demo2.cpp)

target_include_directories(demo PRIVATE rb26SDK)

target_link_libraries(demo PRIVATE
    rb26SDK
)

# ROS2 support is enabled when the workspace has been sourced. It can also be
# selected explicitly with -DRB26_BUILD_ROS2=ON.
set(RB26_BUILD_ROS2_DEFAULT OFF)
if(DEFINED ENV{AMENT_PREFIX_PATH} AND NOT "$ENV{AMENT_PREFIX_PATH}" STREQUAL "")
    set(RB26_BUILD_ROS2_DEFAULT ON)
endif()
option(RB26_BUILD_ROS2 "Build the ROS2 camera publisher" ${RB26_BUILD_ROS2_DEFAULT})

if(RB26_BUILD_ROS2)
    find_package(ament_cmake REQUIRED)
    find_package(camera_info_manager REQUIRED)
    find_package(image_transport REQUIRED)
    find_package(rclcpp REQUIRED)
    find_package(sensor_msgs REQUIRED)

    add_executable(camera_node ros2/src/camera_node.cpp)
    target_link_libraries(camera_node rb26SDK)
    ament_target_dependencies(camera_node
        camera_info_manager
        image_transport
        rclcpp
        sensor_msgs
    )

    install(TARGETS camera_node
        DESTINATION lib/${PROJECT_NAME}
    )
    install(DIRECTORY ros2/launch
        DESTINATION share/${PROJECT_NAME}
        PATTERN "__pycache__" EXCLUDE
    )

    ament_package()
endif()
