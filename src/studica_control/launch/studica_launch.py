# studica_launch.py — VERSÃO DE PC.
#
# Mesmo nome, mesmo argumento params_file e mesma estrutura do launch oficial
# da Studica. Diferenças, porque aqui não existe VMX:
#   - roda o manual_composition SIMULADO, sem "sudo -E" (o oficial precisa de
#     root para o pigpio acessar o hardware);
#   - carrega também o sim.yaml (arena e geometria do robô, só do simulador);
#   - truth_tf:=false faz o simulador parar de publicar a posição real no TF,
#     para a sua odometria publicar odom -> base_link.
#
#   ros2 launch studica_control studica_launch.py
#   ros2 launch studica_control studica_launch.py params_file:=/caminho/do/seu/params.yaml
from launch import LaunchDescription
from launch.actions import ExecuteProcess, DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from ament_index_python.packages import get_package_share_directory, get_package_prefix
import os

def generate_launch_description():

    pkg_prefix = get_package_prefix('studica_control')
    pkg_share  = get_package_share_directory('studica_control')

    exec_path      = os.path.join(pkg_prefix, 'lib', 'studica_control', 'manual_composition')
    default_params = os.path.join(pkg_share, 'config', 'params.yaml')
    default_sim    = os.path.join(pkg_share, 'config', 'sim.yaml')

    params_arg = DeclareLaunchArgument(
        'params_file',
        default_value=default_params,
        description='Path to params.yaml. Override to use a config from your own project: '
                    'params_file:=/path/to/your/params.yaml',
    )
    sim_arg = DeclareLaunchArgument(
        'sim_file',
        default_value=default_sim,
        description='(so no PC) Arena e geometria do robo simulado',
    )
    truth_arg = DeclareLaunchArgument(
        'truth_tf',
        default_value='true',
        description='(so no PC) true: simulador publica world->base_link real. '
                    'false: sua odometria publica odom->base_link',
    )

    manual_composition = ExecuteProcess(
        cmd=[
            exec_path,
            '--ros-args',
            '--params-file', LaunchConfiguration('params_file'),
            '--params-file', LaunchConfiguration('sim_file'),
            '-p', ['sim.publish_tf:=', LaunchConfiguration('truth_tf')],
        ],
        output='screen',
    )

    return LaunchDescription([params_arg, sim_arg, truth_arg, manual_composition])
