# studica_control — VERSÃO DE PC do pacote da Studica (https://github.com/Studica-Robotics/ROS2)
#
# Igual ao oficial:
#   - msg/, srv/, config/params_template.yaml e os 26 exemplos (C++ e Python),
#     copiados sem mudança, nos mesmos caminhos
#   - executável manual_composition e launch/studica_launch.py com os mesmos nomes
#
# Diferente do oficial (porque a VMX não existe no PC):
#   - manual_composition é um SIMULADOR (src/manual_composition.cpp), não o driver.
#     Ele cria os mesmos nós, tópicos e serviços a partir do mesmo params.yaml.
#   - Não usa a VMX HAL, o pigpio nem a biblioteca drivers/, e não roda como root.
#
# Como o nome do pacote e dos executáveis é o mesmo, todo código e launch file
# que você escrever contra este pacote funciona sem mudanças no robô real.
cmake_minimum_required(VERSION 3.8)
project(studica_control)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(visualization_msgs REQUIRED)
find_package(tf2_ros REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/ColoreColorMsg.msg"
  "msg/ColoreMatch.msg"
  "msg/DutyCycleEncoderMsg.msg"
  "msg/EncoderMsg.msg"
  "msg/InitializeParams.msg"
  "msg/ParsecZoneMsg.msg"
  "srv/ControlImu.srv"
  "srv/SetData.srv"
  DEPENDENCIES std_msgs
)

rosidl_get_typesupport_target(cpp_typesupport_target "${PROJECT_NAME}" "rosidl_typesupport_cpp")

# ---- manual_composition (simulador) ----
add_executable(manual_composition src/manual_composition.cpp)
target_compile_features(manual_composition PUBLIC cxx_std_17)
target_include_directories(manual_composition PRIVATE src)
ament_target_dependencies(manual_composition
  rclcpp std_msgs std_srvs sensor_msgs geometry_msgs nav_msgs visualization_msgs tf2_ros)
target_link_libraries(manual_composition "${cpp_typesupport_target}")

install(TARGETS manual_composition
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY
  config
  DESTINATION share/${PROJECT_NAME}
)

# ---- C++ examples (iguais aos oficiais) ----
set(cpp_example_targets
  titan_example
  imu_example
  servo_example
  ultrasonic_example
  sharp_example
  encoder_example
  dc_encoder_example
  dio_example
  cobra_example
  colore_example
  gamepad_example
  light_tower_example
  parsec_example
)

foreach(target ${cpp_example_targets})
  add_executable(${target} src/components/examples/cpp/${target}.cpp)
  ament_target_dependencies(${target} rclcpp std_msgs sensor_msgs geometry_msgs)
  target_link_libraries(${target} "${cpp_typesupport_target}")
endforeach()

install(TARGETS ${cpp_example_targets}
  DESTINATION lib/${PROJECT_NAME}
)

# ---- Python examples (iguais aos oficiais) ----
set(python_example_scripts
  src/components/examples/python/titan_example.py
  src/components/examples/python/imu_example.py
  src/components/examples/python/servo_example.py
  src/components/examples/python/ultrasonic_example.py
  src/components/examples/python/sharp_example.py
  src/components/examples/python/encoder_example.py
  src/components/examples/python/dc_encoder_example.py
  src/components/examples/python/dio_example.py
  src/components/examples/python/cobra_example.py
  src/components/examples/python/colore_example.py
  src/components/examples/python/gamepad_example.py
  src/components/examples/python/light_tower_example.py
  src/components/examples/python/parsec_example.py
)

install(PROGRAMS ${python_example_scripts}
  DESTINATION lib/${PROJECT_NAME}
)

ament_export_dependencies(rosidl_default_runtime)
ament_package()
