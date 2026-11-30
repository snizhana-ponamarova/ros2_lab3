from pathlib import Path
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    config = Path(get_package_share_directory("lab3_robot")) / "config"
    description = (config / "robot.urdf").read_text()
    return LaunchDescription([
        Node(package="robot_state_publisher", executable="robot_state_publisher",
             parameters=[{"robot_description": description}], output="screen"),
        Node(package="controller_manager", executable="ros2_control_node",
             parameters=[str(config / "controllers.yaml")],
             remappings=[("~/robot_description", "/robot_description")], output="screen"),
        Node(package="controller_manager", executable="spawner",
             arguments=["joint_state_broadcaster", "-c", "/controller_manager"], output="screen"),
        Node(package="controller_manager", executable="spawner",
             arguments=["joint_controller", "-c", "/controller_manager"], output="screen"),
        Node(package="controller_manager", executable="spawner",
             arguments=["backup_controller", "--inactive", "-c", "/controller_manager"], output="screen"),
    ])
