# Lição 4: cinemática inversa (C++)

**Objetivo:** em vez de mandar um duty para cada motor "no chute", dizer **como o robô deve se
mover** (para a frente, para o lado, girando) e deixar o programa calcular o duty de cada motor.

Na lição 3 você descobriu na tentativa que `mover(-0.5, 0.5, 0.0, ...)` faz o robô andar para a
frente. Mas e para andar na diagonal? Ou para o lado, a 0,2 m/s? Chutar não dá. A
**cinemática inversa** é a conta que transforma "quero andar assim" em "cada motor com tanto".

**Antes de começar:** a [lição 3](03_rodar_os_tres_motores.md) precisa estar feita. Este programa
reaproveita as funções `set_speed`, `mover` e `parar` de lá.

---

## O que você precisa saber antes

### As três velocidades do robô

Todo movimento do robô no chão pode ser descrito por três números:

| Nome | O que é | Unidade | Positivo é para... |
|---|---|---|---|
| `vx` | velocidade para a **frente** | m/s | a frente do robô |
| `vy` | velocidade para o **lado** | m/s | a **esquerda** do robô |
| `w` (ômega, ω) | velocidade de **giro** | rad/s | girar para a esquerda (anti-horário) |

**Atenção:** "frente" e "esquerda" são **do robô**, não da tela do RViz. O robô começa virado
para cima no RViz. Então, no começo, `vx` positivo leva o robô para **cima** na tela, e `vy`
positivo leva para a **esquerda** da tela. Se ele girar, as direções giram junto com ele.

O robô com rodas omni consegue fazer os três movimentos **ao mesmo tempo**. Um carro não anda de
lado, mas este robô anda.

### As medidas do robô

Tudo vem do arquivo `src/studica_control/config/sim.yaml`:

| Medida | Valor | No `sim.yaml` |
|---|---|---|
| Ângulo da roda do `m_0` | 60° | `wheel_angles_deg` |
| Ângulo da roda do `m_1` | -60° | `wheel_angles_deg` |
| Ângulo da roda do `m_2` | 180° | `wheel_angles_deg` |
| Distância do centro até cada roda (**L**) | 0,18 m | `wheel_distance` |
| Raio da roda | 0,05 m | `wheel_radius` |
| rpm do motor com duty 1.0 | 120 rpm | `motor_max_rpm` |

O ângulo de cada roda é medido a partir da **frente** do robô, no sentido anti-horário
(0° = frente, 90° = esquerda, 180° = trás, -90° = direita):

```
                     frente (0°)
                         ↑
                         x

            m_0 ●   60°     -60°   ● m_1
                  \               /
                    \           /
   esquerda (90°) y ←    +            direita (-90°)
                         |
                         |
                         ● m_2  (180°)
```

---

## A conta (a parte importante desta lição)

> **Quer deduzir sozinho?** Pare aqui, pegue papel e tente com as dicas dos passos 1 e 2, antes
> de ler as fórmulas. O próprio simulador avisa, no começo do `manual_composition.cpp`, para não
> ler as funções de física antes de tentar: elas têm a resposta.

### Passo 1: para onde cada roda empurra

Uma roda omni tem roletes em volta. Ela **só empurra numa direção**: a direção em que ela gira.
Na direção do eixo dela, os roletes deixam escorregar.

Aqui, cada roda está montada "de lado": ela empurra na direção **tangente** ao círculo de raio L
onde está. Duty positivo empurra no sentido **anti-horário**. Você viu isso na lição 3: os três
motores com `+0.5` fizeram o robô girar para a esquerda.

Para uma roda no ângulo `a`:

- o vetor que aponta do centro até a roda é `(cos a, sin a)`;
- girando esse vetor 90° no sentido anti-horário, você tem a direção em que a roda empurra:
  **`(-sin a, cos a)`**.

### Passo 2: quanto cada roda precisa girar

A velocidade da borda de cada roda é a soma de dois pedaços:

**a) Por causa do giro (`w`).** Se o robô gira com velocidade `w`, um ponto a uma distância L do
centro anda `L × w` metros por segundo, sempre na direção tangente, a mesma em que a roda empurra.
Então esse pedaço é **`L × w`**, igual para as três rodas. (É por isso que, na lição 3, os três
duties iguais faziam o robô só girar.)

**b) Por causa do movimento (`vx`, `vy`).** A roda só "sente" a parte do movimento que está na
direção em que ela empurra. O resto, os roletes deixam escorregar. Essa parte é uma
**projeção**, o produto escalar de `(vx, vy)` com `(-sin a, cos a)`:
**`-sin(a) × vx + cos(a) × vy`**.

Somando:

```
velocidade da roda = -sin(a) × vx  +  cos(a) × vy  +  L × w        (em m/s)
```

Com os ângulos do seu robô (sin 60° = 0,866; cos 60° = 0,5):

| Roda | Ângulo | Velocidade da roda (m/s) |
|---|---|---|
| `m_0` | 60° | `-0,866 × vx + 0,5 × vy + 0,18 × w` |
| `m_1` | -60° | ` 0,866 × vx + 0,5 × vy + 0,18 × w` |
| `m_2` | 180° | `       0 × vx -  1  × vy + 0,18 × w` |

### Passo 3: de m/s para duty

A Titan não recebe m/s, recebe duty (-1.0 a 1.0). Com duty 1.0, o motor gira a 120 rpm. Isso dá:

```
120 rpm ÷ 60           = 2 voltas por segundo
2 × (2 × π × 0,05 m)   = 0,628 m/s       ← a borda da roda com duty 1.0
```

Então: **`duty = velocidade da roda ÷ 0,628`**.

### Confira no papel antes de programar

Robô andando **só para a frente** a 0,25 m/s (`vx = 0.25`, `vy = 0`, `w = 0`):

| Roda | Velocidade | Duty |
|---|---|---|
| `m_0` | -0,866 × 0,25 = **-0,217 m/s** | -0,217 ÷ 0,628 = **-0,34** |
| `m_1` | 0,866 × 0,25 = **0,217 m/s** | **0,34** |
| `m_2` | **0** | **0** |

A roda de trás fica parada, e as da frente giram em sentidos opostos com a mesma força. É o mesmo
padrão do `mover(-0.5, 0.5, 0.0, ...)` da lição 3. A conta bate com o que você já tinha visto.

---

## Passo 1: ligar o simulador (terminal 1)

```bash
ros2 launch studica_sim sim.launch.py
```

## Passo 2: criar o arquivo do programa (terminal 2)

```bash
code ~/studica_ws/src/meu_robo/src/cinematica.cpp
```

Cole isto e salve (`Ctrl+S`):

```cpp
#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>
#include <thread>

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

void mover(double duty0, double duty1, double duty2, double segundos) {
    int vezes = segundos * 10;
    for (int i = 0; i < vezes && rclcpp::ok(); i++) {
        set_speed(0, duty0);
        set_speed(1, duty1);
        set_speed(2, duty2);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void parar() {
    if (rclcpp::ok()) {
        set_speed(0, 0.0);
        set_speed(1, 0.0);
        set_speed(2, 0.0);
    }
}

// CINEMÁTICA INVERSA: velocidade do robô -> duty de cada motor
//   vx: para a frente (m/s)   vy: para a esquerda (m/s)   w: giro anti-horário (rad/s)
void andar(double vx, double vy, double w, double segundos) {
    double duty[3];
    for (int i = 0; i < 3; i++) {
        double a = ANGULO_RODA[i] * M_PI / 180.0;             // graus -> radianos
        double v_roda = -std::sin(a) * vx + std::cos(a) * vy + L * w;  // m/s
        duty[i] = v_roda / V_MAX;                            // m/s -> duty
    }

    // se algum motor passou de 1.0, diminui os três na mesma proporção
    double maior = std::max({std::fabs(duty[0]), std::fabs(duty[1]), std::fabs(duty[2])});
    if (maior > 1.0) {
        RCLCPP_WARN(no->get_logger(), "Rápido demais: reduzindo os três motores");
        for (int i = 0; i < 3; i++) duty[i] = duty[i] / maior;
    }

    RCLCPP_INFO(no->get_logger(), "duty: m_0 = %.2f  m_1 = %.2f  m_2 = %.2f", duty[0], duty[1], duty[2]);
    mover(duty[0], duty[1], duty[2], segundos);
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("cinematica");

    for (int m = 0; m < 3; m++) {
        std::string topico = "/titan0/m_" + std::to_string(m) + "/cmd";
        motores[m] = no->create_publisher<std_msgs::msg::Float64>(topico, 10);
    }

    RCLCPP_INFO(no->get_logger(), "Para a frente: 0,25 m/s por 4 s (1 m)");
    andar(0.25, 0.0, 0.0, 4.0);

    RCLCPP_INFO(no->get_logger(), "Para a esquerda: 0,2 m/s por 2 s (0,4 m)");
    andar(0.0, 0.2, 0.0, 2.0);

    RCLCPP_INFO(no->get_logger(), "Girando 90 graus para a esquerda");
    andar(0.0, 0.0, M_PI / 2.0, 1.0);

    RCLCPP_INFO(no->get_logger(), "Parado");
    parar();

    rclcpp::shutdown();
    return 0;
}
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `#include <cmath>` | Traz `std::sin`, `std::cos`, `std::fabs` (valor absoluto) e `M_PI` (π = 3,14159...) |
| `#include <algorithm>` | Traz o `std::max`, que acha o maior de vários números |
| `const double L = 0.18;` | `const` quer dizer **constante**: um valor que não muda. Medidas do robô ficam assim, no topo, para achar e trocar fácil quando você medir o robô real |
| `ANGULO_RODA[3]` | O ângulo de cada roda, **na ordem dos motores**: `ANGULO_RODA[0]` é a roda do `m_0`, e assim por diante |
| `V_MAX = ...` | O passo 3 da conta: a velocidade da borda da roda com duty 1.0 (0,628 m/s) |
| `rclcpp::Node::SharedPtr no;` | O nó agora fica **fora** do `main`, para a função `andar` poder usar o `no->get_logger()` |
| `set_speed`, `mover`, `parar` | Iguais aos da lição 3 |
| `double a = ANGULO_RODA[i] * M_PI / 180.0;` | O `sin` e o `cos` do C++ trabalham em **radianos**, não em graus. Esta linha converte (180° = π rad) |
| `double v_roda = -std::sin(a) * vx + ...` | A fórmula do passo 2, uma vez para cada roda |
| `duty[i] = v_roda / V_MAX;` | O passo 3: de m/s para duty |
| O `if (maior > 1.0)` | A Titan não passa de 1.0. Se você pedir rápido demais, o programa **diminui os três na mesma proporção**. Se cortasse só o motor que passou, o robô sairia torto |
| `andar(0.25, 0.0, 0.0, 4.0);` | 0,25 m/s para a frente durante 4 s: deve andar 1 m |
| `andar(0.0, 0.2, 0.0, 2.0);` | 0,2 m/s para a esquerda durante 2 s: deve andar 0,4 m, de lado, sem virar |
| `andar(0.0, 0.0, M_PI / 2.0, 1.0);` | π/2 rad/s (90° por segundo) durante 1 s: deve girar 90° |

Repare que o `main` não tem **nenhum** duty escrito à mão. Você só diz o movimento.

## Passo 3: registrar o programa no `CMakeLists.txt`

```bash
code ~/studica_ws/src/meu_robo/CMakeLists.txt
```

Cole **logo acima** da linha `if(BUILD_TESTING)`, abaixo das linhas do `tres_motores`:

```cmake
add_executable(cinematica src/cinematica.cpp)
ament_target_dependencies(cinematica rclcpp std_msgs)
install(TARGETS cinematica DESTINATION lib/${PROJECT_NAME})
```

## Passo 4: compilar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
```

Espere aparecer `Summary: 1 package finished`.

O `source` faz o terminal "enxergar" o que acabou de ser compilado. Sem ele, o `ros2 run` pode
dizer `No executable found`. Terminais abertos **depois** do build já fazem isso sozinhos (pelo
`~/.bashrc`).

## Passo 5: rodar (terminal 2)

Para começar sempre do mesmo lugar, leve o robô para a área de partida antes:

```bash
ros2 service call /sim/reset std_srvs/srv/Trigger
ros2 run meu_robo cinematica
```

No terminal aparece:

```
[INFO] [...] [cinematica]: Para a frente: 0,25 m/s por 4 s (1 m)
[INFO] [...] [cinematica]: duty: m_0 = -0.34  m_1 = 0.34  m_2 = -0.00
[INFO] [...] [cinematica]: Para a esquerda: 0,2 m/s por 2 s (0,4 m)
[INFO] [...] [cinematica]: duty: m_0 = 0.16  m_1 = 0.16  m_2 = -0.32
[INFO] [...] [cinematica]: Girando 90 graus para a esquerda
[INFO] [...] [cinematica]: duty: m_0 = 0.45  m_1 = 0.45  m_2 = 0.45
[INFO] [...] [cinematica]: Parado
```

Os duties da primeira linha são os mesmos da conta que você fez no papel.

**Por que `m_2 = -0.00`?** É zero. O computador calcula `sin(180°)` como `0,0000000000000001`, e não
exatamente 0. Com o sinal de menos da fórmula, sobra um "zero negativo" que não faz diferença.

No RViz, o robô sobe na tela, anda para a esquerda da tela sem virar e, por fim, gira um quarto de
volta.

## Passo 6: conferir o movimento (terminal 3)

Deixe isto rodando e execute o programa de novo no terminal 2 (com o `/sim/reset` antes):

```bash
ros2 topic echo /sim/pose
```

O `x` e o `y` são a posição real do robô no mapa, em metros. O `theta` é para onde ele está
virado, em radianos (1.57 = 90° = virado para cima na tela).

Resultado de um teste real:

| Movimento | Pedido | Medido |
|---|---|---|
| Para a frente | 1 m | **0,87 m** |
| Para a esquerda | 0,4 m | **0,31 m** (e virou **7°** sem querer) |
| Giro | 90° | **82°** |

**Pronto: lição concluída.** As direções estão certas: ele andou para a frente, para o lado e
girou como pedido. Mas andou **menos** do que o pedido. A próxima seção explica por quê.

---

## Por que o robô andou menos do que o pedido?

A conta está certa. O que falta é o motor obedecer certinho ao duty. Três coisas atrapalham, e
todas existem no robô real também (o simulador copia de propósito):

**1. Zona morta (a maior culpada).** O motor precisa de um mínimo de força para começar a girar.
No simulador, duty até **0,05** não move nada, e acima disso o motor perde esses 0,05:

```
o que o motor faz de verdade = (duty - 0,05) ÷ 0,95
```

| Duty mandado | O motor faz | Perda |
|---|---|---|
| 0,45 (giro) | 0,42 | 7% |
| 0,34 (frente) | 0,31 | 10% |
| 0,16 (`m_0` e `m_1` andando de lado) | 0,12 | **27%** |
| 0,32 (`m_2` andando de lado) | 0,28 | 13% |

Quanto **menor** o duty, maior a perda. Isso explica também o giro sem querer ao andar de lado:
as rodas da frente (duty 0,16) perderam muito mais que a de trás (0,32). As três ficaram fora de
proporção, e o robô girou um pouco.

**2. O motor demora para acelerar.** No começo de cada movimento, ele leva uns décimos de
segundo para chegar na velocidade.

**3. Cada motor é um pouco diferente** (`motor_strength` no `sim.yaml`), e as rodas escorregam.

A zona morta dá para corrigir na conta (primeiro desafio abaixo). As outras duas, não: para
acertar de verdade, o robô precisa **medir** o que fez, com os encoders. Isso é **odometria**,
o próximo passo depois desta lição.

---

## Para experimentar

**Cuidado com as paredes.** Na área de partida, o robô tem só uns **15 cm** livres de cada lado e
atrás. Ande para a frente primeiro (como no `main` desta lição) antes de testar movimentos para
o lado. Se bater, use o `/sim/reset`.

- **Diagonal:** `andar(0.2, 0.2, 0.0, 2.0);` anda para a frente e para a esquerda ao mesmo
  tempo, a 45°.
- **Andar fazendo curva:** `andar(0.2, 0.0, 0.5, 3.0);` anda para a frente **e** gira. O
  resultado é um arco.
- **Rápido demais:** `andar(1.0, 0.0, 0.0, 1.0);` precisaria de duty 1,38. Aparece o aviso
  `Rápido demais` e o robô anda na velocidade máxima possível, em linha reta.
- **Trocar a ordem:** gire 90° **antes** de andar para a frente. Para onde o robô vai na tela?
  (Lembre: `vx` é a frente **do robô**.)
- **Desafio 1: compensar a zona morta.** Coloque isto no `andar`, logo antes do `RCLCPP_INFO`:

  ```cpp
  // soma a zona morta: o motor perde 0,05, então mandamos 0,05 a mais
  for (int i = 0; i < 3; i++) {
      if (std::fabs(duty[i]) > 0.001) {
          duty[i] = std::copysign(0.05 + 0.95 * std::fabs(duty[i]), duty[i]);
      }
  }
  ```

  É a conta da zona morta ao contrário. O `std::copysign(valor, duty[i])` devolve o `valor`
  com o mesmo sinal do `duty[i]`, para funcionar também com duty negativo.

  No teste, com essa correção, os resultados foram:

  | Movimento | Pedido | Sem correção | Com correção |
  |---|---|---|---|
  | Frente | 1 m | 0,87 m | **0,95 m** |
  | Esquerda | 0,4 m | 0,31 m (virou 7°) | **0,38 m** (virou menos de 1°) |
  | Giro | 90° | 82° | **87°** |

  No robô real, a zona morta não é exatamente 0,05. Você vai ter que **medir**: aumente o duty
  de um motor aos poucos, com o `ros2 topic pub` (`{data: 0.02}`, `{data: 0.04}`...), e veja a
  partir de qual valor a roda começa a girar.

- **Desafio 2: um quadrado sem virar.** Faça o robô andar num quadrado de 0,25 m de lado
  **sempre olhando para a mesma direção**: frente, esquerda, trás, direita. Um carro não
  consegue fazer isso. Comece com um `andar(0.25, 0.0, 0.0, 5.0);` para sair da área de
  partida. Com menos que isso, o quadrado bate na parede que fica à esquerda da partida.

**Depois de qualquer mudança no código:** `colcon build --packages-select meu_robo` e rode de novo.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `No executable found` | Faltou o `source install/setup.bash` depois de compilar, faltaram as três linhas no `CMakeLists.txt` ou faltou compilar |
| `'M_PI' was not declared` ou erro no `sin` / `cos` | Faltou o `#include <cmath>` |
| Erro no `std::max` | Faltou o `#include <algorithm>`. Repare que o `std::max` usa **chaves** `{ }` em volta dos três números |
| Erro em `no->get_logger()` dentro do `andar` | O `no` tem que ser declarado **fora** do `main` (`rclcpp::Node::SharedPtr no;`) e, dentro do `main`, é `no = ...`, **sem** `auto` na frente. Com `auto`, você cria outro `no` só dentro do `main`, e o de fora fica vazio: o programa fecha com erro |
| O robô anda para o lado errado | Confira o sinal da fórmula (`-std::sin(a) * vx`) e a ordem do `ANGULO_RODA`: `{60.0, -60.0, 180.0}`, na ordem `m_0`, `m_1`, `m_2` |
| O robô gira muito mais ou muito menos que o pedido | Os ângulos têm que ser convertidos para radianos (`* M_PI / 180.0`). Sem isso, o `sin` e o `cos` dão valores errados |
| O robô não para (por exemplo, depois de um `Ctrl+C`) | Freio de emergência: `ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: set_speed_all, initparams: {speed: 0.0}}"` |
| O robô bateu e ficou preso | `ros2 service call /sim/reset std_srvs/srv/Trigger` |
