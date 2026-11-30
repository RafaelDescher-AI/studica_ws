# Tudo em um comando: o VMX simulado (studica_launch.py) + o robô no RViz (view.launch.py).
#
#   ros2 launch studica_sim sim.launch.py
#   ros2 launch studica_sim sim.launch.py rviz:=false
#   ros2 launch studica_sim sim.launch.py truth_tf:=false      # sua odometria publica odom -> base_link
#   ros2 launch studica_sim sim.launch.py params_file:=/caminho/do/seu/params.yaml
#
# É o mesmo que rodar em dois terminais:
#   ros2 launch studica_control studica_launch.py
#   ros2 launch studica_sim view.launch.py
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.conditions import IfCondition
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration


def generate_launch_description():
    control = get_package_share_directory('studica_control')
    share = get_package_share_directory('studica_sim')

    args = [
        DeclareLaunchArgument('params_file', default_value=os.path.join(control, 'config', 'params.yaml'),
                              description='params.yaml no formato da Studica'),
        DeclareLaunchArgument('sim_file', default_value=os.path.join(control, 'config', 'sim.yaml'),
                              description='arena e geometria do robo simulado'),
        DeclareLaunchArgument('truth_tf', default_value='true',
                              description='true: simulador publica world->base_link real. '
                                          'false: sua odometria publica odom->base_link'),
        DeclareLaunchArgument('rviz', default_value='true', description='Abrir o RViz'),
    ]
    files = {'params_file': LaunchConfiguration('params_file'), 'sim_file': LaunchConfiguration('sim_file')}

    robot = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(control, 'launch', 'studica_launch.py')),
        launch_arguments={**files, 'truth_tf': LaunchConfiguration('truth_tf')}.items())

    view = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(share, 'launch', 'view.launch.py')),
        launch_arguments=files.items(),
        condition=IfCondition(LaunchConfiguration('rviz')))

    return LaunchDescription(args + [robot, view])
