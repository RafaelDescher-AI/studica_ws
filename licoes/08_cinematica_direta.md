# Lição 8: cinemática direta (odometria)

**Objetivo:** usar os **encoders** das três rodas para calcular **onde o robô está** (`x`, `y`) e
**para onde ele aponta** (`theta`), e publicar isso no tópico `/odom`.

Na lição 4, a conta ia do **movimento** para as **rodas**: "quero andar assim, quanto gira cada
roda?". Esta lição faz o caminho contrário: "as rodas giraram tanto, quanto o robô andou?". Essa
é a **cinemática direta**. Somando esse "quanto andou" o tempo todo, você sabe onde o robô está.
Isso se chama **odometria**.

É o que os times da FTC fazem com as rodinhas de odometria e o Road Runner. A diferença é que
aqui as rodas que medem são as mesmas que empurram o robô.

**Antes de começar:** a [lição 2](02_ler_o_encoder.md) (ler o encoder) e a
[lição 4](04_cinematica_inversa.md) (cinemática inversa) precisam estar feitas. Você vai usar o
programa `cinematica` da lição 4 para mover o robô.

---

## O que você precisa saber antes

### A posição do robô: `x`, `y` e `theta`

São os mesmos números do `/sim/pose`, que você usou na lição 4:

| Nome | O que é | Unidade |
|---|---|---|
| `x` | posição no mapa, da esquerda para a direita do RViz | m |
| `y` | posição no mapa, de baixo para cima do RViz | m |
| `theta` (θ) | para onde o robô aponta. 0 = para a direita do RViz, 90° = para cima | rad |

O robô começa na área de partida, em `x = 1.792`, `y = 0.359`, virado para cima
(`theta = 90°`). Esses números vêm do `sim.yaml` (`start_x`, `start_y`, `start_yaw_deg`).

### A ideia: somar pedacinhos

O programa repete isto 20 vezes por segundo:

1. ver **quanto cada roda andou** desde a última vez (pelos encoders);
2. calcular **quanto o robô andou**: para a frente, para o lado e girando (a conta nova);
3. **somar** esse pedacinho na posição.

Cada pedacinho é pequeno, mas somando todos você tem o caminho inteiro.

### Os encoders começam em qualquer número

Você viu na lição 2: o encoder **soma** os ticks desde que o simulador ligou e não volta a zero.
Por isso o programa nunca usa o valor do encoder direto. Ele usa a **diferença** entre a leitura de
agora e a anterior: "quantos ticks andou nesta volta do loop".

---

## A conta (a parte importante desta lição)

> **Quer deduzir sozinho?** Pegue papel, copie as três equações do passo 1 e tente achar
> `frente`, `lado` e `giro` antes de ler o passo 2.

### Passo 1: as equações da lição 4, com distâncias

Na lição 4, a velocidade de cada roda era:

| Roda | Velocidade da roda (m/s) |
|---|---|
| `m_0` | `-0,866 × vx + 0,5 × vy + 0,18 × w` |
| `m_1` | ` 0,866 × vx + 0,5 × vy + 0,18 × w` |
| `m_2` | `       0 × vx -  1  × vy + 0,18 × w` |

A conta vale igual para **distâncias**: em vez de "quantos m/s", "quantos metros num pedacinho
de tempo". Chamando de `d0`, `d1`, `d2` o quanto cada roda andou, e de `frente`, `lado`, `giro` o
quanto o robô andou:

```
d0 = -0,866 × frente  +  0,5 × lado  +  L × giro
d1 =  0,866 × frente  +  0,5 × lado  +  L × giro
d2 =                  -    1 × lado  +  L × giro
```

Na lição 4 você **sabia** `frente`, `lado` e `giro` e calculava `d0`, `d1`, `d2`. Agora é o
contrário: os encoders dão `d0`, `d1`, `d2`, e você quer descobrir os outros três. São três
equações e três incógnitas, então dá para resolver.

### Passo 2: resolver as equações

Dá para resolver só **somando e subtraindo** as equações:

**`giro`: some as três.** As partes do `frente` se cancelam (-0,866 + 0,866 + 0 = 0), as do
`lado` também (0,5 + 0,5 - 1 = 0) e sobra:

```
d0 + d1 + d2 = 3 × L × giro        →   giro = (d0 + d1 + d2) ÷ (3 × L)
```

**`frente`: faça `d1 - d0`.** O `lado` e o `giro` se cancelam:

```
d1 - d0 = 1,732 × frente           →   frente = (d1 - d0) ÷ 1,732
```

(1,732 é a raiz de 3, `std::sqrt(3.0)` no C++.)

**`lado`: faça `d0 + d1 - 2 × d2`.** O `frente` se cancela, o `giro` também (L + L - 2L = 0), e
o `lado` fica 0,5 + 0,5 + 2 = 3 vezes:

```
d0 + d1 - 2 × d2 = 3 × lado        →   lado = (d0 + d1 - 2 × d2) ÷ 3
```

**Confira no papel:** na lição 4, andar para a frente deixava `m_0` para trás, `m_1` para a
frente e `m_2` parado. Então, se o robô anda 1 cm para a frente: `d0 = -0,00866`, `d1 = 0,00866`,
`d2 = 0`.

| Conta | Resultado |
|---|---|
| `frente = (0,00866 + 0,00866) ÷ 1,732` | **0,01 m** (1 cm) |
| `lado = (-0,00866 + 0,00866 - 0) ÷ 3` | **0** |
| `giro = (-0,00866 + 0,00866 + 0) ÷ 0,54` | **0** |

Deu 1 cm para a frente, sem andar de lado e sem girar.

### Passo 3: do robô para o mapa

O `frente` e o `lado` são **do robô**. Mas o `x` e o `y` são **do mapa**. Se o robô está virado
para cima, "frente" é `+y` no mapa. Se está virado para a direita, "frente" é `+x`.

É a mesma ideia do field centric da lição 7, só que ao contrário: lá você girava do mapa para o
robô, aqui gira do robô para o mapa.

```
x = x + frente × cos(theta) - lado × sin(theta)
y = y + frente × sin(theta) + lado × cos(theta)
theta = theta + giro
```

**Confira:** com o robô virado para cima (`theta = 90°`, `cos = 0`, `sin = 1`):

- andar 1 cm para a **frente**: `x` não muda, `y` sobe 1 cm. Para cima no RViz.
- andar 1 cm para a **esquerda**: `x` desce 1 cm, `y` não muda. Para a esquerda no RViz.

### Passo 4: de ticks para metros

Igual à lição 2: 1464 ticks = 1 volta, e 1 volta anda `2 × π × 0,05 = 0,314 m` na borda da roda.

```
d = (ticks de agora - ticks de antes) ÷ 1464 × 2 × π × 0,05
```

---

## O que é o `/odom`

`/odom` é o nome padrão no ROS para "onde a odometria acha que o robô está". A mensagem é a
`nav_msgs/msg/Odometry`. Dela, você só vai preencher:

| Campo | O que vai nele |
|---|---|
| `header.frame_id` | Em relação a quê é a posição: `"world"`, o mapa do RViz |
| `child_frame_id` | Quem está nessa posição: `"base_link"`, o centro do robô |
| `pose.pose.position.x` e `.y` | O `x` e o `y` |
| `pose.pose.orientation` | O `theta`, no formato **quaternion** |

O quaternion é o mesmo da IMU na lição 7. Lá você tirava o ângulo do quaternion. Aqui é o
contrário:

```cpp
odom.pose.pose.orientation.z = std::sin(theta / 2.0);
odom.pose.pose.orientation.w = std::cos(theta / 2.0);
```

### E a posição real (ground truth)?

O simulador **já publica** a posição real do robô. Você não precisa escrever nada para isso:

| Tópico | Tipo | O que é |
|---|---|---|
| `/sim/pose` | `geometry_msgs/msg/Pose2D` | `x`, `y`, `theta` reais, em formato curto. O que você usou na lição 4 |
| `/sim/ground_truth` | `nav_msgs/msg/Odometry` | A mesma posição real, **no mesmo tipo de mensagem do seu `/odom`** |

Esses tópicos **só existem no simulador**. O robô de verdade não sabe onde está: ele só tem a sua
odometria. Use o `/sim/...` só para conferir se a sua conta está certa.

---

## Passo 1: criar o arquivo do programa

```bash
code ~/studica_ws/src/meu_robo/src/odometria.cpp
```

Cole isto e salve (`Ctrl+S`):

```cpp
#include <chrono>
#include <cmath>
#include <thread>

#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

// ---- medidas do robô (as mesmas do sim.yaml) ----
const double L = 0.18;              // distância do centro do robô até cada roda (m)
const double RAIO_RODA = 0.05;      // raio da roda (m)
const double TICKS_POR_VOLTA = 1464.0;

// ---- onde o robô começa (centro da área de partida, igual ao sim.yaml) ----
double x = 1.792;           // m
double y = 0.359;           // m
double theta = M_PI / 2.0;  // rad (90° = virado para cima no RViz)

rclcpp::Node::SharedPtr no;

double ticks[3];                        // última leitura de cada encoder
double ticks_antes[3];                  // leitura da volta anterior do loop
bool chegou[3] = {false, false, false}; // já chegou alguma leitura deste encoder?

void chegou_m0(const std_msgs::msg::Float64 & msg) { ticks[0] = msg.data; chegou[0] = true; }
void chegou_m1(const std_msgs::msg::Float64 & msg) { ticks[1] = msg.data; chegou[1] = true; }
void chegou_m2(const std_msgs::msg::Float64 & msg) { ticks[2] = msg.data; chegou[2] = true; }

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("odometria");

    auto sub0 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/encoder", 10, chegou_m0);
    auto sub1 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_1/encoder", 10, chegou_m1);
    auto sub2 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_2/encoder", 10, chegou_m2);
    auto pub = no->create_publisher<nav_msgs::msg::Odometry>("/odom", 10);

    // espera chegar a primeira leitura dos três encoders
    while (rclcpp::ok() && !(chegou[0] && chegou[1] && chegou[2])) {
        rclcpp::spin_some(no);
    }
    for (int i = 0; i < 3; i++) ticks_antes[i] = ticks[i];
    RCLCPP_INFO(no->get_logger(), "Encoders OK, calculando a odometria...");

    int contador = 0;
    while (rclcpp::ok()) {
        rclcpp::spin_some(no);  // atualiza o ticks[] com o que chegou

        // 1) quanto cada roda andou desde a última volta do loop (m)
        double d[3];
        for (int i = 0; i < 3; i++) {
            double voltas = (ticks[i] - ticks_antes[i]) / TICKS_POR_VOLTA;
            d[i] = voltas * 2.0 * M_PI * RAIO_RODA;
            ticks_antes[i] = ticks[i];
        }

        // 2) CINEMÁTICA DIRETA: quanto o robô andou, do ponto de vista dele
        double frente = (d[1] - d[0]) / std::sqrt(3.0);
        double lado = (d[0] + d[1] - 2.0 * d[2]) / 3.0;
        double giro = (d[0] + d[1] + d[2]) / (3.0 * L);

        // 3) do ponto de vista do robô para o mapa, e soma na posição
        x += frente * std::cos(theta) - lado * std::sin(theta);
        y += frente * std::sin(theta) + lado * std::cos(theta);
        theta += giro;

        // 4) publica no /odom
        nav_msgs::msg::Odometry odom;
        odom.header.stamp = no->now();
        odom.header.frame_id = "world";
        odom.child_frame_id = "base_link";
        odom.pose.pose.position.x = x;
        odom.pose.pose.position.y = y;
        odom.pose.pose.orientation.z = std::sin(theta / 2.0);  // ângulo -> quaternion
        odom.pose.pose.orientation.w = std::cos(theta / 2.0);
        pub->publish(odom);

        contador++;
        if (contador % 10 == 0) {  // escreve 2 vezes por segundo
            RCLCPP_INFO(no->get_logger(), "x: %.3f  y: %.3f  theta: %.1f graus", x, y, theta * 180.0 / M_PI);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));  // 20 vezes por segundo
    }

    rclcpp::shutdown();
    return 0;
}
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `double x = 1.792; ...` | A posição **começa** na área de partida. A odometria só sabe **quanto o robô andou**, não onde ele começou. Quem diz o começo é você, igual a dizer a posição inicial no Road Runner da FTC. Começando no mesmo lugar do simulador, os seus números ficam fáceis de comparar com o `/sim/pose` |
| `ticks[3]`, `ticks_antes[3]` | Uma posição para cada motor: `[0]` é o `m_0`, `[1]` o `m_1`, `[2]` o `m_2` |
| `chegou_m0`, `chegou_m1`, `chegou_m2` | Três callbacks, um por encoder, iguais ao `chegou_encoder` da lição 2. Só guardam o número |
| `create_publisher<nav_msgs::msg::Odometry>("/odom", 10)` | O tópico onde a sua odometria vai sair |
| O primeiro `while` | Espera chegar a **primeira** leitura dos três encoders. Sem isso, o `ticks_antes` começaria em 0, e a primeira diferença seria o encoder inteiro: o robô "pularia" metros de uma vez |
| `ticks_antes[i] = ticks[i];` (antes do loop) | A partir de agora, o que conta é o quanto o encoder **muda** |
| `rclcpp::spin_some(no);` | Igual à lição 7: deixa os callbacks rodarem e volta logo, sem travar o loop |
| `ticks_antes[i] = ticks[i];` (dentro do `for`) | Guarda a leitura de agora para a **próxima** volta do loop |
| `frente`, `lado`, `giro` | As três fórmulas do passo 2 |
| `x += ...`, `y += ...`, `theta += ...` | O passo 3: gira para o mapa e soma o pedacinho. `x += a` é o mesmo que `x = x + a` |
| `odom.header.stamp = no->now();` | A hora em que a posição foi calculada |
| `contador % 10 == 0` | O loop roda 20 vezes por segundo, mas só escreve no terminal 1 vez a cada 10 (o mesmo truque de "Para experimentar" da lição 2) |
| `sleep_for(50 ms)` | 20 vezes por segundo, a mesma velocidade em que os encoders chegam |

**Por que a conta fica no loop, e não num callback?** Os três encoders chegam em mensagens
**separadas**. A conta precisa dos três juntos. Então os callbacks só guardam os números, e o loop
usa a última leitura de cada um.

**Aqui o `Ctrl+C` é seguro.** Este programa só lê os encoders, não manda nada para os motores.

## Passo 2: registrar o programa no `CMakeLists.txt`

```bash
code ~/studica_ws/src/meu_robo/CMakeLists.txt
```

O `nav_msgs` é um pacote de mensagens que o `meu_robo` ainda não usa. Junto dos outros
`find_package`, acrescente:

```cmake
find_package(nav_msgs REQUIRED)
```

E **logo acima** da linha `if(BUILD_TESTING)`, abaixo das linhas do `teclado_wasd`:

```cmake
add_executable(odometria src/odometria.cpp)
ament_target_dependencies(odometria rclcpp std_msgs nav_msgs)
install(TARGETS odometria DESTINATION lib/${PROJECT_NAME})
```

## Passo 3: avisar o `package.xml`

```bash
code ~/studica_ws/src/meu_robo/package.xml
```

Junto dos outros `<depend>`, acrescente:

```xml
<depend>nav_msgs</depend>
```

## Passo 4: compilar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
```

Espere aparecer `Summary: 1 package finished`.

## Passo 5: ligar o simulador e a odometria

Terminal 1:

```bash
ros2 launch studica_sim sim.launch.py
```

Terminal 2. **Primeiro** leve o robô para a área de partida, **depois** ligue a odometria. Ela
acha que o robô começa ali:

```bash
ros2 service call /sim/reset std_srvs/srv/Trigger
ros2 run meu_robo odometria
```

Aparece:

```
[INFO] [...] [odometria]: Encoders OK, calculando a odometria...
[INFO] [...] [odometria]: x: 1.792  y: 0.359  theta: 90.0 graus
```

Com o robô parado, os números não mudam.

## Passo 6: ver as setas no RViz

No RViz, clique em **Add** (embaixo, à esquerda) → aba **By topic** → **`/odom`** →
**Odometry** → **OK**.

Agora, cada vez que o robô anda uns 10 cm ou gira um pouco, aparece uma **seta vermelha** onde a
sua odometria acha que ele está, apontando para onde ela acha que ele aponta. O rastro que o
simulador já desenha mostra onde ele **realmente** passou. Se a sua conta estiver certa, as setas
ficam em cima do rastro.

## Passo 7: mover o robô (terminal 3)

Use o programa da lição 4:

```bash
ros2 run meu_robo cinematica
```

No terminal 2, os números mudam enquanto o robô anda. No RViz, as setas seguem o robô.

## Passo 8: comparar com a posição real

Com o robô parado, no terminal 3:

```bash
ros2 topic echo --once /sim/pose
```

E compare com a última linha do terminal 2. Resultado de um teste real, com o `main` original da
lição 4 (frente, esquerda e giro):

| | `x` | `y` | `theta` |
|---|---|---|---|
| Começo | 1,792 | 0,359 | 90° |
| Real (`/sim/pose`) | 1,491 | 1,260 | 161,2° (2,814 rad) |
| Sua odometria (`/odom`) | 1,489 | 1,264 | 162,9° |
| **Erro** | **2 mm** | **4 mm** | **1,7°** |

O `/sim/pose` mostra o `theta` em **radianos**, e o seu programa escreve em **graus**. Para
comparar, multiplique o do `/sim/pose` por 180 e divida por π (ou por 3,1416).

Repare numa coisa: na lição 4, o robô andou **menos** do que você pediu (0,87 m em vez de 1 m).
A odometria **não** se engana com isso. Ela não sabe o que você pediu, ela mede o que as rodas
**fizeram**. Por isso ela acerta onde a lição 4 errava.

**Pronto: lição concluída.** O seu robô agora sabe onde está, só com os encoders.

---

## O limite desta lição: o erro vai se somando

Somar pedacinhos tem um problema: **cada pedacinho tem um errinho, e os errinhos se somam**. Quanto
mais o robô anda, mais a odometria se afasta da posição real. Ela nunca se corrige sozinha.

Os errinhos vêm de coisas que o simulador copia do robô real de propósito:

**1. Bater na parede (o pior).** Encostado na parede, o robô para, mas as rodas continuam girando
e patinando. Os encoders continuam contando, e a odometria acha que ele continua andando. Num teste,
o robô andou para a frente até bater na parede de cima e ficou empurrando por uns 2 segundos:

| | `y` |
|---|---|
| Real | **1,79 m** (parado na parede) |
| Sua odometria | **3,64 m** |

A arena tem só 2 m de altura. A odometria acha que o robô atravessou a parede e saiu do mapa.

**2. Roda de tamanho errado.** O programa usa raio 0,05 m. No simulador, a roda real é **1%
menor** (`true_wheel_radius_scale` no `sim.yaml`), como uma roda omni com os roletes amassados. A
cada metro andado, a odometria erra 1 cm.

**3. Escorregamento.** Os roletes escorregam um pouco, de forma aleatória (`roller_slip`).

**O `theta` é o mais perigoso.** Um erro de 2° no `theta` não é só um erro de 2°: daí para a
frente, **todo** pedacinho é somado na direção um pouco torta. Depois de 2 m andados, 2° de erro
viram uns 7 cm de erro na posição.

**Duas soluções** (para os desafios e lições futuras):

- Usar a **IMU** para o `theta` (desafio 1 abaixo). Ela não é enganada pelas rodas patinando.
- Corrigir a posição com algo que veja a arena, como os sensores de distância vendo as paredes.

### Outro limite: o `"world"`

O programa publica a posição em relação ao `"world"`, o mapa do RViz, porque assim dá para
comparar direto com o simulador. O normal no ROS é a odometria começar em `x = 0`, `y = 0`,
`theta = 0` num referencial chamado `"odom"`, e publicar também um **TF** (`odom` → `base_link`).
Com isso, o modelo do robô no RViz passa a ficar onde a **sua** odometria acha que ele está. O
simulador já tem uma opção para isso (`truth_tf:=false`). Fica para uma lição futura.

---

## Para experimentar

- **Dirigir pelo teclado:** com o `receber_cmd_vel` (lição 5) e o `teclado_wasd` (lição 7)
  ligados, passeie pela arena e veja as setas seguindo o robô. Depois de uns minutos, compare com o
  `/sim/pose`. O erro cresce?
- **Bater de propósito:** dirija até uma parede, segure a tecla por uns segundos e veja as setas
  "atravessarem" a parede no RViz.
- **O `/sim/reset` engana a odometria:** com a odometria ligada, ande um pouco e chame o
  `/sim/reset`. O robô volta para a partida, mas as rodas não giraram, então a odometria não sabe
  disso. Para começar de novo, sempre dê `Ctrl+C` na odometria, chame o `/sim/reset` e ligue de novo.
- **As setas da posição real:** no RViz, adicione também o **`/sim/ground_truth`** (Add → By
  topic → Odometry). Para separar as duas, abra o item no painel da esquerda e mude a cor em
  **Shape → Color**.
- **Desafio 1: `theta` pela IMU.** Copie o `chegou_imu` da lição 7 (com a assinatura do `/imu` e o
  `#include "sensor_msgs/msg/imu.hpp"`, e o `sensor_msgs` no `CMakeLists.txt`). Guarde o `heading`
  da IMU logo depois do primeiro `while`, numa variável `heading_comeco`. No loop, troque
  `theta += giro;` por:

  ```cpp
  theta = M_PI / 2.0 + (heading - heading_comeco);
  ```

  Ou seja: "90° mais o quanto a IMU diz que o robô girou desde que a odometria ligou". Repita o
  teste da parede e compare o `theta` com e sem a IMU.

- **Desafio 2: a velocidade no `/odom`.** A mensagem `Odometry` também tem a velocidade do robô
  (`odom.twist.twist.linear.x`, `.linear.y` e `.angular.z`). O `frente` andou em 0,05 s, então a
  velocidade para a frente é `frente / 0.05`. Preencha os três e confira com
  `ros2 topic echo /odom --field twist.twist`.

- **Desafio 3: andar 1 m de verdade.** Junte a lição 4 e esta num programa só: ligue os motores
  para a frente e **pare quando a odometria disser que o robô andou 1 m**, em vez de parar pelo
  tempo. Compare com o `/sim/pose`: agora ele anda bem mais perto de 1 m do que os 0,87 m da lição 4.

**Depois de qualquer mudança no código:** `colcon build --packages-select meu_robo` e rode de novo.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `No executable found` | Faltou o `source install/setup.bash` depois de compilar, faltaram as três linhas no `CMakeLists.txt` ou faltou compilar |
| `nav_msgs/msg/odometry.hpp: No such file or directory` | Faltou o `find_package(nav_msgs REQUIRED)` ou o `nav_msgs` no `ament_target_dependencies` da `odometria` |
| Nunca aparece `Encoders OK` | O simulador não está ligado, ou algum nome de tópico está errado. Os três têm que existir: confira com `ros2 topic list \| grep encoder` |
| Logo no começo, a posição dá um pulo enorme | Faltou a linha `ticks_antes[i] = ticks[i];` **antes** do loop. Sem ela, a primeira diferença é o encoder inteiro |
| O robô vai para a frente e a odometria diz que ele foi para trás | O `frente` está com o sinal trocado. É `d[1] - d[0]`, nessa ordem |
| O robô gira para um lado e o `theta` vai para o outro | Confira o `giro = (d[0] + d[1] + d[2]) / (3.0 * L)`. Para a esquerda (anti-horário), o `theta` **aumenta** |
| A posição anda certo no começo, mas vai para o lado errado depois que o robô gira | O passo 3 está errado: confira os sinais do `cos` e do `sin` no `x +=` e no `y +=` |
| O robô anda o dobro (ou metade) do real | Confira o `2.0 * M_PI * RAIO_RODA` e o `TICKS_POR_VOLTA` (1464) |
| O `theta` passa de 360° (ou fica negativo) | Normal. Ele não volta para 0 depois de uma volta inteira, e o `sin` e o `cos` funcionam do mesmo jeito. O `/sim/pose` sempre mostra entre -180° e 180°: para comparar, some ou tire 360° |
| As setas não aparecem no RViz | Confira se o display está no tópico `/odom` e se o `frame_id` é `"world"` (com aspas, minúsculo). O robô precisa andar uns 10 cm para aparecer a próxima seta |
| A odometria estava certa, mas ficou longe depois de um `/sim/reset` | Normal: veja "O `/sim/reset` engana a odometria" em "Para experimentar" |
