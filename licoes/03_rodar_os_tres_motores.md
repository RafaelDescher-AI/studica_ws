# Lição 3: rodar os três motores (C++)

**Objetivo:** criar um node em C++ que comanda os **três motores ao mesmo tempo**. O robô vai
girar no lugar para a esquerda, depois para a direita, e parar.

Na lição 1 o programa tinha **um** publisher, para o motor 0. Agora são três, um para cada
motor, todos no mesmo nó.

**Antes de começar:** a [lição 1](01_rodar_um_motor.md) precisa estar feita. A
[lição 2](02_ler_o_encoder.md) não é obrigatória, mas o desafio do final usa o que ela ensina.

---

## O que você precisa saber antes

O robô tem três rodas **omni**, espalhadas em volta do centro a cada 120°.
Vista de cima, com a frente do robô para cima:

```
                frente
                  ↑

       m_0 ●             ● m_1
             \         /
               \     /
                  +          ← centro do robô
                  |
                  |
                  ● m_2
```

| Motor | Tópico de comando | Onde fica a roda |
|---|---|---|
| `m_0` | `/titan0/m_0/cmd` | frente, à esquerda |
| `m_1` | `/titan0/m_1/cmd` | frente, à direita |
| `m_2` | `/titan0/m_2/cmd` | atrás, no meio |

Cada roda empurra o robô **de lado**, como se quisesse fazê-lo girar em volta do centro.
Então, quando os três motores recebem **o mesmo valor**, as três rodas empurram no mesmo
sentido de giro e o robô **gira no lugar**, sem sair do ponto:

| Os três motores com | O robô (visto de cima) |
|---|---|
| valor **positivo** (ex.: `0.5`) | gira para a **esquerda** (sentido anti-horário) |
| valor **negativo** (ex.: `-0.5`) | gira para a **direita** (sentido horário) |

Com `0.5`, o robô gira mais ou menos **100° por segundo**.

Os mesmos cuidados da lição 1 continuam valendo: a Titan repete o último comando para sempre
(então o programa tem que mandar `0.0` no final), e não rode o `titan_example` antes.

---

## Passo 1: ligar o simulador (terminal 1)

```bash
ros2 launch studica_sim sim.launch.py
```

## Passo 2: criar o arquivo do programa (terminal 2)

```bash
code ~/studica_ws/src/meu_robo/src/tres_motores.cpp
```

Cole isto e salve (`Ctrl+S`):

```cpp
#include <chrono>
#include <string>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

// um publisher para cada motor: motores[0], motores[1] e motores[2]
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motores[3];

// liga um motor (0, 1 ou 2) com a potência pedida (-1.0 a 1.0)
void set_speed(int motor, double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motores[motor]->publish(msg);
}

// manda uma potência para cada motor, durante alguns segundos
void mover(double duty0, double duty1, double duty2, double segundos) {
    int vezes = segundos * 10;  // uma vez a cada 0,1 s
    for (int i = 0; i < vezes && rclcpp::ok(); i++) {
        set_speed(0, duty0);
        set_speed(1, duty1);
        set_speed(2, duty2);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

// para os três motores (a Titan repete o último comando para sempre)
void parar() {
    if (rclcpp::ok()) {
        set_speed(0, 0.0);
        set_speed(1, 0.0);
        set_speed(2, 0.0);
    }
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    auto no = rclcpp::Node::make_shared("tres_motores");

    // cria os três publishers: /titan0/m_0/cmd, /titan0/m_1/cmd e /titan0/m_2/cmd
    for (int m = 0; m < 3; m++) {
        std::string topico = "/titan0/m_" + std::to_string(m) + "/cmd";
        motores[m] = no->create_publisher<std_msgs::msg::Float64>(topico, 10);
    }

    RCLCPP_INFO(no->get_logger(), "Girando para a esquerda");
    mover(0.5, 0.5, 0.5, 2.0);

    RCLCPP_INFO(no->get_logger(), "Girando para a direita");
    mover(-0.5, -0.5, -0.5, 2.0);

    RCLCPP_INFO(no->get_logger(), "Parado");
    parar();

    rclcpp::shutdown();
    return 0;
}
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `#include <string>` | Permite usar `std::string` (texto) e `std::to_string` |
| `...::SharedPtr motores[3];` | Um **vetor** (array) com lugar para 3 publishers. Eles são acessados por número: `motores[0]`, `motores[1]`, `motores[2]`. Na lição 1 era uma variável só, `motor0` |
| `set_speed(motor, duty)` | Igual à da lição 1, mas agora recebe também **qual** motor. É o mesmo formato do `set_speed(motor, duty)` do `titan_example.cpp` da Studica |
| `mover(duty0, duty1, duty2, segundos)` | Manda uma potência para cada motor, 10 vezes por segundo, pelo tempo pedido. É o `for` da lição 1, só que dentro de uma função, para poder ser usado várias vezes |
| `int vezes = segundos * 10;` | Converte segundos em "quantas vezes de 0,1 s". `2.0` vira `20` |
| `parar()` | Manda `0.0` para os três motores. O `if (rclcpp::ok())` é o mesmo da lição 1 |
| O `for` do `main` | Cria os três publishers. Em cada volta, `m` vale 0, 1 e 2 |
| `"/titan0/m_" + std::to_string(m) + "/cmd"` | Monta o nome do tópico: `std::to_string(1)` transforma o número `1` no texto `"1"`, e o `+` gruda os pedaços. Resultado: `"/titan0/m_1/cmd"` |
| `mover(0.5, 0.5, 0.5, 2.0);` | Os três motores com `0.5` por 2 segundos: o robô gira para a esquerda |
| `mover(-0.5, -0.5, -0.5, 2.0);` | Os três com `-0.5` por 2 segundos: gira de volta, para a direita |

### Por que criar uma função `mover`

Sem ela, cada movimento precisaria de um `for` inteiro, com três `set_speed` e o `sleep_for`.
Com a função, cada movimento é **uma linha**. Para inventar outro movimento, é só chamar
`mover(...)` de novo com outros números.

**Atenção ao `Ctrl+C`** (igual à lição 1): se você interromper o programa no meio, ele sai **sem**
mandar o `0.0`, e o robô continua girando. Para parar, use o freio de emergência
(está em "Se algo der errado").

## Passo 3: registrar o programa no `CMakeLists.txt`

```bash
code ~/studica_ws/src/meu_robo/CMakeLists.txt
```

Cole **logo acima** da linha `if(BUILD_TESTING)`, abaixo das linhas do `ler_encoder`:

```cmake
add_executable(tres_motores src/tres_motores.cpp)
ament_target_dependencies(tres_motores rclcpp std_msgs)
install(TARGETS tres_motores DESTINATION lib/${PROJECT_NAME})
```

São as mesmas três linhas da lição 2, só trocando o nome.

## Passo 4: compilar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
```

Espere aparecer `Summary: 1 package finished`.

## Passo 5: rodar (terminal 2)

```bash
ros2 run meu_robo tres_motores
```

No terminal aparece, com 2 segundos entre cada linha:

```
[INFO] [...] [tres_motores]: Girando para a esquerda
[INFO] [...] [tres_motores]: Girando para a direita
[INFO] [...] [tres_motores]: Parado
```

No RViz, o robô dá um pouco mais de meia volta para a esquerda, volta girando para a direita e para.
Ele **não sai do lugar**: só gira.

## Passo 6: conferir o giro (terminal 3)

O simulador publica onde o robô está de verdade no tópico `/sim/pose`. O campo `theta` é o
ângulo para onde o robô está virado, em **radianos** (`1.57` = 90° = virado para cima no RViz).
Deixe isto rodando e execute o programa de novo no terminal 2:

```bash
ros2 topic echo /sim/pose --field theta
```

Você vai ver algo assim (resultado de um teste real, convertido para graus ao lado):

```
1.571     ←  90°  parado, virado para cima
2.810     ← 161°  girando para a esquerda
-2.651    ← -152° passou de 180° (veja abaixo)
-1.836    ← -105° fim do giro para a esquerda
-2.983    ← -171° voltando, girando para a direita
2.471     ← 142°
1.393     ←  80°  parado de novo
```

**Por que o número pula de `3.14` para `-3.14`?** O ROS sempre mostra o ângulo entre -180° e 180°
(-3.14 a 3.14). Quando o robô passa de 180°, o número "dá a volta" e aparece negativo. É o
mesmo ângulo, só escrito de outro jeito: 190° e -170° apontam para o mesmo lugar.

**Pronto: lição concluída.**

---

## Por que o robô não volta exatamente para 90°?

No teste, o robô começou em 90° e terminou em **80°**, mesmo girando 2 segundos para cada lado
com a mesma potência. Isso **não** é erro no seu programa:

- **Os motores não são iguais.** O simulador imita isso de propósito (`motor_strength: [1.0, 0.97, 1.02]`
  no `sim.yaml`). No teste, com `0.5` nos três, os rpm ficaram em torno de **57, 55 e 58**.
- **As rodas escorregam um pouco**, e cada motor demora um tempo para acelerar e para frear.

No robô real acontece a mesma coisa, às vezes pior. Por isso, comandar o robô **só por tempo**
nunca é preciso. Para acertar o movimento, o robô precisa **medir** o que fez, com o encoder
(lição 2) ou o giroscópio. É o que o desafio abaixo começa a fazer.

---

## Para experimentar

- **Andar para a frente:** troque os dois `mover` por `mover(-0.5, 0.5, 0.0, 2.0);`.
  As duas rodas da frente giram em sentidos opostos e a de trás fica parada.
  Nos testes, o robô andou cerca de **0,7 m** para a frente em 2 segundos.
- **Andar para trás:** `mover(0.5, -0.5, 0.0, 2.0);`. **Cuidado:** na posição inicial, atrás
  do robô só tem uns 15 cm até a parede. Ande para a frente primeiro.
- **Uma volta inteira:** com `0.5` o robô gira cerca de 100° por segundo, então
  `mover(0.5, 0.5, 0.5, 3.6);` dá mais ou menos uma volta. Veja quanto sobra ou falta.
- **Um motor de cada vez:** `mover(0.3, 0.0, 0.0, 2.0);` e depois com o `0.3` em `duty1` e em `duty2`.
  Com uma roda só, o robô gira **e** anda ao mesmo tempo. Anote para que lado cada uma o leva.
- **Ver os rpm:** deixe o `ler_encoder` da lição 2 rodando em outro terminal enquanto o
  `tres_motores` roda. O rpm do `m_0` sobe para uns 57, cai para uns -57 e volta a 0.
- **Desafio (lição 2 + lição 3): uma volta pelo encoder.** Em vez de girar por tempo, faça o robô
  girar até o encoder do `m_0` andar **5270 ticks** a mais do que tinha no começo.

  De onde vem esse número: para o robô dar uma volta, cada roda percorre um círculo de raio
  0,18 m (a distância da roda ao centro). A roda tem raio 0,05 m, então ela precisa dar
  `0,18 ÷ 0,05 = 3,6` voltas. E `3,6 × 1464 ticks ≈ 5270 ticks`.

  Você vai precisar de uma assinatura do `/titan0/m_0/encoder` (como na lição 2) e de
  `rclcpp::spin_some(no);` dentro do `for` do `mover`, no lugar do `spin`. Guarde o valor do
  encoder antes de começar, porque ele não começa em 0.

  No teste, parando em 5270 ticks, o robô girou **372°**: passou um pouco, porque o motor
  demora para frear. Mesmo assim, fica bem mais perto do que girar por tempo.

**Depois de qualquer mudança no código:** `colcon build --packages-select meu_robo` e rode de novo.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `No executable found` | Faltaram as três linhas no `CMakeLists.txt`, ou faltou compilar depois de colar |
| Erro no `colcon build` apontando o `CMakeLists.txt` | As três linhas têm que ficar **fora** do bloco `if(BUILD_TESTING) ... endif()` |
| O robô anda em vez de girar | Algum dos três `duty` está diferente dos outros. Para girar no lugar, os três têm que ser iguais |
| Só uma ou duas rodas giram | Confira o `for` que cria os publishers: tem que ser `m < 3`, e o tópico tem que ficar `/titan0/m_N/cmd` |
| O robô não para (por exemplo, depois de um `Ctrl+C`) | Freio de emergência: `ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: set_speed_all, initparams: {speed: 0.0}}"` |
| O robô bateu e ficou preso | `ros2 service call /sim/reset std_srvs/srv/Trigger` leva o robô de volta para a área de partida |
| O motor não obedece | Você rodou o `titan_example` antes: reinicie o simulador |
