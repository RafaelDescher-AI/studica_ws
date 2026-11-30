# Lição 13: o Nav2 levando o robô até um ponto (só com a odometria)

**Objetivo:** usar o **Nav2**, o "piloto automático" do ROS, para levar o robô até um ponto da
arena. Primeiro você clica o ponto no RViz. Depois, um programa seu manda uma **lista de pontos**,
e o robô faz o passeio sozinho. Sem mapa e sem lidar: o Nav2 só vai saber onde o robô está pela
**sua odometria**.

**Antes de começar:** a [lição 12](12_visualizar_no_rviz.md) precisa estar feita: a sua odometria
publica o `/odom` **e** a TF `world` → `base_link`, e o seu `robo.rviz` está salvo.

---

## O que você precisa saber antes

### O que o Nav2 faz

Até agora, quem mandava no `/cmd_vel` era você, pelo teclado. O Nav2 é um conjunto de programas
que faz isso **sozinho**: você diz "vá para lá", e ele calcula o caminho e manda as velocidades.

```
você: "vá para (1.1, 1.5)"
        │
        ▼
  bt_navigator ─────────── o chefe: recebe o pedido e chama os outros
     │       │
     │       ▼
     │    planner_server ── desenha o caminho até lá (o /plan)
     ▼
  controller_server ────── segue o caminho: calcula vx, vy e w, 10 vezes por segundo
     │
     ▼
  velocity_smoother ────── suaviza (nada de trancos)
     │
     ▼
  /cmd_vel ──► receber_cmd_vel (lição 5) ──► motores
```

E para saber se está chegando, o Nav2 olha **onde o robô está**:

```
encoders ──► odometria (lições 8 e 12) ──► /odom e TF world → base_link ──► Nav2
```

### O que o Nav2 precisa, e você já tem

| O Nav2 precisa de | Você já tem | Desde |
|---|---|---|
| Alguém que obedeça o `/cmd_vel` | o `receber_cmd_vel` | lição 5 |
| A velocidade do robô no `/odom` | a `odometria` | lição 9 |
| A TF de um frame "da arena" até o `base_link` | a `odometria` publica `world` → `base_link` | lição 12 |

Por isso esta lição **não tem quase nada de C++ novo** no começo: o seu robô já fala a língua do
Nav2. O trabalho é **configurar** ele.

### Costmap: o mapa de "onde dá para passar"

O Nav2 planeja em cima de uma grade chamada **costmap** (mapa de custo). Cada quadradinho de 5 cm
diz se dá para passar ou não. Normalmente essa grade vem de um **mapa** da sala e de um **lidar**
(o sensor que enxerga as paredes em volta).

Aqui não tem nenhum dos dois. Então a grade fica **toda livre**. Consequência importante:

> **O Nav2 não sabe que as paredes existem.** Ele traça uma linha reta até o ponto. Se tiver uma
> parede no meio, o robô vai bater. **Quem escolhe pontos com caminho livre é você.**

### Sem mapa: o `world` faz o papel do `map`

O Nav2 espera um frame chamado `map` para planejar. Você não tem mapa, mas tem o `world`: o canto
da arena, que é exatamente de onde a sua odometria conta. Então, no arquivo de configuração, você
diz para o Nav2 usar o `world` no lugar do `map`. **Nenhum arquivo de mapa e nenhuma TF a mais.**

### Robô omni: andar de lado

O Nav2 vem configurado para robôs que **não andam de lado** (como um carrinho). O seu anda. No
arquivo de configuração, isso aparece como `vy` diferente de zero: o Nav2 pode mandar
`linear.y` no `/cmd_vel`, e o seu `receber_cmd_vel` já sabe obedecer.

### Ação: um pedido que demora

Para pedir "vá para lá", o Nav2 usa uma **ação** (*action*). É parecido com um serviço (o
`/sim/reset`), mas para coisas que **demoram**:

| | Serviço (`/sim/reset`) | Ação (`/follow_waypoints`) |
|---|---|---|
| Você manda | um pedido | um pedido (a lista de pontos) |
| Durante | nada, a resposta é na hora | ele avisa o progresso ("estou no ponto 2") |
| No fim | a resposta | o resultado ("não deu para chegar no ponto 3") |

O RViz usa a ação `navigate_to_pose` (um ponto). O seu programa vai usar a `follow_waypoints`
(uma lista de pontos, um depois do outro).

---

# Parte A: clicar um ponto no RViz

## Passo 1: instalar o Nav2

Confira se ele já está instalado:

```bash
ros2 pkg list | grep nav2_bringup
```

Se aparecer `nav2_bringup`, pode pular para o Passo 2. Se não aparecer nada, instale:

```bash
sudo apt update
sudo apt install ros-humble-navigation2 ros-humble-nav2-bringup
```

São dois pacotes: o `navigation2` é o Nav2 em si; o `nav2_bringup` tem os **launch files** prontos
para ligar ele. Depois de instalar, feche e abra o terminal (ou rode
`source /opt/ros/humble/setup.bash`).

## Passo 2: o arquivo de configuração do Nav2

O Nav2 tem **muitas** opções, e todas vêm de um `.yaml`, igual ao seu `robo.yaml` da lição 10.
Este arquivo já vem pronto: você só copia. As linhas que importam para o seu robô estão
explicadas logo depois.

```bash
code ~/studica_ws/src/meu_robo/config/nav2.yaml
```

Cole isto e salve:

```yaml
# Nav2 para o robô omni do simulador: sem mapa, sem lidar, só com a odometria.
# - O "mapa" é o frame world (a arena), o mesmo da sua odometria.
# - O robô anda de lado: vy diferente de zero.
# - Velocidade máxima: 0.3 m/s e 1.0 rad/s (o robô aguenta uns 0.7 m/s).

bt_navigator:
  ros__parameters:
    global_frame: world          # no lugar do "map"
    robot_base_frame: base_link
    odom_topic: /odom
    bt_loop_duration: 10
    default_server_timeout: 20
    # As peças da "árvore de comportamento" do chefe. Lista padrão do Nav2, não mexa.
    plugin_lib_names:
      - nav2_compute_path_to_pose_action_bt_node
      - nav2_compute_path_through_poses_action_bt_node
      - nav2_smooth_path_action_bt_node
      - nav2_follow_path_action_bt_node
      - nav2_spin_action_bt_node
      - nav2_wait_action_bt_node
      - nav2_assisted_teleop_action_bt_node
      - nav2_back_up_action_bt_node
      - nav2_drive_on_heading_bt_node
      - nav2_clear_costmap_service_bt_node
      - nav2_is_stuck_condition_bt_node
      - nav2_goal_reached_condition_bt_node
      - nav2_goal_updated_condition_bt_node
      - nav2_globally_updated_goal_condition_bt_node
      - nav2_is_path_valid_condition_bt_node
      - nav2_initial_pose_received_condition_bt_node
      - nav2_reinitialize_global_localization_service_bt_node
      - nav2_rate_controller_bt_node
      - nav2_distance_controller_bt_node
      - nav2_speed_controller_bt_node
      - nav2_truncate_path_action_bt_node
      - nav2_truncate_path_local_action_bt_node
      - nav2_goal_updater_node_bt_node
      - nav2_recovery_node_bt_node
      - nav2_pipeline_sequence_bt_node
      - nav2_round_robin_node_bt_node
      - nav2_transform_available_condition_bt_node
      - nav2_time_expired_condition_bt_node
      - nav2_path_expiring_timer_condition
      - nav2_distance_traveled_condition_bt_node
      - nav2_single_trigger_bt_node
      - nav2_goal_updated_controller_bt_node
      - nav2_is_battery_low_condition_bt_node
      - nav2_navigate_through_poses_action_bt_node
      - nav2_navigate_to_pose_action_bt_node
      - nav2_remove_passed_goals_action_bt_node
      - nav2_planner_selector_bt_node
      - nav2_controller_selector_bt_node
      - nav2_goal_checker_selector_bt_node
      - nav2_controller_cancel_bt_node
      - nav2_path_longer_on_approach_bt_node
      - nav2_wait_cancel_bt_node
      - nav2_spin_cancel_bt_node
      - nav2_back_up_cancel_bt_node
      - nav2_assisted_teleop_cancel_bt_node
      - nav2_drive_on_heading_cancel_bt_node
      - nav2_is_battery_charging_condition_bt_node

controller_server:
  ros__parameters:
    controller_frequency: 10.0
    min_x_velocity_threshold: 0.001
    min_y_velocity_threshold: 0.001   # omni: velocidade de lado também conta
    min_theta_velocity_threshold: 0.001
    failure_tolerance: 0.3
    progress_checker_plugin: "progress_checker"
    goal_checker_plugins: ["goal_checker"]
    controller_plugins: ["FollowPath"]

    # "Está andando?" Se não andar 20 cm em 10 s, desiste.
    progress_checker:
      plugin: "nav2_controller::SimpleProgressChecker"
      required_movement_radius: 0.2
      movement_time_allowance: 10.0

    # "Chegou?" A 10 cm do ponto e virado certo (0.2 rad = uns 11 graus).
    goal_checker:
      plugin: "nav2_controller::SimpleGoalChecker"
      xy_goal_tolerance: 0.10
      yaw_goal_tolerance: 0.20
      stateful: True

    # O controlador DWB: testa várias velocidades e escolhe a que segue melhor o caminho.
    FollowPath:
      plugin: "dwb_core::DWBLocalPlanner"
      min_vel_x: -0.3
      max_vel_x: 0.3
      min_vel_y: -0.3            # omni: anda de lado
      max_vel_y: 0.3
      max_vel_theta: 1.0
      min_speed_xy: 0.0
      max_speed_xy: 0.3
      min_speed_theta: 0.0
      acc_lim_x: 2.5
      acc_lim_y: 2.5
      acc_lim_theta: 3.2
      decel_lim_x: -2.5
      decel_lim_y: -2.5
      decel_lim_theta: -3.2
      vx_samples: 10             # quantas velocidades ele testa de cada tipo
      vy_samples: 10
      vtheta_samples: 10
      sim_time: 1.5
      linear_granularity: 0.05
      angular_granularity: 0.025
      transform_tolerance: 0.2
      xy_goal_tolerance: 0.10
      trans_stopped_velocity: 0.25
      short_circuit_trajectory_evaluation: True
      stateful: True
      # Os "juízes" que dão nota para cada velocidade testada.
      critics: ["RotateToGoal", "Oscillation", "BaseObstacle", "GoalAlign", "PathAlign", "PathDist", "GoalDist"]
      BaseObstacle.scale: 0.02
      PathAlign.scale: 32.0
      PathAlign.forward_point_distance: 0.1
      GoalAlign.scale: 24.0
      GoalAlign.forward_point_distance: 0.1
      PathDist.scale: 32.0
      GoalDist.scale: 24.0
      RotateToGoal.scale: 32.0
      RotateToGoal.slowing_factor: 5.0
      RotateToGoal.lookahead_time: -1.0

# A grade em volta do robô, que anda junto com ele.
local_costmap:
  local_costmap:
    ros__parameters:
      global_frame: world
      robot_base_frame: base_link
      update_frequency: 5.0
      publish_frequency: 2.0
      rolling_window: true
      width: 2
      height: 2
      resolution: 0.05
      robot_radius: 0.21         # o robot_radius do sim.yaml
      plugins: ["inflation_layer"]   # sem mapa e sem lidar: nada para marcar
      inflation_layer:
        plugin: "nav2_costmap_2d::InflationLayer"
        inflation_radius: 0.3
        cost_scaling_factor: 3.0
      always_send_full_costmap: True

# A grade da arena inteira, onde o caminho é planejado.
global_costmap:
  global_costmap:
    ros__parameters:
      global_frame: world
      robot_base_frame: base_link
      update_frequency: 1.0
      publish_frequency: 1.0
      # Sem mapa, o tamanho da grade vem daqui: 3 x 3 m, começando em (-0.25, -0.5).
      # Cobre a arena (2.46 x 2.00 m) com folga.
      width: 3
      height: 3
      origin_x: -0.25
      origin_y: -0.5
      resolution: 0.05
      robot_radius: 0.21
      track_unknown_space: false
      plugins: ["inflation_layer"]
      inflation_layer:
        plugin: "nav2_costmap_2d::InflationLayer"
        inflation_radius: 0.3
        cost_scaling_factor: 3.0
      always_send_full_costmap: True

planner_server:
  ros__parameters:
    expected_planner_frequency: 20.0
    planner_plugins: ["GridBased"]
    GridBased:
      plugin: "nav2_navfn_planner/NavfnPlanner"
      tolerance: 0.5
      use_astar: false
      allow_unknown: true

smoother_server:
  ros__parameters:
    smoother_plugins: ["simple_smoother"]
    simple_smoother:
      plugin: "nav2_smoother::SimpleSmoother"
      tolerance: 1.0e-10
      max_its: 1000
      do_refinement: True

# Manobras de "socorro" quando o robô empaca (girar, dar ré, esperar).
behavior_server:
  ros__parameters:
    costmap_topic: local_costmap/costmap_raw
    footprint_topic: local_costmap/published_footprint
    cycle_frequency: 10.0
    behavior_plugins: ["spin", "backup", "drive_on_heading", "assisted_teleop", "wait"]
    spin:
      plugin: "nav2_behaviors/Spin"
    backup:
      plugin: "nav2_behaviors/BackUp"
    drive_on_heading:
      plugin: "nav2_behaviors/DriveOnHeading"
    wait:
      plugin: "nav2_behaviors/Wait"
    assisted_teleop:
      plugin: "nav2_behaviors/AssistedTeleop"
    global_frame: world
    robot_base_frame: base_link
    transform_tolerance: 0.1
    simulate_ahead_time: 2.0
    max_rotational_vel: 1.0
    min_rotational_vel: 0.4
    rotational_acc_lim: 3.2

# Quem recebe a lista de pontos (a ação follow_waypoints).
waypoint_follower:
  ros__parameters:
    loop_rate: 20
    stop_on_failure: false        # se não chegar num ponto, vai para o próximo
    waypoint_task_executor_plugin: "wait_at_waypoint"
    wait_at_waypoint:
      plugin: "nav2_waypoint_follower::WaitAtWaypoint"
      enabled: True
      waypoint_pause_duration: 500   # para meio segundo em cada ponto (em ms)

# O último antes do /cmd_vel: limita a velocidade e tira os trancos.
velocity_smoother:
  ros__parameters:
    smoothing_frequency: 20.0
    scale_velocities: False
    feedback: "OPEN_LOOP"
    max_velocity: [0.3, 0.3, 1.0]      # vx, vy, w
    min_velocity: [-0.3, -0.3, -1.0]
    max_accel: [2.5, 2.5, 3.2]
    max_decel: [-2.5, -2.5, -3.2]
    odom_topic: "odom"
    odom_duration: 0.1
    deadband_velocity: [0.0, 0.0, 0.0]
    velocity_timeout: 1.0
```

### As linhas que importam para o seu robô

Quase tudo é o padrão do Nav2. O que foi mudado para o **seu** robô:

| Linha | Por quê |
|---|---|
| `global_frame: world` (em vários lugares) | O "mapa" é a arena. É o frame da sua odometria (lição 12) |
| `odom_topic: /odom` | Onde o Nav2 lê a velocidade do robô: o seu `/odom` |
| `min_vel_y: -0.3` / `max_vel_y: 0.3` e o `0.3` do meio no `max_velocity` | **Omni**: pode andar de lado. Num robô de carrinho, isso seria `0.0` |
| `max_vel_x: 0.3`, `max_vel_theta: 1.0` | Devagar, para dar tempo de ver. O robô aguenta mais |
| `robot_radius: 0.21` | O tamanho do robô. O mesmo `robot_radius` do `sim.yaml` |
| `plugins: ["inflation_layer"]` | Sem `static_layer` (o mapa) e sem `obstacle_layer` (o lidar). A grade fica toda livre |
| `width: 3`, `height: 3`, `origin_x`, `origin_y` | Sem mapa, o Nav2 não sabe o tamanho da arena. Você diz |
| `xy_goal_tolerance: 0.10` | A arena é pequena: "chegou" é estar a 10 cm. O padrão do Nav2 é 25 cm |

**Dois detalhes do `.yaml`:** `width: 3` é **sem ponto**, porque o Nav2 pede um número inteiro
ali (é o contrário da lição 10). E os espaços no começo das linhas continuam importando.

## Passo 3: um launch file para navegar

Você vai criar um launch **novo**, o `navegar.launch.py`, parecido com o `robo.launch.py`. A
diferença: **sem o teclado**, e **com o Nav2**.

Por que sem o teclado? O `teclado_wasd` publica no `/cmd_vel` 60 vezes por segundo, mesmo sem
nenhuma tecla apertada (ele manda "parado"). O Nav2 também publica no `/cmd_vel`. Com os dois
ligados, o `receber_cmd_vel` obedece um e depois o outro, e o robô treme.

```bash
code ~/studica_ws/src/meu_robo/launch/navegar.launch.py
```

Cole isto e salve:

```python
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
```

### O que tem de novo

| Parte | O que faz |
|---|---|
| `get_package_share_directory('nav2_bringup')` | A pasta do pacote que tem os launch files do Nav2 |
| `navigation_launch.py` | O launch do Nav2 que liga **só a navegação** (os programas do desenho lá de cima). Ele não liga mapa nem localização, que você não tem |
| `'params_file': config_nav2` | "Use o meu `nav2.yaml`" |
| `GroupAction([...])` | Uma "caixa" em volta do Nav2. Veja abaixo |

**Por que a caixa (`GroupAction`)?** O simulador **também** tem uma opção chamada `params_file` (a
do `params.yaml` da Studica). As opções de um launch "vazam" para os outros launch files do mesmo
arquivo. Sem a caixa, dependendo da ordem, o simulador poderia receber o `nav2.yaml` no lugar do
dele. Dentro do `GroupAction`, o `params_file` do Nav2 fica **só lá dentro**.

O `nav2.yaml` está na pasta `config`, e o `navegar.launch.py` na `launch`. As duas pastas já são
copiadas pelo `install(DIRECTORY launch config ...)` da lição 11, então o `CMakeLists.txt` **não
muda** nesta parte.

## Passo 4: avisar o `package.xml`

```bash
code ~/studica_ws/src/meu_robo/package.xml
```

Junto dos outros `<exec_depend>`:

```xml
  <exec_depend>nav2_bringup</exec_depend>
```

## Passo 5: compilar e rodar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
ros2 launch meu_robo navegar.launch.py
```

O terminal vai encher de mensagens: são os programas do Nav2 ligando. Espere aparecer:

```
[lifecycle_manager-...] [INFO] [lifecycle_manager_navigation]: Managed nodes are active
```

Quer dizer "o Nav2 está pronto". Pode demorar uns segundos. Antes disso, é normal aparecer alguns
avisos `Timed out waiting for transform from base_link to world`: o Nav2 ligou antes da sua
odometria começar a publicar a TF.

## Passo 6: o RViz e o primeiro ponto

No RViz, abra o seu: **File → Recent Configs → robo.rviz**. Agora acrescente 2 coisas:

1. **A ferramenta de escolher o ponto.** Na barra de cima do RViz, clique no **+** (o último botão)
   → **2D Goal Pose** → **OK**. Aparece o botão **2D Goal Pose** na barra.
2. **O caminho do Nav2.** **Add** → **By topic** → `/plan` → **Path** → **OK**. Escolha uma cor
   diferente do seu `/caminho` e do contorno verde (por exemplo, rosa: `255; 0; 255`).

Salve: **File → Save Config** (`Ctrl+S`). Como você abriu o `robo.rviz` da pasta `src`, ele salva
lá mesmo.

Agora o primeiro ponto. O robô começa na partida, virado para cima. Logo acima dele o caminho está
livre:

1. Clique em **2D Goal Pose**.
2. Clique **e segure** num ponto uns 80 cm acima do robô (perto de `x = 1.8`, `y = 1.2`).
3. Sem soltar, arraste para escolher para onde o robô vai ficar virado. Solte.

O que deve acontecer:

- Aparece a linha do `/plan`: o caminho que o Nav2 planejou (uma reta, porque está tudo livre).
- O robô anda até lá, devagar, e gira para ficar virado para onde a seta apontou.
- No terminal: `Goal succeeded`.

Teste mais alguns pontos. **Cuidado com as paredes do meio**: o Nav2 não sabe delas (veja "O que
você precisa saber antes"). Escolha pontos que dá para alcançar em linha reta.

Para ver o "passo a passo" pelo lado de fora, num segundo terminal:

```bash
ros2 topic echo /cmd_vel
```

São as velocidades que o Nav2 está mandando para o seu `receber_cmd_vel`. Repare que o
`linear.y` às vezes não é zero: ele está usando o "andar de lado" do robô omni.

---

# Parte B: um programa que manda uma lista de pontos

Clicar é bom para testar. Mas numa competição o robô tem que fazer o percurso **sozinho**. Agora é
um programa seu que pede para o Nav2: "passe por estes pontos, nesta ordem".

## O passeio

A arena tem duas paredes no meio, uma descendo do fundo e outra subindo da frente. O passeio faz um
zigue-zague por fora delas, sempre em linha reta e longe das paredes:

```
   y
2.00 ┌───────────────────────────────────────┐
1.75 │            ┃                          │
1.50 │     (5)    ┃   (2)◄───────(1)         │
1.25 │      ▲     ┃    │          ▲          │
1.00 │      │     ┃    │    ┃     │          │
0.75 │      │          ▼    ┃     │          │
0.50 │     (4)◄───────(3)   ┃     │          │
0.25 │                      ┃    (P)         │
0.00 └───────────────────────────────────────┘
     0    0.40  0.78 1.10 1.42  1.79       2.46  x

(P) = partida      ┃ = as duas paredes do meio
```

| Ponto | `x` | `y` |
|---|---|---|
| 1 | 1.79 | 1.50 |
| 2 | 1.10 | 1.50 |
| 3 | 1.10 | 0.50 |
| 4 | 0.40 | 0.50 |
| 5 | 0.40 | 1.50 |

## Passo 7: criar o `passeio_nav2.cpp`

```bash
code ~/studica_ws/src/meu_robo/src/passeio_nav2.cpp
```

```cpp
// Pede para o Nav2 passar por uma lista de pontos da arena (a ação follow_waypoints).
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/follow_waypoints.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

// Nome curto para o tipo da ação (senão teria que escrever o nome inteiro toda vez)
using FollowWaypoints = nav2_msgs::action::FollowWaypoints;

rclcpp::Node::SharedPtr no;

// Um ponto da arena, em metros, com o robô virado para a direita (w = 1)
geometry_msgs::msg::PoseStamped ponto(double x, double y) {
    geometry_msgs::msg::PoseStamped p;
    p.header.frame_id = "world";
    p.pose.position.x = x;
    p.pose.position.y = y;
    p.pose.orientation.w = 1.0;
    return p;
}

int main(int argc, char ** argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("passeio_nav2");

    auto cliente = rclcpp_action::create_client<FollowWaypoints>(no, "/follow_waypoints");

    RCLCPP_INFO(no->get_logger(), "Esperando o Nav2 ficar pronto...");
    cliente->wait_for_action_server();

    // O passeio: zigue-zague por fora das duas paredes do meio
    FollowWaypoints::Goal pedido;
    pedido.poses.push_back(ponto(1.79, 1.50));
    pedido.poses.push_back(ponto(1.10, 1.50));
    pedido.poses.push_back(ponto(1.10, 0.50));
    pedido.poses.push_back(ponto(0.40, 0.50));
    pedido.poses.push_back(ponto(0.40, 1.50));

    // 1) Mandar o pedido e esperar o Nav2 dizer se aceitou
    auto envio = cliente->async_send_goal(pedido);
    rclcpp::spin_until_future_complete(no, envio);
    auto aceito = envio.get();

    if (!aceito) {
        RCLCPP_ERROR(no->get_logger(), "O Nav2 recusou o pedido");
        rclcpp::shutdown();
        return 1;
    }
    RCLCPP_INFO(no->get_logger(), "Pedido aceito, andando...");

    // 2) Esperar o robô terminar o passeio inteiro
    auto fim = cliente->async_get_result(aceito);
    rclcpp::spin_until_future_complete(no, fim);
    auto resultado = fim.get();

    RCLCPP_INFO(no->get_logger(), "Terminou! Pontos que não deu para alcançar: %zu",
                resultado.result->missed_waypoints.size());

    rclcpp::shutdown();
    return 0;
}
```

### O que cada parte faz

| Parte | O que faz |
|---|---|
| `using FollowWaypoints = ...;` | Um apelido. `FollowWaypoints` passa a valer `nav2_msgs::action::FollowWaypoints` |
| `ponto(x, y)` | Monta uma posição da arena. O `frame_id = "world"` diz "estes números são do canto da arena". O `w = 1` quer dizer `theta = 0`: virado para a direita |
| `rclcpp_action::create_client<...>(no, "/follow_waypoints")` | O "cliente" da ação: quem **pede**. Parecido com o `create_publisher` |
| `cliente->wait_for_action_server()` | Fica parado até o Nav2 estar pronto. Pode ligar o programa antes do Nav2, sem problema |
| `FollowWaypoints::Goal pedido;` | O pedido. Ele só tem uma coisa: a lista `poses` |
| `async_send_goal(pedido)` | Manda o pedido. "async" quer dizer que ele **não espera** a resposta: devolve um "vale-resposta" (`envio`) |
| `rclcpp::spin_until_future_complete(no, envio)` | "Fique rodando o ROS até o vale-resposta ficar pronto". É o que faz o programa esperar |
| `envio.get()` | Pega a resposta: o Nav2 aceitou ou não? Se recusou, vem vazio, e o `if (!aceito)` pega |
| `async_get_result(aceito)` e o segundo `spin_until_future_complete` | A mesma coisa de novo, agora esperando o **fim** do passeio. Essa espera demora: é o passeio todo |
| `resultado.result->missed_waypoints` | A lista dos pontos que o Nav2 **não** conseguiu alcançar. Vazia = deu tudo certo |

Repare no padrão, que aparece **duas vezes**: pede → `spin_until_future_complete` → `get()`. Uma
para "aceitou?", outra para "terminou?".

Todos os pontos têm `w = 1`, então em **cada** ponto o robô gira para a direita antes de seguir.
É o jeito mais simples: veja "Para experimentar" para mudar.

## Passo 8: avisar o `CMakeLists.txt` e o `package.xml`

```bash
code ~/studica_ws/src/meu_robo/CMakeLists.txt
```

Junto dos outros `find_package`:

```cmake
find_package(rclcpp_action REQUIRED)
find_package(nav2_msgs REQUIRED)
```

E, depois do bloco do `odometria`, o programa novo:

```cmake
add_executable(passeio_nav2 src/passeio_nav2.cpp)
ament_target_dependencies(passeio_nav2 rclcpp rclcpp_action nav2_msgs geometry_msgs)
install(TARGETS passeio_nav2 DESTINATION lib/${PROJECT_NAME})
```

No `package.xml`, junto dos outros `<depend>`:

```xml
  <depend>rclcpp_action</depend>
  <depend>nav2_msgs</depend>
```

## Passo 9: compilar e fazer o passeio

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
```

Ligue tudo do zero (o robô tem que começar na partida):

```bash
ros2 launch meu_robo navegar.launch.py
```

Espere o `Managed nodes are active`. Abra o seu `robo.rviz`. Num **segundo terminal** (com o
`source`):

```bash
ros2 run meu_robo passeio_nav2
```

```
[INFO] [passeio_nav2]: Esperando o Nav2 ficar pronto...
[INFO] [passeio_nav2]: Pedido aceito, andando...
```

O robô faz o zigue-zague sozinho, parando meio segundo em cada ponto. No RViz, o `/plan` mostra o
trecho atual, e o seu `/caminho` vai desenhando o percurso. No fim:

```
[INFO] [passeio_nav2]: Terminou! Pontos que não deu para alcançar: 0
```

Durante o passeio, olhe o **contorno verde** (o robô de verdade) e o desenho 3D (a sua odometria).
No fim, eles estão um pouco separados: o Nav2 levou o robô até onde a **odometria** acha que é o
ponto 5. O erro da odometria vira erro de posição.

**Pronto: lição concluída.** O robô vai sozinho de um ponto a outro, e quem diz os pontos é um
programa seu.

---

## O limite desta lição

- **O Nav2 é cego.** Sem mapa e sem lidar, ele não sabe das paredes nem de obstáculos. Os pontos
  do passeio foram escolhidos com o caminho livre em linha reta. Ponto no lugar errado = robô na
  parede.
- **O Nav2 só sabe o que a odometria sabe.** Se a odometria errar 5 cm, o robô para 5 cm longe do
  ponto, e o Nav2 acha que chegou. No passeio, os pontos ficam a uns 10 cm das paredes: se o erro
  crescer, o robô de verdade raspa nelas. Corrigir isso precisa de sensores que vejam a arena (uma
  lição futura).
- **Bater na parede engana tudo.** Se o robô de verdade bater, as rodas continuam girando, a
  odometria continua andando (lição 12) e o Nav2 acha que está tudo certo.
- **O robô anda "de frente".** Os juízes `PathAlign` e `GoalAlign` do `nav2.yaml` dão nota melhor
  para o robô virado para onde está indo, como um carrinho. Ele usa o andar de lado só para
  pequenas correções. Veja "Para experimentar".
- **Sem o teclado.** O `navegar.launch.py` não tem o `teclado_wasd` (Passo 3). Para dirigir com o
  teclado, use o `robo.launch.py`.

---

## Para experimentar

- **Um ponto pelo terminal.** Com o Nav2 ligado, dá para pedir um ponto sem RViz e sem programa:

  ```bash
  ros2 action send_goal /navigate_to_pose nav2_msgs/action/NavigateToPose "{pose: {header: {frame_id: world}, pose: {position: {x: 1.79, y: 1.2}, orientation: {w: 1.0}}}}" --feedback
  ```

  O `--feedback` mostra o progresso enquanto ele anda (a distância que falta, por exemplo).

- **Andar de lado de verdade.** No `nav2.yaml`, troque a linha dos `critics` por:

  ```yaml
      critics: ["RotateToGoal", "Oscillation", "BaseObstacle", "PathDist", "GoalDist", "Twirling"]
      Twirling.scale: 5.0
  ```

  Tirou os juízes que querem o robô "de frente" e pôs o `Twirling`, que dá nota pior para quem
  gira à toa. Rode o `colcon build`, ligue o launch e o passeio. O robô vai de um ponto ao outro
  **sem virar**, andando de lado como um robô omni de verdade.

- **Sem girar em cada ponto.** O robô começa virado para cima (`theta = 90°`). Para ele ficar
  assim no passeio todo, os pontos precisam de `z = 0.707` e `w = 0.707` (é o `sin` e o `cos` de
  45°, a metade de 90°, igual à conta do `/odom` da lição 8). Mude a função `ponto` e compare.

- **Ver a grade.** No RViz, **Add** → **By topic** → `/global_costmap/costmap` → **Map**. Aparece a
  grade 3 x 3 m que você configurou. Ela fica toda "livre", menos uma rodinha em volta do robô.

- **Um ponto atrás da parede.** Mande um ponto do outro lado da parede de baixo (por exemplo,
  `x = 1.1`, `y = 0.3`) direto da partida. O `/plan` passa **por dentro** da parede. O que o robô
  de verdade faz? E a sua odometria?

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `Package 'nav2_bringup' not found` | O Nav2 não está instalado (Passo 1), ou faltou o `source /opt/ros/humble/setup.bash` |
| `file 'navegar.launch.py' was not found` | Faltou o `colcon build` depois de criar o arquivo |
| `Timed out waiting for transform from base_link to world` **sem parar** | A sua odometria não está publicando a TF. Confira a lição 12: `ros2 run tf2_ros tf2_echo world base_link` tem que mostrar números |
| O Nav2 nunca fala `Managed nodes are active` | Algum programa do Nav2 não ligou. Role o terminal para cima e procure a **primeira** linha `[ERROR]`. Quase sempre é um erro de digitação no `nav2.yaml` (um espaço a mais ou a menos no começo da linha) |
| Erro falando de `width` (ou `height`) e `invalid type` | Você escreveu `width: 3.0`. Ali é sem ponto: `width: 3` (o mesmo para o `height`) |
| O `/plan` aparece, mas o robô não anda | O `receber_cmd_vel` não está rodando, ou não está recebendo. Confira com `ros2 topic echo /cmd_vel`: se tem números, o problema está no `receber_cmd_vel` |
| O robô treme, anda e para sem parar | Tem outro programa publicando no `/cmd_vel`. Veja quem publica com `ros2 topic info /cmd_vel --verbose`: só podem aparecer o `velocity_smoother` e o `behavior_server` (as manobras de socorro), os dois do Nav2. Se aparecer o `teclado_wasd`, feche ele |
| `Failed to create plan` ou o pedido é recusado | O ponto está fora da grade de 3 x 3 m. Clique dentro da arena |
| O robô fica girando ou indo e voltando perto do ponto | O `xy_goal_tolerance` está pequeno demais para o robô. Tente `0.15` nos **dois** lugares do `nav2.yaml` (no `goal_checker` e no `FollowPath`) |
| O RViz não tem o botão **2D Goal Pose** | Faltou acrescentar a ferramenta (Passo 6), ou o RViz abriu o arquivo do simulador: **File → Recent Configs → robo.rviz** |
| `passeio_nav2` fica parado em `Esperando o Nav2 ficar pronto...` | O Nav2 ainda não ligou (espere o `Managed nodes are active`) ou não está rodando |
| `error: 'rclcpp_action' has not been declared` | Faltou o `rclcpp_action` no `ament_target_dependencies(passeio_nav2 ...)` ou o `#include "rclcpp_action/rclcpp_action.hpp"` |
| `Terminou! Pontos que não deu para alcançar: 2` | O Nav2 desistiu de 2 pontos. Olhe o terminal do launch: ele diz por quê (por exemplo, o robô não andou o bastante em 10 s, porque bateu) |
