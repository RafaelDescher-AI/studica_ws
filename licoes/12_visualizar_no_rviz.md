# Lição 12: ver no RViz o que a sua odometria acha (TF e caminho)

**Objetivo:** fazer o desenho do robô no RViz mostrar **onde a sua odometria acha que ele está**,
e desenhar o **caminho** que ela calculou. Do lado, o simulador continua mostrando onde o robô
**está de verdade**. Assim você vê o erro da odometria com os próprios olhos.

**Antes de começar:** a [lição 11](11_launch_file.md) precisa estar feita. Você vai mudar o
`odometria.cpp` e o `robo.launch.py`.

---

## O que você precisa saber antes

### TF: a árvore de "onde está cada coisa"

O RViz desenha cada peça do robô (rodas, sensores, a torre...) no lugar certo. Ele descobre esse
lugar pela **TF**: uma árvore em que cada galho diz "a peça B está **aqui** em relação à peça A".
Cada peça da árvore se chama **frame**.

```
world                     ← o canto de baixo à esquerda da arena
└── base_link             ← o centro do robô
    ├── wheel_m0_link     ← roda do motor 0
    ├── wheel_m1_link
    ├── wheel_m2_link
    ├── imu_link
    ├── ... (sensores, torre, garra)
```

Tem **dois** tipos de galho:

| Galho | Quem publica | Muda? |
|---|---|---|
| `base_link` → rodas, sensores, torre | o `robot_state_publisher`, lendo o **URDF** | Não: a roda está sempre no mesmo lugar do robô |
| `world` → `base_link` | **hoje:** o simulador. **Depois desta lição:** a sua odometria | Sim: é o robô andando pela arena |

### O URDF já existe

O **URDF** é o arquivo que descreve o robô: as peças, os tamanhos e onde cada uma está presa. O do
seu robô já vem pronto no simulador:
[omni_robot.urdf.xacro](../src/studica_sim/urdf/omni_robot.urdf.xacro). Ele lê as medidas do mesmo
`sim.yaml` da física, então o desenho bate com o robô simulado.

O `sim.launch.py` já liga o `robot_state_publisher`, que lê o URDF e publica os galhos de baixo
(`base_link` → rodas, sensores...). Você **não precisa mexer em nada disso**.

### O galho que importa: `world` → `base_link`

Esse é o galho que diz "o robô está **aqui** na arena". Hoje quem publica é o **simulador**, com a
posição **real**. Por isso o desenho do robô sempre está certo: é cola.

O `sim.launch.py` tem uma opção para desligar isso: `truth_tf:=false`. Com ela, o simulador
**para** de publicar o `world` → `base_link`, e quem tem que publicar é **você**, com os números da
sua odometria:

```
                    truth_tf:=true (até agora)     truth_tf:=false (esta lição)
world → base_link   o simulador (posição real)     a sua odometria (x, y, theta)
```

E a posição real não some: o simulador continua desenhando o **contorno verde** e o **rastro** do
robô de verdade (no tópico `/sim/markers`). Então no RViz vão aparecer **dois robôs**:

| No RViz | O que é |
|---|---|
| O desenho 3D do robô | onde a **sua odometria** acha que ele está |
| O contorno verde e o rastro do simulador | onde ele **está de verdade** |

Se a sua odometria for perfeita, os dois ficam um em cima do outro.

### O caminho: uma lista de pontos

Para desenhar o caminho, o ROS tem a mensagem `nav_msgs/Path`: é só uma **lista de posições**. A
sua odometria vai guardar um ponto novo de vez em quando, e publicar a lista inteira no tópico
`/caminho`. O RViz desenha uma linha ligando os pontos.

---

## Passo 1: ver a árvore de hoje

Ligue tudo como na lição 11:

```bash
ros2 launch meu_robo robo.launch.py
```

Num **segundo terminal** (com o `source`), entre numa pasta qualquer e peça o desenho da árvore:

```bash
cd ~
ros2 run tf2_tools view_frames
```

Ele escuta a TF por 5 segundos e cria um arquivo `frames_<data>.pdf` na pasta. Abra:

```bash
code ~/frames_*.pdf
```

Procure a seta `world` → `base_link`. Do lado dela tem um `Average rate`: quantas vezes por
segundo alguém publica esse galho. Hoje é o simulador, que publica **50** vezes por segundo.

Feche o launch (`Ctrl+C`).

## Passo 2: mudar o `odometria.cpp`

```bash
code ~/studica_ws/src/meu_robo/src/odometria.cpp
```

As linhas novas estão marcadas com `// NOVO`. O resto é o seu programa, sem mudar:

```cpp
#include <chrono>
#include <cmath>
#include <thread>

#include "geometry_msgs/msg/pose_stamped.hpp"       // NOVO: um ponto do caminho
#include "geometry_msgs/msg/transform_stamped.hpp"  // NOVO: um galho da TF
#include "nav_msgs/msg/odometry.hpp"
#include "nav_msgs/msg/path.hpp"                    // NOVO: o caminho
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"
#include "tf2_ros/transform_broadcaster.hpp"        // NOVO: quem publica a TF

double L;
double RAIO_RODA;
double TICKS_POR_VOLTA;

double x = 1.792, y = 0.359, theta = M_PI / 2.0;

rclcpp::Node::SharedPtr no;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr pub_vel[3];

double ticks[3];
double ticks_antes[3];
bool chegou[3] = {false, false, false};

void chegou_m0(const std_msgs::msg::Float64 & msg) { ticks[0] = msg.data; chegou[0] = true; }
void chegou_m1(const std_msgs::msg::Float64 & msg) { ticks[1] = msg.data; chegou[1] = true; }
void chegou_m2(const std_msgs::msg::Float64 & msg) { ticks[2] = msg.data; chegou[2] = true; }

int main(int argc, char ** argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("odometria");

    L = no->declare_parameter<double>("distancia_roda");
    RAIO_RODA = no->declare_parameter<double>("raio_roda");
    TICKS_POR_VOLTA = no->declare_parameter<double>("ticks_por_volta");

    auto sub0 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/encoder", 10, chegou_m0);
    auto sub1 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_1/encoder", 10, chegou_m1);
    auto sub2 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_2/encoder", 10, chegou_m2);
    auto pub = no->create_publisher<nav_msgs::msg::Odometry>("/odom", 10);

    pub_vel[0] = no->create_publisher<std_msgs::msg::Float64>("/roda_0/velocidade", 10);
    pub_vel[1] = no->create_publisher<std_msgs::msg::Float64>("/roda_1/velocidade", 10);
    pub_vel[2] = no->create_publisher<std_msgs::msg::Float64>("/roda_2/velocidade", 10);

    tf2_ros::TransformBroadcaster pub_tf(no);  // NOVO: publica na TF
    auto pub_caminho = no->create_publisher<nav_msgs::msg::Path>("/caminho", 10);  // NOVO

    nav_msgs::msg::Path caminho;        // NOVO: a lista de pontos, começa vazia
    caminho.header.frame_id = "world";  // NOVO: os pontos são posições na arena

    while (rclcpp::ok() && !(chegou[0] && chegou[1] && chegou[2])) {
        rclcpp::spin_some(no);
    }

    for (int i = 0; i < 3; i++) ticks_antes[i] = ticks[i];

    RCLCPP_INFO(no->get_logger(), "Encoders OK, calculando a odometria...");

    int contador = 0;
    while(rclcpp::ok()) {
        rclcpp::spin_some(no);

        double d[3];

        for (int i = 0; i < 3; i++) {
            double voltas = (ticks[i] - ticks_antes[i]) / TICKS_POR_VOLTA;
            d[i] = voltas * 2.0 * M_PI * RAIO_RODA;
            ticks_antes[i] = ticks[i];
        }

        for (int i = 0; i < 3; i++) {
            std_msgs::msg::Float64 vel;
            vel.data = d[i] / 0.05;
            pub_vel[i]->publish(vel);
        }

        double frente = (d[1] - d[0]) / std::sqrt(3.0);
        double lado = (d[0] + d[1] - 2.0 * d[2]) / 3.0;
        double giro = (d[0] + d[1] + d[2]) /(3.0 * L);

        x += frente * std::cos(theta) - lado * std::sin(theta);
        y += frente * std::sin(theta) + lado * std::cos(theta);
        theta += giro;

        nav_msgs::msg::Odometry odom;

        odom.header.stamp = no->now();
        odom.header.frame_id = "world";
        odom.child_frame_id = "base_link";
        odom.pose.pose.position.x = x;
        odom.pose.pose.position.y = y;
        odom.pose.pose.orientation.z = std::sin(theta / 2.0);
        odom.pose.pose.orientation.w = std::cos(theta / 2.0);
        odom.twist.twist.linear.x = frente / 0.05;
        odom.twist.twist.linear.y = lado / 0.05;
        odom.twist.twist.angular.z = giro / 0.05;
        pub->publish(odom);

        // NOVO: o galho world -> base_link: "o robô está aqui"
        geometry_msgs::msg::TransformStamped tf_robo;
        tf_robo.header = odom.header;           // o mesmo horário e o mesmo "world"
        tf_robo.child_frame_id = "base_link";
        tf_robo.transform.translation.x = x;
        tf_robo.transform.translation.y = y;
        tf_robo.transform.rotation = odom.pose.pose.orientation;  // o mesmo theta do /odom
        pub_tf.sendTransform(tf_robo);

        contador++;
        if (contador % 10 == 0) {
            RCLCPP_INFO(no->get_logger(), "x: %.3f y %.3f theta: %.1f graus", x, y, theta * 180 / M_PI);

            // NOVO: mais um ponto no caminho (2 por segundo)
            geometry_msgs::msg::PoseStamped ponto;
            ponto.header = odom.header;
            ponto.pose = odom.pose.pose;
            caminho.poses.push_back(ponto);
            pub_caminho->publish(caminho);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    rclcpp::shutdown();
    return 0;
}
```

### O que mudou

| Linha | O que faz |
|---|---|
| `tf2_ros::TransformBroadcaster pub_tf(no);` | Cria o "publicador de TF". É como um `create_publisher`, mas para a árvore da TF |
| `geometry_msgs::msg::TransformStamped tf_robo;` | Um galho da árvore: de qual frame (`header.frame_id`), para qual (`child_frame_id`), e a distância e o giro entre eles |
| `tf_robo.header = odom.header;` | Copia o horário e o `"world"` do `/odom`. Assim os dois dizem a mesma coisa, no mesmo instante |
| `tf_robo.transform.rotation = odom.pose.pose.orientation;` | O `theta`, no mesmo formato (o `z` e o `w`) que você já calculou para o `/odom` |
| `pub_tf.sendTransform(tf_robo);` | Publica o galho. O RViz move o desenho do robô para lá |
| `nav_msgs::msg::Path caminho;` | A lista de pontos. Fica **fora** do `while`, senão começaria vazia de novo a cada volta |
| `caminho.poses.push_back(ponto);` | Põe mais um ponto no fim da lista |
| `pub_caminho->publish(caminho);` | Publica a lista inteira. O RViz desenha a linha |

**Repare:** o galho da TF tem **os mesmos números** do `/odom`. A diferença é para quem é: o
`/odom` é para os **seus programas** lerem; a TF é para o **RViz** (e, na próxima lição, para o
Nav2) saber onde fica o `base_link`.

O ponto do caminho entra só **a cada 10 voltas** do loop (2 por segundo), aproveitando o `if` que
já existia. Se entrasse em toda volta, a lista ficaria enorme muito rápido.

## Passo 3: avisar o `CMakeLists.txt` e o `package.xml`

O `tf2_ros` é uma biblioteca nova para o pacote.

```bash
code ~/studica_ws/src/meu_robo/CMakeLists.txt
```

Junto dos outros `find_package`, coloque:

```cmake
find_package(tf2_ros REQUIRED)
```

E na linha do `odometria`, acrescente o `geometry_msgs` e o `tf2_ros` no fim:

```cmake
ament_target_dependencies(odometria rclcpp std_msgs nav_msgs geometry_msgs tf2_ros)
```

Depois:

```bash
code ~/studica_ws/src/meu_robo/package.xml
```

Junto dos outros `<depend>`:

```xml
  <depend>tf2_ros</depend>
```

## Passo 4: desligar a "cola" do simulador no launch

```bash
code ~/studica_ws/src/meu_robo/launch/robo.launch.py
```

Mude só o `simulador`, acrescentando o `launch_arguments`:

```python
    # O simulador, SEM publicar a posição real na TF: quem publica é a minha odometria
    simulador = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(studica_sim, 'launch', 'sim.launch.py')),
        launch_arguments={'truth_tf': 'false'}.items(),
    )
```

| Pedaço | O que quer dizer |
|---|---|
| `launch_arguments={...}` | As opções do outro launch file. É o `truth_tf:=false` do terminal, escrito dentro do arquivo |
| `'truth_tf': 'false'` | Nome da opção e valor, **os dois entre aspas** (é texto, até o `false`) |
| `.items()` | Detalhe do Python: o `IncludeLaunchDescription` quer a lista de pares, não o dicionário. Só copie |

## Passo 5: compilar e rodar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
ros2 launch meu_robo robo.launch.py
```

No terminal, o simulador avisa:

```
sim.publish_tf = false: publique voce mesmo odom -> base_link
```

(Ele fala `odom`, mas pode ignorar: nesta lição você publica direto do `world`. Veja "O limite
desta lição".)

**Até a odometria ligar, o robô some do RViz**: ninguém está publicando o `world` → `base_link`.
Quando aparecer `Encoders OK, calculando a odometria...`, ele aparece na partida.

Agora rode o `view_frames` de novo (Passo 1). O `Average rate` do `world` → `base_link` caiu para
uns **20**: é o loop da sua odometria (uma volta a cada 50 ms). Quem publica agora é **o seu
programa**.

## Passo 6: montar o RViz

O RViz que abriu é o do simulador. Você vai acrescentar 3 coisas e salvar num arquivo seu.

Se o painel **Displays** (a lista da esquerda) não estiver aparecendo, abra pelo menu
**Panels → Displays**.

1. **A TF.** Na lista, já existe uma linha **TF**, desligada. Marque a caixinha dela. Aparecem os
   nomes e os eixos de todos os frames. São muitos: dentro da linha **TF**, abra **Frames** e
   desmarque **All Enabled**. Depois marque só o `world` e o `base_link`.
2. **O `/odom`.** Clique em **Add** (embaixo da lista) → aba **By topic** → `/odom` →
   **Odometry** → **OK**. Na linha nova, abra e mude **Keep** de `100` para `1` (senão ele deixa
   100 setas para trás). Desmarque **Covariance**.
3. **O caminho.** **Add** → **By topic** → `/caminho` → **Path** → **OK**. Mude a **Color** para
   uma cor que se destaque do rastro laranja do simulador (por exemplo, azul: `0; 120; 255`).

Agora salve num arquivo seu. Primeiro crie a pasta:

```bash
mkdir -p ~/studica_ws/src/meu_robo/rviz
```

No RViz: **File → Save Config As** → vá até `studica_ws/src/meu_robo/rviz` → nome `robo.rviz` →
**Save**.

**Da próxima vez** que abrir o launch, o RViz abre o do simulador de novo. Para voltar ao seu:
**File → Recent Configs → robo.rviz** (ou **File → Open Config**).

## Passo 7: dirigir e comparar

Clique na janela do teclado e dirija com o W A S D. Repare:

- O desenho do robô e a seta do `/odom` andam **juntos**: são os mesmos números.
- A sua linha do `/caminho` vai ficando para trás do robô.
- O contorno verde e o rastro laranja do simulador mostram o robô **de verdade**.

Ande um pouco, gire, volte. Depois de um tempo, o desenho e o contorno verde **se separam** um
pouco. Esse é o **erro da odometria**: os roletes escorregam, a roda de verdade é 1% menor, e esse
erro vai se somando.

Agora, **bata numa parede de propósito** e continue apertando o W. O robô de verdade para (o
contorno fica parado e vermelho), mas as rodas continuam girando, então os encoders continuam contando.
O seu desenho **atravessa a parede**. A odometria só sabe o que as rodas contam.

**Pronto: lição concluída.** O RViz mostra o que o seu programa acha, e o que é de verdade, um do
lado do outro.

---

## O limite desta lição

- **O jeito "oficial" do ROS tem um frame a mais.** Num robô de verdade, a odometria publica
  `odom` → `base_link`, começando do **zero** (`x = 0`, `y = 0`, `theta = 0`), e outro programa
  (com mapa e lidar) publica `map` → `odom`, corrigindo o erro. Aqui você publicou direto do
  `world`, porque a sua odometria já conta a posição a partir do canto da arena. É mais simples, e
  funciona igual para ver no RViz e para o Nav2 da próxima lição. O frame `odom` que o simulador
  publica (parado, na partida) fica sobrando.
- **O RViz não abre o seu `robo.rviz` sozinho.** O `sim.launch.py` sempre abre o do simulador, e
  você troca pelo menu (Passo 6).
- **O `/sim/reset` agora engana.** Ele leva o robô de verdade para a partida, mas a sua odometria
  continua onde estava. Depois de um reset, reinicie o launch inteiro.
- **O caminho cresce para sempre.** São 2 pontos por segundo, sem limite. Para limpar, reinicie a
  odometria.

---

## Para experimentar

- **Os números da TF no terminal.** Com o launch rodando, num segundo terminal:

  ```bash
  ros2 run tf2_ros tf2_echo world base_link
  ```

  Ele imprime o `Translation` (o seu `x` e `y`) e o `Rotation`. Compare com o que a odometria
  imprime.

- **Onde fica a roda?** A TF sabe calcular qualquer par de frames, juntando os galhos:

  ```bash
  ros2 run tf2_ros tf2_echo world wheel_m2_link
  ```

  Você nunca publicou "onde está a roda 2 na arena". A TF juntou o seu `world` → `base_link` com o
  `base_link` → `wheel_m2_link` do URDF.

- **Dois publicando o mesmo galho.** Rode o launch com o `truth_tf` de volta em `'true'` (e
  `colcon build`). Agora o simulador **e** a sua odometria publicam o `world` → `base_link`. O que
  acontece com o desenho do robô quando a odometria erra? (Depois, volte para `'false'`.)

- **O caminho de verdade, para comparar.** Abra o RViz, **Add** → **By topic** →
  `/sim/ground_truth` → **Odometry**, com **Keep** `1` e outra cor. Agora são duas setas: a sua e
  a do simulador.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `fatal error: tf2_ros/transform_broadcaster.hpp: No such file or directory` | Faltou o `tf2_ros` no `ament_target_dependencies(odometria ...)` ou o `find_package(tf2_ros REQUIRED)` (Passo 3) |
| `Could not find a package configuration file provided by "tf2_ros"` | O `find_package(tf2_ros REQUIRED)` está escrito errado |
| O robô não aparece no RViz, nem depois do `Encoders OK` | A odometria não está publicando a TF. Confira o `pub_tf.sendTransform(tf_robo);` e o `child_frame_id = "base_link"` (escrito igualzinho). Teste com `ros2 run tf2_ros tf2_echo world base_link` |
| O robô aparece, mas **pula** entre dois lugares | O simulador também está publicando o `world` → `base_link`. Faltou o `launch_arguments={'truth_tf': 'false'}` (Passo 4), ou você não rodou o `colcon build` depois de mudar o launch |
| O robô fica parado na partida, mas a seta do `/odom` anda | Você mudou o `.cpp` e não compilou, ou o `sendTransform` está **fora** do `while` |
| A linha do `/caminho` só tem o último ponto | O `nav_msgs::msg::Path caminho;` está **dentro** do `while`. Ele tem que ficar antes, para não começar vazio a cada volta |
| O `/caminho` não aparece no RViz, mas o `ros2 topic echo /caminho` mostra pontos | Confira se a linha **Path** do RViz está marcada e com o tópico `/caminho`. Se o **Status** dela estiver vermelho, leia a mensagem |
| Não acho o `frames_....pdf` | Ele é criado na pasta em que você estava quando rodou o `view_frames`. Rode `ls ~/frames_*` |
