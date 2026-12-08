# Liga o simulador e os meus programas, com um comando só:
#   ros2 launch meu_robo robo.launch.py
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node


def generate_launch_description():
    # As pastas "share" dos pacotes, dentro do install/
    meu_robo = get_package_share_directory('meu_robo')
    studica_sim = get_package_share_directory('studica_sim')

    # O robo.yaml (a cópia que o colcon build pôs no install/)
    medidas = os.path.join(meu_robo, 'config', 'robo.yaml')

    # O simulador: igual a rodar "ros2 launch studica_sim sim.launch.py"
    simulador = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(studica_sim, 'launch', 'sim.launch.py'))
    )

    # Os meus programas: igual a "ros2 run meu_robo ..."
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

    teclado = Node(
        package='meu_robo',
        executable='teclado_wasd',
        output='screen',
    )

    # A lista de tudo que vai ser ligado
    return LaunchDescription([simulador, receber_cmd_vel, odometria, teclado])
