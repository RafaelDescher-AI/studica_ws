# Lição 1: rodar um motor (C++)

**Objetivo:** criar um node em C++ que faz `set_speed(0, 1.0)`, ou seja, liga o motor 0
com potência máxima por 3 segundos e depois para. Você vai ver a roda girar no simulador.

**Antes de começar:** a seção 2 do [COMO_USAR.md](../COMO_USAR.md) precisa estar feita
(`~/.bashrc` arrumado e o primeiro `colcon build`).

---

## O que você precisa saber antes

Cada motor da Titan tem um **tópico de comando**:

| Item | Valor |
|---|---|
| Tópico | `/titan0/m_N/cmd` (N = 0, 1 ou 2) |
| Tipo da mensagem | `std_msgs/msg/Float64` (um número só) |
| Valor | de -1.0 a 1.0 (potência, chamada de *duty*; negativo = ao contrário) |
| Para ver se a roda girou | `/titan0/m_N/rpm` e `/titan0/m_N/encoder` |

Dois cuidados que valem para todo programa:
- **A Titan repete o último comando para sempre.** Se o programa sair sem mandar `0.0`,
  a roda continua girando. No robô real é igual.
- **Não rode o `titan_example` antes.** Ele coloca os motores em modo PID, e aí o `/cmd`
  passa a ser ignorado. Se isso acontecer, reinicie o simulador.

---

## Passo 1: ligar o simulador (terminal 1)

```bash
ros2 launch studica_sim sim.launch.py
```

Deixe esse terminal rodando e abra outro (`Ctrl+Shift+'` no VS Code).

## Passo 2: criar o pacote (terminal 2)

O comando tem que ser rodado **dentro de `~/studica_ws/src`**:

```bash
cd ~/studica_ws/src
ros2 pkg create --build-type ament_cmake meu_robo --dependencies rclcpp std_msgs sensor_msgs studica_control --node-name rodar_motor
```

O que esse comando faz:
- cria a pasta `~/studica_ws/src/meu_robo/`, que é o seu pacote em C++;
- cria o arquivo `src/rodar_motor.cpp`, com um programa vazio;
- já escreve o `CMakeLists.txt` com o programa registrado (`add_executable`,
  `ament_target_dependencies` e `install`). Você não precisa mexer nele;
- `--dependencies` lista o que o pacote usa: `rclcpp` (ROS 2 em C++) e `std_msgs`
  (a mensagem `Float64`). `sensor_msgs` e `studica_control` não são usados nesta lição,
  mas vão servir quando você ler sensores e chamar serviços.

Confira: `ls ~/studica_ws/src` deve mostrar `meu_robo  studica_control  studica_sim`.

## Passo 3: escrever o programa

```bash
code ~/studica_ws/src/meu_robo/src/rodar_motor.cpp
```

Apague tudo o que tem no arquivo, cole isto e salve (`Ctrl+S`):

```cpp
#include <chrono>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motor0;

// liga o motor 0 com a potência pedida (-1.0 a 1.0)
void set_speed(double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motor0->publish(msg);
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    auto no = rclcpp::Node::make_shared("rodar_motor");
    motor0 = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_0/cmd", 10);

    // potência 1.0 por 3 segundos: manda 30 vezes, uma a cada 0,1 s
    for (int i = 0; i < 30 && rclcpp::ok(); i++) {
        set_speed(1.0);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // para o motor (a Titan repete o último comando para sempre)
    if (rclcpp::ok()) set_speed(0.0);

    rclcpp::shutdown();
    return 0;
}
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `rclcpp::Publisher<...>::SharedPtr motor0;` | Guarda o "alto-falante" do motor 0, para a função `set_speed` poder usar |
| `set_speed(duty)` | Monta a mensagem `Float64` com o número e publica no tópico do motor. É o mesmo nome usado no `titan_example.cpp` da Studica |
| `rclcpp::init(...)` | Liga o ROS dentro do programa. Sempre a primeira coisa |
| `Node::make_shared("rodar_motor")` | Cria o nó, com o nome que aparece no `ros2 node list` |
| `create_publisher<Float64>("/titan0/m_0/cmd", 10)` | Cria o alto-falante no tópico do motor 0. O `10` é o tamanho da fila; pode ignorar |
| O `for` | Manda `1.0` 30 vezes, uma a cada 0,1 s: são 3 segundos |
| `if (rclcpp::ok()) set_speed(0.0);` | Para o motor no final |
| `rclcpp::shutdown()` | Desliga o ROS dentro do programa. Sempre a última coisa |

### Por que não dá para simplificar mais

Duas coisas parecem exagero, mas sem elas o programa não funciona direito:

- **Mandar o comando várias vezes, e não uma só.** Logo depois de criar o publisher, o ROS
  ainda está "procurando" quem escuta o tópico, e a primeira mensagem pode se perder. Repetindo
  a cada 0,1 s, as próximas chegam. (O `ros2 topic pub -r 10` faz a mesma coisa.)
- **O `rclcpp::ok()`.** Ele vira `false` quando você aperta `Ctrl+C`. Sem ele, o `Ctrl+C`
  não interromperia o `for`, e o programa daria erro ao tentar publicar depois disso.

**Atenção ao `Ctrl+C`:** se você interromper o programa no meio, ele sai **sem** mandar o `0.0`,
e o motor continua girando. Para parar, use o freio de emergência (está em "Se algo der errado").

## Passo 4: compilar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source ~/.bashrc
```

Espere aparecer `Summary: 1 package finished`. O `source` só é necessário desta vez,
porque o pacote é novo.

Se der erro, o `colcon` mostra o arquivo e a linha. Quase sempre é um `;` ou `}` que faltou
na hora de colar.

## Passo 5: rodar

Com o simulador ligado no terminal 1:

```bash
ros2 run meu_robo rodar_motor
```

O programa não escreve nada no terminal: ele roda por 3 segundos e termina.
No RViz, o robô se mexe por 3 segundos e para.

## Passo 6: conferir que a roda girou (terminal 3)

Deixe isto rodando e execute o programa de novo no terminal 2:

```bash
ros2 topic echo /titan0/m_0/rpm
```

Você vai ver `data: 0.0`, depois cerca de `120` enquanto o motor está ligado
(120 rpm é a velocidade máxima do motor simulado), depois `0.0` de novo.

**Pronto: lição concluída.**

---

## Para experimentar

- **Outro motor:** troque `m_0` por `m_1` ou `m_2` no nome do tópico.
- **Outra potência:** troque o `1.0` do `set_speed(1.0)` (tente 0.3 e -0.3).
- **Outro tempo:** mude o `30` do `for`. Cada volta dura 0,1 s, então 50 = 5 segundos.
- **Escrever algo no terminal:** `RCLCPP_INFO(no->get_logger(), "Motor ligado");`
- **Vários motores ao mesmo tempo:** crie um publisher para cada motor (`motor1` no tópico
  `/titan0/m_1/cmd`, e assim por diante) e publique em todos dentro do `for`.
  Lembre de parar todos no final.
- **Desafio:** mande 0.3 em cada motor, um de cada vez, e anote para que lado cada roda
  empurra o robô. Que combinação dos três faz o robô andar para a frente?
  Isso é o começo da cinemática.

**Depois de qualquer mudança no código:** `colcon build --packages-select meu_robo` e rode
de novo. Em C++ isso é obrigatório: sem compilar, roda a versão antiga.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `Package 'meu_robo' not found` | Faltou o `source ~/.bashrc` do passo 4, ou abra um terminal novo |
| O pacote foi criado no lugar errado | O `ros2 pkg create` tem que ser rodado dentro de `~/studica_ws/src` |
| O robô não para (por exemplo, depois de um `Ctrl+C`) | Freio de emergência: `ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: set_speed_all, initparams: {speed: 0.0}}"` |
| O motor não obedece | Você rodou o `titan_example` antes: reinicie o simulador |
| O robô bateu e ficou preso | `ros2 service call /sim/reset std_srvs/srv/Trigger` leva o robô de volta para a área de partida |
| Linhas vermelhas embaixo dos `#include` no VS Code | É só o IntelliSense, o código compila. Já existe `.vscode/c_cpp_properties.json`; se continuar, `Ctrl+Shift+P` → **Developer: Reload Window** |

---

## Os outros `set_speed` da documentação da Studica

Na documentação aparecem três coisas com esse nome. Nesta lição você usou a primeira.

| Onde aparece | O que é | Quando usar |
|---|---|---|
| `set_speed(motor, duty)` no `titan_example.cpp` | Função que publica no tópico `/titan0/m_N/cmd` | **Comando de velocidade do dia a dia** (esta lição) |
| Serviço `/titan0/titan_cmd` com `params: "set_speed"` | Pedido e resposta, uma vez | Configuração e ações pontuais. A própria documentação diz para usar o `/cmd` para velocidade |
| `titan.SetSpeed(0, -0.2)` | Biblioteca `studica_driver`, que fala direto com o hardware da VMX, sem ROS | Não existe no PC nem no simulador. Programando com tópicos, o mesmo código funciona no simulador e no robô real |
