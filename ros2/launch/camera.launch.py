from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    arguments = [
        DeclareLaunchArgument("camera_brand", default_value="hik"),
        DeclareLaunchArgument("serial_number"),
        DeclareLaunchArgument("image_topic", default_value="image_raw"),
        DeclareLaunchArgument("frame_id", default_value="camera_optical_frame"),
        DeclareLaunchArgument("camera_info_url", default_value=""),
        DeclareLaunchArgument("auto_white_balance", default_value="false"),
        DeclareLaunchArgument("exposure_time", default_value="2000"),
        DeclareLaunchArgument("gain", default_value="1.0"),
        DeclareLaunchArgument("gamma", default_value="1.0"),
        DeclareLaunchArgument("flip", default_value="false"),
        DeclareLaunchArgument("mirror", default_value="false"),
        DeclareLaunchArgument("qos_depth", default_value="5"),
    ]

    camera_node = Node(
        package="rb26_camera",
        executable="camera_node",
        name="camera",
        output="screen",
        parameters=[{
            "camera_brand": LaunchConfiguration("camera_brand"),
            "serial_number": LaunchConfiguration("serial_number"),
            "image_topic": LaunchConfiguration("image_topic"),
            "frame_id": LaunchConfiguration("frame_id"),
            "camera_info_url": LaunchConfiguration("camera_info_url"),
            "auto_white_balance": LaunchConfiguration("auto_white_balance"),
            "exposure_time": LaunchConfiguration("exposure_time"),
            "gain": LaunchConfiguration("gain"),
            "gamma": LaunchConfiguration("gamma"),
            "flip": LaunchConfiguration("flip"),
            "mirror": LaunchConfiguration("mirror"),
            "qos_depth": LaunchConfiguration("qos_depth"),
        }],
    )

    return LaunchDescription(arguments + [camera_node])
