# Lição 2: ler o encoder (C++)

**Objetivo:** criar um node em C++ que **escuta** o encoder e o rpm do motor 0 e mostra
no terminal quantos ticks a roda andou, quantas voltas isso dá e a velocidade em rpm.

Na lição 1 o programa **publicava** (mandava comando para o motor).
Agora ele vai **assinar** um tópico, ou seja, receber os dados que outro nó publica.

**Antes de começar:** a [lição 1](01_rodar_um_motor.md) precisa estar feita (o pacote `meu_robo` existe
e o `rodar_motor` funciona). Você vai usar o `rodar_motor` para fazer a roda girar.

---

## O que você precisa saber antes

Cada motor da Titan publica dois tópicos de leitura, 20 vezes por segundo:

| Tópico | Tipo da mensagem | O que vem nele |
|---|---|---|
| `/titan0/m_N/encoder` | `std_msgs/msg/Float64` | Quantos **ticks** a roda já andou desde que o simulador ligou |
| `/titan0/m_N/rpm` | `std_msgs/msg/Float64` | A velocidade da roda agora, em **rotações por minuto** |

- **Tick** é a menor unidade que o encoder mede. Neste motor, **1464 ticks = 1 volta da roda**.
- O encoder **soma** os ticks: girando para a frente o número sobe; para trás, desce.
  Ele não volta a zero sozinho (nem com o `/sim/reset`).
- O `/encoder` manda ticks puros porque no `params.yaml` está `dist_per_tick: 1.0`.
  Se você mudar esse valor, o tópico passa a mandar `ticks × dist_per_tick` (por exemplo, metros).

Confira pelo terminal antes de programar (com o simulador ligado):

```bash
ros2 topic echo /titan0/m_0/encoder
```

---

## Passo 1: ligar o simulador (terminal 1)

```bash
ros2 launch studica_sim sim.launch.py
```

## Passo 2: criar o arquivo do programa (terminal 2)

O pacote já existe, então desta vez não tem `ros2 pkg create`. É só criar um arquivo novo
ao lado do `rodar_motor.cpp`:

```bash
code ~/studica_ws/src/meu_robo/src/ler_encoder.cpp
```

Cole isto e salve (`Ctrl+S`):

```cpp
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

rclcpp::Node::SharedPtr no;
double rpm = 0.0;  // último rpm que chegou

// o ROS chama esta função toda vez que chega um rpm novo
void chegou_rpm(const std_msgs::msg::Float64 & msg) {
    rpm = msg.data;
}

// o ROS chama esta função toda vez que chega uma contagem nova do encoder
void chegou_encoder(const std_msgs::msg::Float64 & msg) {
    double ticks = msg.data;
    double voltas = ticks / 1464.0;  // 1464 ticks = 1 volta da roda
    RCLCPP_INFO(no->get_logger(), "ticks: %.0f   voltas: %.2f   rpm: %.1f", ticks, voltas, rpm);
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("ler_encoder");

    auto sub_encoder = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/encoder", 10, chegou_encoder);
    auto sub_rpm = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/rpm", 10, chegou_rpm);

    // fica esperando mensagens e chamando as funções acima, até o Ctrl+C
    rclcpp::spin(no);

    rclcpp::shutdown();
    return 0;
}
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `rclcpp::Node::SharedPtr no;` | Guarda o nó fora do `main`, para a função `chegou_encoder` poder escrever no terminal com ele |
| `double rpm = 0.0;` | Guarda o último rpm que chegou, para mostrar junto com o encoder |
| `chegou_rpm(msg)` | **Callback**: você não chama essa função, quem chama é o ROS, toda vez que chega mensagem no `/rpm`. Ela só guarda o valor |
| `chegou_encoder(msg)` | Outro callback, para o `/encoder`. Converte ticks em voltas e escreve a linha no terminal |
| `RCLCPP_INFO(...)` | Escreve no terminal. Funciona como o `printf`: `%.0f` = número sem casas decimais, `%.2f` = com 2 casas |
| `create_subscription<Float64>("/titan0/m_0/encoder", 10, chegou_encoder)` | Assina o tópico: "quando chegar mensagem aqui, chame `chegou_encoder`". O `10` é o tamanho da fila; pode ignorar |
| `auto sub_encoder = ...` | Guardar a assinatura numa variável é obrigatório: se ela for jogada fora, a assinatura é cancelada e nada chega |
| `rclcpp::spin(no)` | Fica parado esperando mensagens e chamando os callbacks. Só sai quando você aperta `Ctrl+C` |

### Publicar × assinar

| | Lição 1 (`rodar_motor`) | Lição 2 (`ler_encoder`) |
|---|---|---|
| Direção | Programa → motor | Sensor → programa |
| Cria com | `create_publisher` | `create_subscription` |
| Quem decide quando roda | O seu `for` | O ROS, quando chega mensagem (callback) |
| Como o programa "fica vivo" | O `for` com `sleep_for` | O `rclcpp::spin` |

**Aqui o `Ctrl+C` é seguro.** Este programa só lê, não manda nada para o motor.
Pode interromper quando quiser.

## Passo 3: registrar o programa no `CMakeLists.txt`

Na lição 1, o `ros2 pkg create --node-name rodar_motor` registrou o programa sozinho.
Um arquivo novo você registra à mão:

```bash
code ~/studica_ws/src/meu_robo/CMakeLists.txt
```

Ache a linha `if(BUILD_TESTING)` e cole **logo acima dela**:

```cmake
add_executable(ler_encoder src/ler_encoder.cpp)
ament_target_dependencies(ler_encoder rclcpp std_msgs)
install(TARGETS ler_encoder DESTINATION lib/${PROJECT_NAME})
```

| Linha | O que faz |
|---|---|
| `add_executable(ler_encoder src/ler_encoder.cpp)` | Cria o programa `ler_encoder` a partir desse arquivo. O primeiro nome é o que você usa no `ros2 run` |
| `ament_target_dependencies(...)` | Diz o que o programa usa: `rclcpp` (ROS em C++) e `std_msgs` (o `Float64`) |
| `install(...)` | Copia o programa para onde o `ros2 run` procura. Sem isso, dá `No executable found` |

Para cada programa novo que você fizer, repita essas três linhas trocando o nome.

## Passo 4: compilar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
```

Espere aparecer `Summary: 1 package finished`. Desta vez não precisa de `source ~/.bashrc`:
o pacote não é novo, só ganhou um programa.

## Passo 5: rodar (terminal 2)

```bash
ros2 run meu_robo ler_encoder
```

Aparecem 20 linhas por segundo, com a roda parada:

```
[INFO] [...] [ler_encoder]: ticks: 0   voltas: 0.00   rpm: 0.0
```

Se você já girou o motor antes, os ticks não começam em 0. É normal: o encoder só soma.

## Passo 6: girar a roda e ver os números mudarem (terminal 3)

Deixe o `ler_encoder` rodando e, num terceiro terminal, rode o programa da lição 1:

```bash
ros2 run meu_robo rodar_motor
```

No terminal 2 você vai ver algo assim (resultado de um teste real):

```
ticks: 0      voltas: 0.00   rpm: 0.0      ← parado
ticks: 651    voltas: 0.44   rpm: 104.9    ← acelerando
ticks: 2957   voltas: 2.02   rpm: 120.2    ← velocidade máxima
ticks: 5300   voltas: 3.62   rpm: 119.9
ticks: 7642   voltas: 5.22   rpm: 119.7
ticks: 8657   voltas: 5.91   rpm: 64.9     ← freando
ticks: 8813   voltas: 6.02   rpm: 0.0      ← parado de novo
```

**Confira a conta:** 120 rpm = 2 voltas por segundo. Durante 3 segundos são **6 voltas**,
ou 6 × 1464 ≈ **8800 ticks**. É o que o encoder mediu.

`Ctrl+C` no terminal 2 para parar de ler.

**Pronto: lição concluída.**

---

## Para experimentar

- **Outro motor:** troque `m_0` por `m_1` ou `m_2` **nos dois** tópicos.
- **Girar para trás:** no `rodar_motor.cpp`, troque `set_speed(1.0)` por `set_speed(-1.0)`, compile e rode.
  Os ticks descem e o rpm fica negativo.
- **Zerar o encoder** (com o `ler_encoder` rodando, para ver o número voltar a 0):
  ```bash
  ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: reset_encoder, initparams: {n_encoder: 0}}"
  ```
- **Distância em metros:** a roda tem raio de 0,05 m, então cada volta anda `2 × 3.1416 × 0.05 ≈ 0.314 m`
  na borda da roda. Acrescente `double metros = voltas * 0.314;` e mostre no `RCLCPP_INFO`
  (acrescente `   metros: %.2f` no texto e `metros` no fim da lista).
- **Mostrar menos linhas:** 20 linhas por segundo é muito para ler. Crie um contador
  (`int contador = 0;` lá em cima, junto do `rpm`) e só escreva quando `contador % 10 == 0`.
  Assim aparecem 2 linhas por segundo. 
- **Os três motores de uma vez:** crie uma assinatura e um callback para cada `/titan0/m_N/encoder`.
  Depois, rode `ros2 topic pub -r 10 /titan0/m_0/cmd std_msgs/msg/Float64 "{data: 0.3}"`
  e veja quais rodas contam ticks. (Resposta do teste: só a `m_0`. As outras rodas ficam em 0,
  porque o encoder mede o motor, e os motores `m_1` e `m_2` não receberam comando.)
- **Desafio (lição 1 + lição 2):** um programa só, que liga o motor 0 e **para quando a roda completar
  3 voltas**, em vez de parar depois de 3 segundos. Você precisa de um publisher (lição 1) e de uma
  assinatura (esta lição) no mesmo nó. No lugar do `spin`, use `rclcpp::spin_some(no);` dentro do `for`:
  ele processa as mensagens que chegaram e volta logo, sem travar o programa.
  Isso é o começo do controle com sensor: em vez de tempo, o robô para pela distância.

**Depois de qualquer mudança no código:** `colcon build --packages-select meu_robo` e rode de novo.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `No executable found` | Faltou a linha `install(...)` no `CMakeLists.txt`, ou faltou compilar depois de colar |
| Erro no `colcon build` apontando o `CMakeLists.txt` | As três linhas foram coladas no lugar errado. Elas têm que ficar **fora** do bloco `if(BUILD_TESTING) ... endif()` |
| O programa roda mas não escreve nada | O simulador não está ligado, ou o nome do tópico está errado. Confira com `ros2 topic list \| grep encoder` |
| O rpm aparece sempre `0.0`, mas os ticks mudam | O nome do tópico do rpm está errado (os dois têm que ser do mesmo motor) |
| Os ticks não começam em 0 | Normal: o encoder soma desde que o simulador ligou. Use o `reset_encoder` de "Para experimentar" |
| A roda não gira com o `rodar_motor` | Veja a tabela "Se algo der errado" da [lição 1](01_rodar_um_motor.md) |
| Linhas vermelhas embaixo dos `#include` no VS Code | É só o IntelliSense, o código compila. `Ctrl+Shift+P` → **Developer: Reload Window** |
