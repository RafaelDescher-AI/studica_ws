# Lição 9: publicar as velocidades e ver tudo o que o robô sabe

**Objetivo:** fazer o seu programa de odometria publicar também a **velocidade** de cada roda e a
do robô, e aprender a **enxergar** o que está passando nos tópicos com as ferramentas do ROS:
`ros2 topic`, `rqt_graph` e `rqt_plot`. No fim, você usa as mesmas ferramentas para olhar os
sensores do VMX (navX, ultrassônico e Sharp).

A lição tem duas partes:

1. **Publicar as velocidades**: uma mudança pequena no `odometria.cpp`.
2. **Conferir tudo**: sem código, só olhando os tópicos, os gráficos e os sensores.

**Antes de começar:** a [lição 8](08_cinematica_direta.md) precisa estar feita, com o
`odometria` compilando. Para dirigir o robô, você vai usar o `receber_cmd_vel` da
[lição 5](05_receber_cmd_vel.md) e o `teclado_wasd` da [lição 7](07_controle_pelo_teclado.md).

---

# Parte 1: publicar as velocidades

## O que você precisa saber antes

### Velocidade é só "quanto andou ÷ tempo"

Sem conta nova aqui. O seu programa já sabe **quanto cada roda andou** (`d[i]`) e **quanto o robô
andou** (`frente`, `lado`, `giro`). E ele sabe **em quanto tempo**: uma volta do loop, que dura
0,05 s (o `sleep_for` de 50 ms).

Então:

```
velocidade = quanto andou ÷ 0,05
```

Exemplo: se a roda andou 1,5 cm (0,015 m) numa volta do loop, a velocidade dela é
`0,015 ÷ 0,05 = 0,3 m/s`.

### O "estado do robô" já cabe no `/odom`

A mensagem `nav_msgs/msg/Odometry` tem duas partes:

| Parte | O que guarda | Na lição 8 |
|---|---|---|
| `pose` | **onde** o robô está (`x`, `y`, `theta`) | você já preenchia |
| `twist` | **quão rápido** o robô está indo (frente, lado, giro por segundo) | ficava em zero |

Posição e velocidade juntas são o **estado do robô**. Nesta lição você preenche o `twist`.

| Campo do `twist` | O que vai nele | Unidade |
|---|---|---|
| `twist.twist.linear.x` | `frente / 0.05` | m/s |
| `twist.twist.linear.y` | `lado / 0.05` | m/s |
| `twist.twist.angular.z` | `giro / 0.05` | rad/s |

A velocidade fica **do ponto de vista do robô** (frente e lado dele), sem o passo do `cos` e do
`sin`. É assim que o ROS espera, e é igual ao `/cmd_vel` que você manda.

### A velocidade de cada roda

Para cada roda, o programa vai publicar um número (`std_msgs/msg/Float64`, igual ao dos
encoders) num tópico só dela:

| Tópico | O que é |
|---|---|
| `/roda_0/velocidade` | velocidade da borda da roda do `m_0`, em m/s |
| `/roda_1/velocidade` | a mesma coisa para o `m_1` |
| `/roda_2/velocidade` | a mesma coisa para o `m_2` |

O simulador já publica o `/titan0/m_N/rpm`, que também é uma velocidade. A diferença: ele está em
**rotações por minuto do eixo**, e o seu está em **metros por segundo no chão**, que é o que
interessa para o robô andar.

## Passo 1: mudar o `odometria.cpp`

```bash
code ~/studica_ws/src/meu_robo/src/odometria.cpp
```

As linhas novas estão marcadas com `// NOVO`. O resto é o seu programa da lição 8, sem mudar:

```cpp
#include <chrono>
#include <cmath>
#include <thread>

#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

const double L = 0.18;
const double RAIO_RODA = 0.05;
const double TICKS_POR_VOLTA = 1464.0;

double x = 1.792, y = 0.359, theta = M_PI / 2.0;

rclcpp::Node::SharedPtr no;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr pub_vel[3];  // NOVO: um por roda

double ticks[3];
double ticks_antes[3];
bool chegou[3] = {false, false, false};

void chegou_m0(const std_msgs::msg::Float64 & msg) { ticks[0] = msg.data; chegou[0] = true; }
void chegou_m1(const std_msgs::msg::Float64 & msg) { ticks[1] = msg.data; chegou[1] = true; }
void chegou_m2(const std_msgs::msg::Float64 & msg) { ticks[2] = msg.data; chegou[2] = true; }

int main(int argc, char ** argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("odometria");

    auto sub0 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/encoder", 10, chegou_m0);
    auto sub1 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_1/encoder", 10, chegou_m1);
    auto sub2 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_2/encoder", 10, chegou_m2);
    auto pub = no->create_publisher<nav_msgs::msg::Odometry>("/odom", 10);

    pub_vel[0] = no->create_publisher<std_msgs::msg::Float64>("/roda_0/velocidade", 10);  // NOVO
    pub_vel[1] = no->create_publisher<std_msgs::msg::Float64>("/roda_1/velocidade", 10);  // NOVO
    pub_vel[2] = no->create_publisher<std_msgs::msg::Float64>("/roda_2/velocidade", 10);  // NOVO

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

        // NOVO: velocidade de cada roda = quanto andou ÷ tempo do loop
        for (int i = 0; i < 3; i++) {
            std_msgs::msg::Float64 vel;
            vel.data = d[i] / 0.05;  // m/s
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
        odom.twist.twist.linear.x = frente / 0.05;  // NOVO: m/s para a frente
        odom.twist.twist.linear.y = lado / 0.05;    // NOVO: m/s para a esquerda
        odom.twist.twist.angular.z = giro / 0.05;   // NOVO: rad/s girando
        pub->publish(odom);

        contador++;
        if (contador % 10 == 0) {
            RCLCPP_INFO(no->get_logger(), "x: %.3f y %.3f theta: %.1f graus", x, y, theta * 180 / M_PI);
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
| `pub_vel[3]` | Três publishers guardados numa lista, um por roda. É o mesmo jeito do `motores[3]` da lição 4 |
| `pub_vel[0] = ...("/roda_0/velocidade", 10)` | Cria o tópico de cada roda |
| O `for` com `vel.data = d[i] / 0.05` | Para cada roda: quanto andou ÷ 0,05 s, e publica |
| `odom.twist.twist...` | A velocidade do robô inteiro, dentro da mesma mensagem do `/odom` |

O `CMakeLists.txt` e o `package.xml` **não mudam**: o `odometria` já usava o `std_msgs` e o
`nav_msgs`.

## Passo 2: compilar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
```

Espere aparecer `Summary: 1 package finished`.

## Passo 3: ligar tudo

São 4 terminais. Em cada terminal novo, antes de tudo: `source ~/studica_ws/install/setup.bash`.

| Terminal | Comando | Para quê |
|---|---|---|
| 1 | `ros2 launch studica_sim sim.launch.py` | o simulador e o RViz |
| 2 | `ros2 service call /sim/reset std_srvs/srv/Trigger` e depois `ros2 run meu_robo odometria` | a sua odometria, começando na partida |
| 3 | `ros2 run meu_robo receber_cmd_vel` | transforma `/cmd_vel` em comando dos motores |
| 4 | `ros2 run meu_robo teclado_wasd` | o seu teclado |

Ande um pouco com o W A S D para ver se está tudo funcionando. Deixe os 4 ligados para a parte 2.

---

# Parte 2: conferir tudo

Agora você só olha. Abra um **terminal 5** (com o `source`) para os comandos abaixo.

## As ferramentas

| Ferramenta | Responde a pergunta |
|---|---|
| `ros2 topic list` | Quais tópicos existem? |
| `ros2 topic echo` | O que está passando neste tópico agora? |
| `ros2 topic hz` | Quantas mensagens por segundo? |
| `rqt_graph` | Quem fala com quem? (um desenho) |
| `rqt_plot` | Como esse número muda com o tempo? (um gráfico ao vivo) |

## Passo 4: os tópicos novos existem?

```bash
ros2 topic list | grep roda
```

Tem que aparecer:

```
/roda_0/velocidade
/roda_1/velocidade
/roda_2/velocidade
```

## Passo 5: ver os números passando

Segure o **W** no teclado e, no terminal 5:

```bash
ros2 topic echo /roda_1/velocidade
```

Aparece um número por volta do loop: perto de `0.6` (m/s) com o W apertado e `0.0` com o robô
parado. `Ctrl+C` para sair.

Por que 0,6 e não 1? O seu `teclado_wasd` pede 1 m/s, mas o motor só chega a 120 rpm, que dá
0,63 m/s na borda da roda. O `receber_cmd_vel` da lição 5 percebe isso e diminui os três motores
juntos (a mensagem "Rápido demais"). A roda `m_1` fica no máximo dela.

Agora a velocidade do robô inteiro, dentro do `/odom`:

```bash
ros2 topic echo /odom --field twist.twist
```

Com o **W**, o `linear.x` fica perto de `0.7`, e o `linear.y` e o `angular.z` ficam perto de zero.
Teste o **A** (o `linear.y` muda) e o **Q** (o `angular.z` muda).

**Atenção:** o seu teclado é field centric (lição 7). O W vai para a frente da **arena**, não do
robô. Então o W só dá "frente do robô" enquanto o robô está virado para cima, como no começo. Se
você já girou o robô, dê `Ctrl+C` na odometria, chame o `/sim/reset` e ligue de novo.

E quantas vezes por segundo o `/odom` sai:

```bash
ros2 topic hz /odom
```

Tem que dar perto de `20` (`average rate: 19.9`, por exemplo): é o `sleep_for` de 50 ms.

## Passo 6: o desenho de quem fala com quem (`rqt_graph`)

```bash
ros2 run rqt_graph rqt_graph
```

Abre uma janela. Lá em cima, à esquerda:

1. Troque **Nodes only** por **Nodes/Topics (all)**.
2. Em **Hide**, **desmarque** `Leaf topics`. Sem isso, os tópicos que ninguém lê (como o
   `/roda_0/velocidade`) ficam escondidos.
3. Clique no botão de atualizar (as setinhas em círculo).

Cada **oval** é um node (um programa), cada **retângulo** é um tópico, e as setas mostram quem
publica e quem lê. Procure o caminho inteiro do robô:

```
teclado_wasd → /cmd_vel → receber_cmd_vel → /titan0/m_N/cmd → simulador
simulador → /titan0/m_N/encoder → odometria → /odom e /roda_N/velocidade
```

É a mesma corrente que você montou nas lições 2 a 8, só que desenhada. O simulador aparece como
vários nodes, porque ele finge ser vários aparelhos (a Titan, a navX, os sensores).

## Passo 7: o gráfico ao vivo (`rqt_plot`)

### As três rodas

```bash
ros2 run rqt_plot rqt_plot /roda_0/velocidade/data /roda_1/velocidade/data /roda_2/velocidade/data
```

O nome de cada linha é o **tópico + o campo**: `/roda_0/velocidade` + `/data`.

Dirija com o teclado e veja as três linhas. Com o robô virado para cima (sem ter girado antes),
compare com a tabela da lição 8:

| Tecla | `m_0` | `m_1` | `m_2` |
|---|---|---|---|
| **W** (frente) | negativa | positiva, do mesmo tamanho | zero |
| **A** (esquerda) | positiva, metade | positiva, metade | negativa, inteira |
| **Q** (girar) | positiva | positiva | positiva, as três iguais |

Você está vendo com os seus olhos o que o `frente`, o `lado` e o `giro` usam para descobrir o
movimento.

### A sua velocidade contra a verdade

Feche o gráfico e abra outro:

```bash
ros2 run rqt_plot rqt_plot /odom/twist/twist/linear/x /sim/ground_truth/twist/twist/linear/x
```

O `/sim/ground_truth` é a velocidade **real** (só existe no simulador, igual ao `/sim/pose` da
lição 8). Segure o W: as duas linhas sobem juntas e ficam quase em cima uma da outra.

Agora dirija **de frente para uma parede** e continue segurando o W. A linha real cai para zero
(o robô parou), mas a sua continua alta: as rodas continuam girando e patinando. É o mesmo
problema da parede da lição 8, agora num gráfico.

> **Dica do `rqt_plot`:** se o gráfico ficar achatado ou fora da tela, clique no ícone de
> **lupa/zoom automático** (ou no botão com a setinha em cima do gráfico, *autoscroll*). Para
> adicionar outra linha sem fechar, digite o nome no campo **Topic** lá em cima e clique no **+**.

## Passo 8: os sensores do VMX

No robô real, o VMX tem outros sensores além dos encoders. **Você não precisa simular nenhum:** o
simulador já faz o papel do VMX e publica cada sensor no seu tópico, com o mesmo nome e o mesmo
tipo de mensagem que o robô real vai usar.

| Sensor | Onde fica | Tópico | Tipo | O que mede |
|---|---|---|---|---|
| navX (giroscópio) | no meio do robô | `/imu` | `sensor_msgs/msg/Imu` | para onde o robô aponta e quão rápido ele gira |
| Ultrassônico | na frente | `/ultrasonic/range` | `sensor_msgs/msg/Range` | distância até a parede, de 0,02 a 4 m |
| Sharp (infravermelho) | no lado direito | `/sharp/range` | `sensor_msgs/msg/Range` | distância até a parede, de 0,10 a 0,80 m |

Olhe um de cada vez:

```bash
ros2 topic echo /ultrasonic/range --field range
ros2 topic echo /sharp/range --field range
ros2 topic echo /imu --field angular_velocity
```

Quando não tem nada no alcance, o `range` dá **`inf`** (infinito): é o jeito do sensor dizer "não
vi nada". No RViz, os feixes dos sensores ficam verdes quando leem e cinzas quando dão `inf`.

Agora, num gráfico, dirija devagar **de frente para uma parede**:

```bash
ros2 run rqt_plot rqt_plot /ultrasonic/range/range
```

A linha desce enquanto o robô chega perto. Quando dá `inf`, a linha some naquele pedaço. Isso é
normal.

**Pronto: lição concluída.** O robô publica onde está, quão rápido está indo e quão rápido cada
roda gira, e você sabe olhar qualquer tópico com as ferramentas do ROS.

---

## O limite desta lição: picos no gráfico

Às vezes aparece um **pico** isolado no gráfico das velocidades: um ponto que vai a zero ou ao
dobro e volta. O motivo: o simulador publica os encoders 20 vezes por segundo, e o seu loop
**também** roda 20 vezes por segundo, mas os dois relógios não andam perfeitamente juntos. De vez
em quando, numa volta do loop não chega leitura nova (a roda "andou zero") e, na próxima, chegam
duas de uma vez (a roda "andou o dobro").

A **posição** não sofre com isso, porque a soma no fim dá certo. Só a velocidade de uma volta
isolada fica estranha. Arrumar isso (usando a hora de verdade de cada leitura) fica para uma
lição futura.

O mesmo vale para a parede: a velocidade vem dos encoders, então ela mede **as rodas**, não o
robô. Se as rodas patinam, a velocidade mente.

---

## Para experimentar

- **A navX contra os encoders.** Num gráfico só, compare o giro medido pelas rodas com o giro
  medido pelo giroscópio:

  ```bash
  ros2 run rqt_plot rqt_plot /odom/twist/twist/angular/z /imu/angular_velocity/z
  ```

  Gire com Q e E. As duas linhas deveriam ficar juntas. Depois, encoste numa parede e gire: qual
  das duas continua certa?

- **De rpm para m/s.** Abra o `/titan0/m_1/rpm` e o `/roda_1/velocidade` lado a lado (com
  `ros2 topic echo`) segurando o W. Uma volta da roda anda 0,314 m, então:
  `m/s = rpm ÷ 60 × 0,314`. Confira com uma calculadora se os dois batem.

- **O Sharp andando junto da parede.** Encoste o lado **direito** do robô perto de uma parede
  (uns 20 cm) e ande para a frente com o W, com o `rqt_plot /sharp/range/range` aberto. Se a linha
  fica reta, o robô está andando paralelo à parede. Se ela sobe ou desce, ele está entortando.

- **Sem `/odom`.** Dê `Ctrl+C` na odometria e atualize o `rqt_graph`. O que sumiu do desenho?

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `ros2 topic list` não mostra o `/roda_0/velocidade` | A odometria não está rodando, ou você não compilou depois de mudar o código. Rode o `colcon build` e o `source install/setup.bash` de novo |
| `error: 'pub_vel' was not declared in this scope` | Faltou a linha `rclcpp::Publisher<...>::SharedPtr pub_vel[3];` lá em cima, junto do `no` |
| O programa compila, mas fecha na hora com `Segmentation fault` | Faltou criar algum dos três `pub_vel[N] = no->create_publisher...`. Usar um publisher que não foi criado derruba o programa |
| As velocidades ficam sempre `0.0` | O robô não está andando. Confira se o `receber_cmd_vel` e o `teclado_wasd` estão ligados, e se a janela do teclado está selecionada |
| O `twist` do `/odom` fica sempre zero, mas o robô anda | Faltaram as três linhas do `odom.twist...`, ou elas estão **depois** do `pub->publish(odom);`. Têm que vir antes |
| A velocidade dá 20 vezes maior (ou menor) do que deveria | Confira se é `d[i] / 0.05` (dividir), e não `d[i] * 0.05` |
| `rqt_graph` ou `rqt_plot`: `Package not found` | Instale com `sudo apt install ros-humble-rqt-graph ros-humble-rqt-plot` |
| O `rqt_graph` não mostra os tópicos | Troque para **Nodes/Topics (all)**, desmarque **Leaf topics** e clique em atualizar |
| O `rqt_plot` abre, mas a linha não aparece | Confira o nome: é o tópico **com** o campo no fim, por exemplo `/roda_0/velocidade/data` (com `/data`) |
| O ultrassônico ou o Sharp só dão `inf` | Normal quando não tem parede no alcance. Chegue mais perto de uma parede (o Sharp só lê de 10 a 80 cm) |
