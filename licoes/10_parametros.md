# Lição 10: tirar as medidas do código (parâmetros e `.yaml`)

**Objetivo:** tirar do código o **raio da roda**, o **L** e a **velocidade máxima** do motor, e
colocar esses números num arquivo `.yaml`. Os seus programas leem o arquivo quando começam. Para
mudar uma medida, você muda o `.yaml` e reinicia o programa, **sem compilar de novo**.

**Antes de começar:** o `receber_cmd_vel` ([lição 5](05_receber_cmd_vel.md)) e o `odometria`
([lições 8](08_cinematica_direta.md) e [9](09_publicar_e_conferir.md)) precisam estar
funcionando.

---

## O que você precisa saber antes

### O problema: o mesmo número em dois lugares

Hoje, o começo do `receber_cmd_vel.cpp` e do `odometria.cpp` têm isto:

```cpp
const double L = 0.18;
const double RAIO_RODA = 0.05;
```

São **as mesmas medidas, escritas duas vezes**. Quando você medir o robô de verdade e descobrir
que a roda tem 0,048 m, vai ter que lembrar de mudar nos dois arquivos e compilar os dois. Se
esquecer um, um programa acha que a roda é de um tamanho e outro acha que é de outro.

### A solução: um arquivo de medidas

O ROS tem **parâmetros**: valores com nome que um programa recebe quando começa. E eles podem vir
de um arquivo `.yaml`, que é só um texto com `nome: valor`.

```
robo.yaml  ──(quando o programa começa)──►  receber_cmd_vel
           ──(quando o programa começa)──►  odometria
```

Um arquivo só, lido pelos dois programas. Mudou o arquivo, os dois mudam.

### De onde vêm os valores certos

O simulador também lê as medidas do robô de um `.yaml`: o
[sim.yaml](../src/studica_control/config/sim.yaml). Os números do seu arquivo precisam ser **os
mesmos** de lá, senão a sua conta não bate com a física do simulador:

| No `sim.yaml` | O que é | Valor | No seu `robo.yaml` |
|---|---|---|---|
| `wheel_radius` | raio da roda | `0.05` m | `raio_roda` |
| `wheel_distance` | o L: do centro do robô até cada roda | `0.18` m | `distancia_roda` |
| `motor_max_rpm` | rpm do motor com duty 1.0 | `120.0` | `rpm_max` |
| `encoder_counts_per_rev` | ticks do encoder por volta | `1464.0` | `ticks_por_volta` |

A "velocidade máxima" fica em **rpm**, porque é assim que o motor vem descrito. O `V_MAX` em m/s
continua sendo calculado no código a partir do `rpm_max` e do `raio_roda`, igual à lição 5.

---

## Passo 1: criar o `robo.yaml`

Crie uma pasta `config` dentro do pacote e o arquivo nela:

```bash
mkdir -p ~/studica_ws/src/meu_robo/config
code ~/studica_ws/src/meu_robo/config/robo.yaml
```

Cole isto e salve:

```yaml
# Medidas do robô. Os mesmos valores do sim.yaml do simulador.
# Escreva sempre com ponto: 120.0, não 120.

/**:
  ros__parameters:
    raio_roda: 0.05          # m (sim.yaml: wheel_radius)
    distancia_roda: 0.18     # m, o L (sim.yaml: wheel_distance)
    rpm_max: 120.0           # rpm com duty 1.0 (sim.yaml: motor_max_rpm)
    ticks_por_volta: 1464.0  # (sim.yaml: encoder_counts_per_rev)
```

### O que cada linha quer dizer

| Linha | O que faz |
|---|---|
| `/**:` | "Para **qualquer** programa". É assim que o mesmo arquivo serve para os dois |
| `ros__parameters:` | "Aqui dentro estão os parâmetros". São **dois** `_` no meio |
| `raio_roda: 0.05` | Um parâmetro: nome, dois pontos, valor |
| `# ...` | Comentário, igual ao `//` do C++ |

**Cuidado com dois detalhes do `.yaml`:**

- **Os espaços no começo da linha importam.** É assim que o `.yaml` sabe o que está dentro do quê.
  Use **espaços**, nunca `Tab`.
- **Sempre com ponto.** `120` é um número inteiro e `120.0` é um `double`. O seu código vai pedir
  `double`, e o ROS não converte sozinho.

## Passo 2: mudar o `receber_cmd_vel.cpp`

```bash
code ~/studica_ws/src/meu_robo/src/receber_cmd_vel.cpp
```

As linhas novas ou mudadas estão marcadas com `// NOVO`. O resto é o seu programa, sem mudar:

```cpp
#include <algorithm>
#include <cmath>
#include <string>

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

// NOVO: sem "const" e sem número. Os valores chegam do robo.yaml, lá no main
double L;
double RAIO_RODA;
double RPM_MAX;
double V_MAX;
const double ANGULO_RODA[3] = {60.0, -60.0, 180.0};

rclcpp::Node::SharedPtr no;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motores[3];

void set_speed(int motor, double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motores[motor]->publish(msg);
}

void chegou_cmd_vel(const geometry_msgs::msg::Twist & msg) {
    double vx = msg.linear.x;
    double vy = msg.linear.y;
    double w = msg.angular.z;

    double duty[3];

    for (int i = 0; i < 3; i++) {
        double a = ANGULO_RODA[i] * M_PI / 180;
        double v_roda = -std::sin(a) * vx + std::cos(a) * vy + L * w;
        duty[i] = v_roda / V_MAX;
    }

    double maior = std::max(
        {std::fabs(duty[0]), std::fabs(duty[1]), std::fabs(duty[2])}
    );

    if (maior > 1.0) {
        RCLCPP_WARN(no->get_logger(), "Rápido demais: reduzindo a velocidade dos três motores");
        for (int i = 0; i < 3; i++) {
            duty[i] /= maior;
        }
    }

    for (int i = 0; i < 3; i++) set_speed(i, duty[i]);
}

int main (int argc, char ** argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("receber_cmd_vel");

    // NOVO: pegar as medidas que vieram do robo.yaml
    L = no->declare_parameter<double>("distancia_roda");
    RAIO_RODA = no->declare_parameter<double>("raio_roda");
    RPM_MAX = no->declare_parameter<double>("rpm_max");
    V_MAX = RPM_MAX / 60.0 * 2.0 * M_PI * RAIO_RODA;  // NOVO: a mesma conta, agora aqui

    RCLCPP_INFO(no->get_logger(), "Medidas: raio = %.3f m, L = %.3f m, rpm max = %.1f",  // NOVO
                RAIO_RODA, L, RPM_MAX);

    motores[0] = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_0/cmd", 10);
    motores[1] = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_1/cmd", 10);
    motores[2] = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_2/cmd", 10);

    auto sub = no->create_subscription<geometry_msgs::msg::Twist>("/cmd_vel", 10, chegou_cmd_vel);

    RCLCPP_INFO(no->get_logger(), "Esperando comandos no /cmd_vel...");
    rclcpp::spin(no);

    rclcpp::shutdown();
    return 0;
}
```

### O que mudou

| Linha | O que faz |
|---|---|
| `double L;` (sem `const`, sem número) | A variável existe desde o começo, mas o valor só chega no `main`. Ela não pode ser `const`, porque vai receber um valor depois |
| `no->declare_parameter<double>("raio_roda")` | "Este programa tem um parâmetro chamado `raio_roda`, do tipo `double`. Me dá o valor dele." O valor vem do `.yaml` |
| `V_MAX = ...` | A mesma conta da lição 5. Saiu lá de cima porque precisa do `RAIO_RODA` e do `RPM_MAX`, que só existem depois de lidos |
| O `RCLCPP_INFO` das medidas | Mostra o que foi lido, para você conferir na tela |

Os nomes (`L`, `RAIO_RODA`...) continuaram os mesmos de propósito: assim a função
`chegou_cmd_vel` **não muda nada**.

O `declare_parameter` vem **depois** do `make_shared`, porque quem tem os parâmetros é o node
(`no`). Antes dessa linha, o node ainda não existe.

**Repare:** não tem nenhum valor padrão no código. Se o programa não receber o `.yaml`, ele **fecha
com erro** em vez de andar com um número inventado. É de propósito: é melhor o programa reclamar
do que o robô andar errado sem você perceber.

## Passo 3: mudar o `odometria.cpp`

```bash
code ~/studica_ws/src/meu_robo/src/odometria.cpp
```

Aqui muda só o começo do arquivo e o começo do `main`. **Do `for` que guarda o `ticks_antes` para
baixo, nada muda.**

Lá em cima, troque as três constantes:

```cpp
// antes:
const double L = 0.18;
const double RAIO_RODA = 0.05;
const double TICKS_POR_VOLTA = 1464.0;
```

por:

```cpp
// NOVO: os valores chegam do robo.yaml, lá no main
double L;
double RAIO_RODA;
double TICKS_POR_VOLTA;
```

E no `main`, logo depois do `make_shared`, coloque as três leituras:

```cpp
int main(int argc, char ** argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("odometria");

    // NOVO: pegar as medidas que vieram do robo.yaml
    L = no->declare_parameter<double>("distancia_roda");
    RAIO_RODA = no->declare_parameter<double>("raio_roda");
    TICKS_POR_VOLTA = no->declare_parameter<double>("ticks_por_volta");

    auto sub0 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/encoder", 10, chegou_m0);
    // ... daqui para baixo, igual ao que já estava
```

A odometria não usa o `rpm_max`, então não lê ele. Cada programa pega do `.yaml` **só o que
precisa**, e ignora o resto.

## Passo 4: compilar

O `CMakeLists.txt` e o `package.xml` **não mudam**: parâmetro já faz parte do `rclcpp`.

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
```

Espere aparecer `Summary: 1 package finished`.

## Passo 5: ver o erro de propósito

Antes de usar o `.yaml`, rode **sem** ele, para conhecer o erro:

```bash
ros2 run meu_robo receber_cmd_vel
```

O programa fecha na hora com:

```
terminate called after throwing an instance of 'rclcpp::exceptions::UninitializedStaticallyTypedParameterException'
  what():  Statically typed parameter 'distancia_roda' must be initialized.
```

Traduzindo: "o parâmetro `distancia_roda` não recebeu valor". Ninguém deu o `.yaml` para ele. É
exatamente o que você queria: sem as medidas, ele não anda.

## Passo 6: rodar com o `.yaml`

Agora sim. São 4 terminais. Em cada terminal novo, antes de tudo:
`source ~/studica_ws/install/setup.bash`.

| Terminal | Comando |
|---|---|
| 1 | `ros2 launch studica_sim sim.launch.py` |
| 2 | `ros2 run meu_robo receber_cmd_vel --ros-args --params-file ~/studica_ws/src/meu_robo/config/robo.yaml` |
| 3 | `ros2 service call /sim/reset std_srvs/srv/Trigger` e depois `ros2 run meu_robo odometria --ros-args --params-file ~/studica_ws/src/meu_robo/config/robo.yaml` |
| 4 | `ros2 run meu_robo teclado_wasd` |

O que o pedaço novo quer dizer:

| Pedaço | O que faz |
|---|---|
| `--ros-args` | "Daqui para a frente são opções do ROS, não do meu programa" |
| `--params-file <caminho>` | "Leia os parâmetros deste arquivo" |

No terminal 2 tem que aparecer:

```
[INFO] [receber_cmd_vel]: Medidas: raio = 0.050 m, L = 0.180 m, rpm max = 120.0
[INFO] [receber_cmd_vel]: Esperando comandos no /cmd_vel...
```

Dirija com o W A S D. O robô tem que andar **igualzinho** à lição 9: os números são os mesmos, só
mudaram de lugar.

## Passo 7: conferir os parâmetros de fora

Num **terminal 5**, pergunte para cada programa quais parâmetros ele tem:

```bash
ros2 param list /receber_cmd_vel
```

Aparece `distancia_roda`, `raio_roda` e `rpm_max` (e um `use_sim_time`, que todo node tem). E o
valor de um deles:

```bash
ros2 param get /odometria raio_roda
```

```
Double value is: 0.05
```

## Passo 8: mudar uma medida sem compilar

Agora a parte boa. Vamos fingir que a roda é **o dobro** do tamanho, só para ver a odometria
mudar.

1. No `robo.yaml`, troque `raio_roda: 0.05` por `raio_roda: 0.10` e salve.
2. No terminal 3, `Ctrl+C` na odometria, chame o `/sim/reset` e rode a odometria de novo (o mesmo
   comando, com o `--params-file`).
3. Segure o **W** por uns 2 segundos.

A odometria diz que o robô andou **o dobro** do que ele andou de verdade: ela acha que cada volta
da roda anda o dobro. E você **não rodou o `colcon build`**.

**Volte o `raio_roda` para `0.05`** e reinicie a odometria e o `receber_cmd_vel`.

**Pronto: lição concluída.** As medidas do robô ficam num lugar só, e trocar de simulador para o
robô real é trocar os números do `robo.yaml`.

---

## O limite desta lição

- **O `.yaml` só é lido quando o programa começa.** Se você mudar o arquivo com o programa
  rodando, nada acontece até você reiniciar ele.
- **Ainda sobram números no código.** O `ANGULO_RODA`, a posição de partida da odometria
  (`1.792, 0.359`) e o tempo do loop (`0.05` s) continuam fixos. A posição de partida é da arena,
  não do robô. Os ângulos são uma lista, e lista no `.yaml` fica para uma lição futura.
- **O caminho do `.yaml` é o da pasta `src`.** Funciona no seu PC, mas o comando ficou comprido.
  O jeito "oficial" é instalar o `.yaml` junto com o pacote e ligar tudo com um **launch file**,
  que é um assunto para outra lição.

---

## Para experimentar

- **O raio verdadeiro.** O `sim.yaml` tem `true_wheel_radius_scale: 0.99`: a roda "de verdade" do
  simulador é 1% menor que 0,05, ou seja, `0.0495`. Ponha `raio_roda: 0.0495` no `robo.yaml`,
  reinicie a odometria (com o `/sim/reset`) e ande em linha reta até perto da parede. Compare o `y`
  da sua odometria com o do `/sim/pose`:

  ```bash
  ros2 topic echo --once /sim/pose
  ```

  Ficou mais perto do que com `0.05`? É assim que se **calibra** um robô de verdade: mede, ajusta
  o `.yaml`, mede de novo.

- **Todos os parâmetros de uma vez.** Com a odometria rodando:

  ```bash
  ros2 param dump /odometria
  ```

  Ele imprime os parâmetros no mesmo formato de um `.yaml`.

- **Só para um programa.** Troque o `/**:` do `robo.yaml` por `odometria:` e rode o
  `receber_cmd_vel` com esse arquivo. O que acontece? Por quê? (Depois, volte para `/**:`.)

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `Statically typed parameter 'raio_roda' must be initialized.` | O programa não recebeu esse parâmetro. Confira: (1) você pôs o `--ros-args --params-file ...` no comando? (2) o nome no `.yaml` é **igual** ao do `declare_parameter`, letra por letra? (3) escreveu `ros__parameters` com **dois** `_`? |
| `InvalidParameterTypeException` falando de `integer` | Você escreveu um número sem ponto no `.yaml` (`120` em vez de `120.0`) |
| Erro falando de `parse` ou de `yaml` | O `.yaml` está mal escrito. Confira os espaços no começo das linhas (só espaços, nada de `Tab`) e o `:` depois de cada nome |
| Erro dizendo que não achou ou não abriu o arquivo | O caminho depois do `--params-file` está errado. Confira com `ls ~/studica_ws/src/meu_robo/config/robo.yaml` |
| `error: assignment of read-only variable 'L'` | Ficou o `const` na frente do `double L;`. Tire o `const` |
| `error: 'L' was not declared in this scope` | Você apagou a linha `double L;` lá em cima em vez de só tirar o `= 0.18` dela |
| Mudei o `.yaml` e nada mudou | O programa só lê o arquivo quando começa. Dê `Ctrl+C` e rode de novo |
| O robô não anda, ou anda esquisito, e o `L`/`raio` aparecem certos na tela | O `V_MAX` está sendo calculado **antes** do `declare_parameter` (por exemplo, lá em cima: `double V_MAX = RPM_MAX / 60.0 ...`), quando o `RAIO_RODA` e o `RPM_MAX` ainda valem zero. Aí o `V_MAX` vira zero e a divisão do duty dá `inf` ou `nan`. A conta do `V_MAX` tem que vir **depois** das leituras, no `main` |
