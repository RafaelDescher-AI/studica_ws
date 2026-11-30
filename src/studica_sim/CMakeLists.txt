# studica_sim — só para o PC: modelo URDF do robô omni e configuração do RViz.
# A simulação em si fica no manual_composition do studica_control (versão de PC).
cmake_minimum_required(VERSION 3.8)
project(studica_sim)

find_package(ament_cmake REQUIRED)

install(DIRECTORY launch rviz urdf DESTINATION share/${PROJECT_NAME})

ament_package()
