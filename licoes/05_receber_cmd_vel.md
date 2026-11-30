# Lição 5: receber o /cmd_vel (C++)

**Objetivo:** transformar a cinemática da lição 4 num node que **fica esperando ordens**. Qualquer
programa manda "ande assim" no tópico `/cmd_vel`, e o seu node calcula o duty de cada motor.

Na lição 4, os movimentos estavam escritos no `main` (`andar(0.25, 0.0, 0.0, 4.0)`...). Para
mudar o caminho, você tinha que mudar o código e compilar de novo. Agora o movimento vem de
fora: do teclado, de um controle ou, mais para frente, de um programa que desvia de obstáculos.

**Antes de começar:** a [lição 4](04_cinematica_inversa.md) precisa estar feita. A conta é a
mesma de lá. A [lição 2](02_ler_o_encoder.md) ensinou a **assinar** um tópico, e aqui você usa
isso de novo.

---

## O que você precisa saber antes

### O que é o `/cmd_vel`

No ROS 2, quase todo robô que anda recebe ordens num tópico chamado **`/cmd_vel`** ("command
velocity", comando de velocidade). A mensagem é do tipo **`geometry_msgs/msg/Twist`**, que tem
seis números:

| Campo | O que é | No seu robô |
|---|---|---|
| `linear.x` | velocidade para a **frente** (m/s) | é o `vx` da lição 4 |
| `linear.y` | velocidade para a **esquerda** (m/s) | é o `vy` da lição 4 |
| `linear.z` | velocidade para **cima** (m/s) | ignorado (o robô não voa) |
| `angular.x`, `angular.y` | giros "de lado" | ignorados (o robô não capota) |
| `angular.z` | giro **anti-horário** (rad/s) | é o `w` da lição 4 |

São os mesmos três números da lição 4, com outros nomes. E as direções são as mesmas:
"frente" e "esquerda" são **do robô**.

Por ser o padrão, um monte de programas prontos já fala `/cmd_vel`: o controle do teclado
(`teleop_twist_keyboard`), o do joystick, o gamepad da Studica e o Nav2 (navegação automática).
Com o seu node funcionando, **todos eles passam a mover o seu robô**.

### O simulador só entende comandos por motor

O simulador (assim como a Titan de verdade) só escuta os tópicos **`/titan0/m_N/cmd`**, um duty
por motor. **Ninguém** nele escuta o `/cmd_vel`. Isso é de propósito: quem transforma o
`/cmd_vel` em duty é você, com a sua cinemática.

```
teclado / joystick / Nav2  ──/cmd_vel──►  SEU NODE  ──/titan0/m_0/cmd──►
                                         (cinemática) ──/titan0/m_1/cmd──►  Titan (simulador)
                                                     ──/titan0/m_2/cmd──►
```

---

## Passo 1: ligar o simulador (terminal 1)

```bash
ros2 launch studica_sim sim.launch.py
```

## Passo 2: conferir que ninguém escuta o `/cmd_vel` (terminal 2)

```bash
ros2 topic info /cmd_vel
```

Aparece:

```
Unknown topic '/cmd_vel'
```

O tópico nem existe ainda. Se você mandar um `/cmd_vel` agora, o robô não se mexe.

## Passo 3: criar o arquivo do programa (terminal 2)

```bash
code ~/studica_ws/src/meu_robo/src/receber_cmd_vel.cpp
```

Cole isto e salve (`Ctrl+S`):

```cpp
#include <algorithm>
#include <cmath>
#include <string>

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

// ---- medidas do robô (as mesmas do sim.yaml) ----
const double L = 0.18;            // distância do centro do robô até cada roda (m)
const double RAIO_RODA = 0.05;    // raio da roda (m)
const double RPM_MAX = 120.0;     // rpm do motor com duty 1.0
const double ANGULO_RODA[3] = {60.0, -60.0, 180.0};  // onde fica cada roda (graus)

// velocidade da borda da roda com duty 1.0, em m/s (cerca de 0,63 m/s)
const double V_MAX = RPM_MAX / 60.0 * 2.0 * M_PI * RAIO_RODA;

rclcpp::Node::SharedPtr no;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motores[3];

void set_speed(int motor, double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motores[motor]->publish(msg);
}

// o ROS chama esta função toda vez que chega uma mensagem no /cmd_vel
void chegou_cmd_vel(const geometry_msgs::msg::Twist & msg) {
    double vx = msg.linear.x;   // para a frente (m/s)
    double vy = msg.linear.y;   // para a esquerda (m/s)
    double w = msg.angular.z;   // giro anti-horário (rad/s)

    // daqui para baixo é a mesma conta da lição 4
    double duty[3];
    for (int i = 0; i < 3; i++) {
        double a = ANGULO_RODA[i] * M_PI / 180.0;
        double v_roda = -std::sin(a) * vx + std::cos(a) * vy + L * w;
        duty[i] = v_roda / V_MAX;
    }

    double maior = std::max({std::fabs(duty[0]), std::fabs(duty[1]), std::fabs(duty[2])});
    if (maior > 1.0) {
        RCLCPP_WARN(no->get_logger(), "Rápido demais: reduzindo os três motores");
        for (int i = 0; i < 3; i++) duty[i] = duty[i] / maior;
    }

    RCLCPP_INFO(no->get_logger(), "vx = %.2f  vy = %.2f  w = %.2f  ->  duty: %.2f  %.2f  %.2f",
                vx, vy, w, duty[0], duty[1], duty[2]);

    // na lição 4 o mover() repetia o comando; aqui quem repete é quem publica no /cmd_vel
    for (int i = 0; i < 3; i++) set_speed(i, duty[i]);
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("receber_cmd_vel");

    for (int m = 0; m < 3; m++) {
        std::string topico = "/titan0/m_" + std::to_string(m) + "/cmd";
        motores[m] = no->create_publisher<std_msgs::msg::Float64>(topico, 10);
    }

    auto sub = no->create_subscription<geometry_msgs::msg::Twist>("/cmd_vel", 10, chegou_cmd_vel);

    RCLCPP_INFO(no->get_logger(), "Esperando comandos no /cmd_vel...");
    rclcpp::spin(no);

    rclcpp::shutdown();
    return 0;
}
```

### Como o programa funciona

Quase tudo é da lição 4. O que mudou:

| Linha | O que faz |
|---|---|
| `#include "geometry_msgs/msg/twist.hpp"` | Traz o tipo `Twist`, a mensagem do `/cmd_vel` |
| `chegou_cmd_vel(msg)` | **Callback**, como o `chegou_encoder` da lição 2: quem chama é o ROS, toda vez que chega um `/cmd_vel`. Ela tira o `vx`, o `vy` e o `w` da mensagem e faz a conta da lição 4 |
| `msg.linear.x`, `msg.linear.y`, `msg.angular.z` | Os três campos do `Twist` que interessam. Os outros três são ignorados |
| `for (...) set_speed(i, duty[i]);` | Manda o duty **uma vez** para cada motor. Não tem `mover()` nem `sleep_for`: a Titan repete o último comando sozinha, até chegar outro |
| `create_subscription<Twist>("/cmd_vel", 10, chegou_cmd_vel)` | Assina o `/cmd_vel`. É o mesmo `create_subscription` da lição 2, só que com outro tipo de mensagem |
| `auto sub = ...` | Como na lição 2: sem guardar numa variável, a assinatura é cancelada |
| `rclcpp::spin(no)` | Fica esperando mensagens até o `Ctrl+C` |

### Lição 4 × lição 5

| | Lição 4 (`cinematica`) | Lição 5 (`receber_cmd_vel`) |
|---|---|---|
| Quem decide o movimento | O `main`, com `andar(...)` escrito no código | Quem publicar no `/cmd_vel` |
| A conta | Na função `andar` | No callback `chegou_cmd_vel` (a mesma conta) |
| Quanto tempo dura | O `mover()` repete por N segundos | Até chegar outro `/cmd_vel` |
| Quando o programa termina | Sozinho, no fim do `main` | Só com `Ctrl+C` |

## Passo 4: registrar o programa no pacote

Este programa usa um pacote novo, o `geometry_msgs`. Por isso, desta vez são **dois** arquivos.

**4a) `CMakeLists.txt`:**

```bash
code ~/studica_ws/src/meu_robo/CMakeLists.txt
```

Logo abaixo das outras linhas `find_package(...)`, cole:

```cmake
find_package(geometry_msgs REQUIRED)
```

E, **logo acima** da linha `if(BUILD_TESTING)`, abaixo das linhas do `cinematica`:

```cmake
add_executable(receber_cmd_vel src/receber_cmd_vel.cpp)
ament_target_dependencies(receber_cmd_vel rclcpp std_msgs geometry_msgs)
install(TARGETS receber_cmd_vel DESTINATION lib/${PROJECT_NAME})
```

**4b) `package.xml`:**

```bash
code ~/studica_ws/src/meu_robo/package.xml
```

Abaixo das outras linhas `<depend>`, cole:

```xml
  <depend>geometry_msgs</depend>
```

| Arquivo | Para que serve a linha nova |
|---|---|
| `CMakeLists.txt`, `find_package` | Acha o `geometry_msgs` na hora de compilar. Sem ela, o `twist.hpp` não é encontrado |
| `CMakeLists.txt`, `ament_target_dependencies` | Liga o `geometry_msgs` ao programa `receber_cmd_vel` |
| `package.xml`, `<depend>` | Avisa o ROS que o pacote `meu_robo` precisa do `geometry_msgs`. Ele não impede de compilar aqui, mas é o que permite instalar tudo certo em outro computador (por exemplo, no robô real) |

## Passo 5: compilar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
```

Espere aparecer `Summary: 1 package finished`.

## Passo 6: rodar (terminal 2)

```bash
ros2 service call /sim/reset std_srvs/srv/Trigger
ros2 run meu_robo receber_cmd_vel
```

Aparece:

```
[INFO] [...] [receber_cmd_vel]: Esperando comandos no /cmd_vel...
```

E fica parado, esperando. Num terceiro terminal, confira que agora tem alguém escutando:

```bash
ros2 topic info /cmd_vel
```

```
Type: geometry_msgs/msg/Twist
Publisher count: 0
Subscription count: 1
```

O `Subscription count: 1` é o seu node.

## Passo 7: mandar um `/cmd_vel` à mão (terminal 3)

```bash
ros2 topic pub -r 10 /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.25}}"
```

O `-r 10` publica 10 vezes por segundo. Os campos que você não escreve ficam em 0.

O robô anda para cima na tela, e no terminal 2 aparecem as linhas:

```
[INFO] [...] [receber_cmd_vel]: vx = 0.25  vy = 0.00  w = 0.00  ->  duty: -0.34  0.34  -0.00
```

É o mesmo duty da lição 4 para 0,25 m/s para a frente.

Agora **pare o robô antes de ele bater** (ele tem uns 1,4 m livres à frente). Aperte `Ctrl+C`
no terminal 3 e, logo em seguida, mande zero:

```bash
ros2 topic pub --once /cmd_vel geometry_msgs/msg/Twist "{}"
```

Por que precisa do zero? Veja a seção "O limite desta lição", abaixo.

## Passo 8: dirigir pelo teclado (terminal 3)

O `teleop_twist_keyboard` é um programa pronto que transforma teclas em `/cmd_vel`:

```bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard --ros-args -p speed:=0.2 -p turn:=0.5
```

O `speed:=0.2` (m/s) e o `turn:=0.5` (rad/s) deixam o robô devagar: a arena é pequena. Sem
eles, o padrão é 0,5 m/s, rápido demais aqui.

Clique no terminal 3 (as teclas só funcionam com ele selecionado) e use:

| Tecla | Movimento | O que o seu node recebe |
|---|---|---|
| `i` | para a frente | `vx = 0.20` |
| `,` | para trás | `vx = -0.20` |
| `j` / `l` | gira para a esquerda / direita | `w = 0.50` / `w = -0.50` |
| `J` / `L` (com **Shift**) | anda **de lado**, para a esquerda / direita | `vy = 0.20` / `vy = -0.20` |
| `u`, `o`, `m`, `.` | curvas | `vx` e `w` juntos |
| `k` | **para** | tudo 0 |

Cada tecla manda **um** `/cmd_vel`. O robô continua no último comando até você apertar outra
tecla. Para parar, `k`.

O `J` e o `L` são a graça do robô omni: um carro não anda de lado.

**Pronto: lição concluída.** Seu robô agora fala a "língua padrão" do ROS 2.

---

## O limite desta lição: quando os comandos param de chegar

Você já sabe, desde a lição 1: **a Titan repete o último comando para sempre**. Na lição 4 isso
não era problema, porque o próprio programa mandava o `parar()` no final.

Aqui, o seu node só obedece. Se quem manda o `/cmd_vel` fechar sem mandar zero, o robô continua
andando. No teste do passo 7, sem o zero no final, o robô seguiu em frente até bater na parede.

| Quem manda o `/cmd_vel` | Ao fechar com `Ctrl+C`... |
|---|---|
| `teleop_twist_keyboard` | Manda zero antes de fechar: o robô **para** |
| `ros2 topic pub -r 10` | Não manda nada: o robô **continua** |
| Um programa que travou, ou um cabo/Wi-Fi que caiu | Não manda nada: o robô **continua** |

E se você der `Ctrl+C` no **seu node** com o robô andando, ele também não manda zero. Pare o
robô primeiro (`k` no teclado) e só depois feche o node.

Em robô de verdade, isso é perigoso. A solução é um **vigia** (em inglês, *watchdog*): se ficar
um tempo sem chegar `/cmd_vel`, o node para os motores sozinho. Ela está no desafio abaixo.

---

## Para experimentar

- **Diagonal e curva à mão:** com o node rodando, teste
  `ros2 topic pub -r 10 /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.2, y: 0.2}}"` (diagonal)
  e `"{linear: {x: 0.2}, angular: {z: 0.5}}"` (curva). Não esqueça do zero no final.
- **Rápido demais pelo teclado:** no teleop, aperte `q` algumas vezes (cada vez aumenta 10%) e
  depois `i`. Quando passar de 0,63 m/s, aparece o aviso `Rápido demais` no terminal 2.
- **Ver as mensagens passando:** num quarto terminal, `ros2 topic echo /cmd_vel` mostra o que o
  teleop está mandando.

- **Desafio: o vigia.** Faça o node parar os motores se ficar **0,5 s** sem chegar `/cmd_vel`.
  São quatro mudanças no seu `receber_cmd_vel.cpp`:

  1. Junto dos outros `#include`, no topo:

     ```cpp
     #include <chrono>
     ```

  2. Abaixo da linha `motores[3]`, uma variável global nova:

     ```cpp
     rclcpp::Time ultima_msg;  // quando chegou o último /cmd_vel
     ```

  3. Na **primeira linha** de dentro do `chegou_cmd_vel`, anote a hora:

     ```cpp
     ultima_msg = no->now();
     ```

  4. Uma função nova, **acima** do `main`:

     ```cpp
     // o ROS chama esta função 10 vezes por segundo
     void vigiar() {
         double passou = (no->now() - ultima_msg).seconds();
         if (passou > 0.5) {
             for (int i = 0; i < 3; i++) set_speed(i, 0.0);
         }
     }
     ```

     E, no `main`, logo acima do `RCLCPP_INFO(... "Esperando ...")`:

     ```cpp
     ultima_msg = no->now();
     auto timer = no->create_wall_timer(std::chrono::milliseconds(100), vigiar);
     ```

  O `create_wall_timer` é parecido com o `create_subscription`, mas, em vez de chamar a função
  quando chega mensagem, chama a cada 100 ms. A linha `ultima_msg = no->now();` no `main` dá
  um valor inicial para a hora, para a conta do `vigiar` não dar erro antes do primeiro
  `/cmd_vel`.

  Compile e repita o passo 7, **sem** mandar o zero no final. No teste, o robô parou sozinho
  meio segundo depois do `Ctrl+C`, em vez de ir até a parede.

  **Atenção:** com o vigia, o teleop do teclado também para o robô 0,5 s depois de cada tecla,
  porque ele só manda mensagem quando você aperta. **Segure** a tecla para o robô continuar
  andando (o teclado repete a tecla sozinho).

**Depois de qualquer mudança no código:** `colcon build --packages-select meu_robo` e rode de novo.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `geometry_msgs/msg/twist.hpp: No such file or directory` | Faltou o `find_package(geometry_msgs REQUIRED)` ou o `geometry_msgs` no `ament_target_dependencies` |
| `No executable found` | Faltou o `source install/setup.bash`, faltaram as três linhas no `CMakeLists.txt` ou faltou compilar |
| O node roda, mas nada aparece quando você manda `/cmd_vel` | Confira com `ros2 topic info /cmd_vel` se `Subscription count` é 1. Se for 0, o node não está rodando ou o nome do tópico está diferente (com a barra: `/cmd_vel`) |
| Aparecem as linhas no terminal 2, mas o robô não anda | Os tópicos dos motores têm que ser `/titan0/m_0/cmd`, `/titan0/m_1/cmd` e `/titan0/m_2/cmd`. Confira com `ros2 topic info /titan0/m_0/cmd`: o `Publisher count` tem que ser 1 com o seu node rodando |
| O teleop não move o robô | Clique no terminal do teleop antes de apertar as teclas. E o seu node tem que estar rodando no outro terminal |
| `J` e `L` giram em vez de andar de lado | Tem que apertar **Shift** junto (letra maiúscula). Sem Shift, `j` e `l` giram |
| O robô não para | Freio de emergência: `ros2 topic pub --once /cmd_vel geometry_msgs/msg/Twist "{}"`. Se o seu node estiver fechado, use o da lição 4: `ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: set_speed_all, initparams: {speed: 0.0}}"` |
| O robô bateu e ficou preso | `ros2 service call /sim/reset std_srvs/srv/Trigger` |
