cmake_minimum_required(VERSION 3.8)
project(meu_robo)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(studica_control REQUIRED)
find_package(SDL2 REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(nav2_msgs REQUIRED)

add_executable(rodar_motor src/rodar_motor.cpp)
target_include_directories(rodar_motor PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_compile_features(rodar_motor PUBLIC c_std_99 cxx_std_17)  # Require C99 and C++17
ament_target_dependencies(
  rodar_motor
  "rclcpp"
  "std_msgs"
  "sensor_msgs"
  "studica_control"
)

install(TARGETS rodar_motor
  DESTINATION lib/${PROJECT_NAME})

add_executable(ler_encoder src/ler_encoder.cpp)
ament_target_dependencies(ler_encoder rclcpp std_msgs)
install(TARGETS ler_encoder DESTINATION lib/${PROJECT_NAME})

add_executable(os_dois_ne src/os_dois_ne.cpp)
ament_target_dependencies(os_dois_ne rclcpp std_msgs)
install(TARGETS os_dois_ne DESTINATION lib/${PROJECT_NAME})

add_executable(tres_motores src/tres_motores.cpp)
ament_target_dependencies(tres_motores rclcpp std_msgs)
install(TARGETS tres_motores DESTINATION lib/${PROJECT_NAME})

add_executable(os_tres_ne src/os_tres_ne.cpp)
ament_target_dependencies(os_tres_ne rclcpp std_msgs)
install(TARGETS os_tres_ne DESTINATION lib/${PROJECT_NAME})

add_executable(cinematica src/cinematica.cpp)
ament_target_dependencies(cinematica rclcpp std_msgs)
install(TARGETS cinematica DESTINATION lib/${PROJECT_NAME})

add_executable(1cinematica_experiments src/1cinematica_experiments.cpp)
ament_target_dependencies(1cinematica_experiments rclcpp std_msgs)
install(TARGETS 1cinematica_experiments DESTINATION lib/${PROJECT_NAME})

add_executable(receber_cmd_vel src/receber_cmd_vel.cpp)
ament_target_dependencies(receber_cmd_vel rclcpp std_msgs geometry_msgs)
install(TARGETS receber_cmd_vel DESTINATION lib/${PROJECT_NAME})

add_executable(teclado_wasd src/teclado_wasd.cpp)
ament_target_dependencies(teclado_wasd rclcpp geometry_msgs sensor_msgs)
target_link_libraries(teclado_wasd SDL2::SDL2)
install(TARGETS teclado_wasd DESTINATION lib/${PROJECT_NAME})

add_executable(odometria src/odometria.cpp)
ament_target_dependencies(odometria rclcpp std_msgs nav_msgs geometry_msgs tf2_ros)
install(TARGETS odometria DESTINATION lib/${PROJECT_NAME})

add_executable(andar_1m src/andar_1m.cpp)
ament_target_dependencies(andar_1m rclcpp geometry_msgs nav_msgs)
install(TARGETS andar_1m DESTINATION lib/${PROJECT_NAME})

add_executable(passeio_nav2 src/passeio_nav2.cpp)
ament_target_dependencies(passeio_nav2 rclcpp rclcpp_action nav2_msgs geometry_msgs)
install(TARGETS passeio_nav2 DESTINATION lib/${PROJECT_NAME})


install(DIRECTORY launch config DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)

  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
  
endif()

ament_package()
