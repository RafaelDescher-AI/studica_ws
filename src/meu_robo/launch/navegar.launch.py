# Liga o simulador, os meus programas e o Nav2:
#   ros2 launch meu_robo navegar.launch.py
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import GroupAction, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node


def generate_launch_description():
    meu_robo = get_package_share_directory('meu_robo')
    studica_sim = get_package_share_directory('studica_sim')
    nav2_bringup = get_package_share_directory('nav2_bringup')

    medidas = os.path.join(meu_robo, 'config', 'robo.yaml')
    config_nav2 = os.path.join(meu_robo, 'config', 'nav2.yaml')

    # O simulador, sem publicar a posição real na TF (lição 12)
    simulador = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(studica_sim, 'launch', 'sim.launch.py')),
        launch_arguments={'truth_tf': 'false'}.items(),
    )

    receber_cmd_vel = Node(
        package='meu_robo',
        executable='receber_cmd_vel',
        parameters=[medidas],
        output='screen',
    )

    odometria = Node(
        package='meu_robo',
        executable='odometria',
        parameters=[medidas],
        output='screen',
    )

    # O Nav2: igual a "ros2 launch nav2_bringup navigation_launch.py params_file:=..."
    # Dentro de um GroupAction, para o params_file dele não se misturar com o do simulador.
    nav2 = GroupAction([
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(os.path.join(nav2_bringup, 'launch', 'navigation_launch.py')),
            launch_arguments={'params_file': config_nav2}.items(),
        ),
    ])

    return LaunchDescription([simulador, receber_cmd_vel, odometria, nav2])
