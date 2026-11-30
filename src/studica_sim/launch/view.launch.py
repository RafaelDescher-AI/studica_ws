# Mostra o robô no RViz: robot_state_publisher (URDF -> TF) + RViz.
# Não inicia o robô. Use junto com o studica_launch.py (simulado no PC ou real no robô):
#
#   Terminal 1:  ros2 launch studica_control studica_launch.py
#   Terminal 2:  ros2 launch studica_sim view.launch.py
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import Command, LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    control = get_package_share_directory('studica_control')
    share = get_package_share_directory('studica_sim')

    args = [
        DeclareLaunchArgument('params_file', default_value=os.path.join(control, 'config', 'params.yaml'),
                              description='params.yaml da Studica (nomes dos sensores)'),
        DeclareLaunchArgument('sim_file', default_value=os.path.join(control, 'config', 'sim.yaml'),
                              description='sim.yaml (medidas do robo)'),
    ]

    robot_description = ParameterValue(
        Command(['xacro ', os.path.join(share, 'urdf', 'omni_robot.urdf.xacro'),
                 ' params_file:=', LaunchConfiguration('params_file'),
                 ' sim_file:=', LaunchConfiguration('sim_file')]),
        value_type=str)

    rsp = Node(package='robot_state_publisher', executable='robot_state_publisher',
               parameters=[{'robot_description': robot_description}], output='log')
    rviz = Node(package='rviz2', executable='rviz2',
                arguments=['-d', os.path.join(share, 'rviz', 'sim.rviz')], output='log')

    return LaunchDescription(args + [rsp, rviz])
