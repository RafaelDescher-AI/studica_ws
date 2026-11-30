# Lição 7: o seu teclado, igual o `gamepad1` da FTC

**Objetivo:** escrever o seu próprio node de teclado, que publica no `/cmd_vel`. Cada tecla vira um
`true`/`false`, do mesmo jeito que o `gamepad1.a` da FTC: `teclado1.w` é `true` enquanto o W está
apertado. Com isso, W + A faz diagonal, soltar o W vira só esquerda, e soltar tudo para o robô **na
hora**.

A lição tem duas partes:

1. **O teclado** (`teclado1`): andar com W A S D e girar com Q E.
2. **O heading** (field centric): usar a IMU para o W ir sempre para a **frente da arena**, não
   importa para onde o robô aponte.

**Antes de começar:** o seu `receber_cmd_vel` da [lição 5](05_receber_cmd_vel.md) precisa estar
feito e compilando.

---

# Parte 1: o teclado

## O que você precisa saber antes

### Por que não no terminal

O jeito mais comum de ler o teclado é pelo **terminal** (é assim que o `teleop_twist_keyboard`
pronto do ROS faz). E o terminal tem um problema sério: ele avisa quando uma tecla é **apertada**,
mas **nunca** quando ela é **solta**. Por isso, num teclado de terminal:

- o robô demora para parar, porque o programa só percebe que você soltou quando as teclas param de
  chegar;
- segurando W + A e soltando o W, ele continua na diagonal, porque o terminal não avisa que o W
  foi solto.

Uma **janela** recebe os dois avisos: "apertou" **e** "soltou". Por isso este node abre uma
janelinha e lê o teclado por ela.

### A biblioteca SDL2

Para abrir a janela e ler o teclado, usamos a **SDL2**. É uma biblioteca de jogos, e o pacote
`joy` do ROS usa ela para ler controles. Ela já vem instalada no seu Ubuntu (no robô de verdade,
se faltar: `sudo apt install libsdl2-dev`).

A função que importa é esta:

```cpp
const Uint8 * t = SDL_GetKeyboardState(NULL);
```

Ela devolve uma **lista com uma posição para cada tecla do teclado**. Cada posição vale `1`
(apertada) ou `0` (solta). `t[SDL_SCANCODE_W]` é a posição do W, `t[SDL_SCANCODE_A]` a do A, e
assim por diante.

### O `teclado1`, igual o `gamepad1`

Na FTC, você escreve `gamepad1.a` e recebe `true` ou `false`. Para ficar igual, juntamos as teclas
numa `struct`:

```cpp
struct Teclado {
    bool w, a, s, d, q, e, espaco;
};

Teclado teclado1;
```

Uma `struct` é só uma caixa com várias variáveis dentro. `teclado1.w` é o `bool` do W,
`teclado1.a` o do A...

Quem enche a caixa é a função `atualizar_teclado()`, que copia a lista da SDL para o `teclado1`:

```cpp
teclado1.w = t[SDL_SCANCODE_W];   // 1 vira true, 0 vira false
```

| FTC SDK | Aqui |
|---|---|
| `gamepad1.a` | `teclado1.w` |
| o SDK atualiza o `gamepad1` sozinho a cada loop | você chama `atualizar_teclado()` a cada volta do `while` |
| `while (opModeIsActive())` | `while (rodando)` |

### O loop: 50 vezes por segundo

O programa fica num `while` que, a cada volta:

1. lê os avisos da janela (o `SDL_PollEvent`). **Sem isso a lista de teclas não atualiza**;
2. chama o `atualizar_teclado()`;
3. monta o `/cmd_vel` **do zero**, olhando o `teclado1`, e publica;
4. espera 20 ms (`SDL_Delay(20)`) e volta.

Como o `cmd` é montado do zero toda vez, nada fica "lembrado" de uma volta para a outra. Se nenhuma
tecla está apertada, sai tudo `0`, e o robô para.

**Cada tecla soma no seu eixo.** W soma `+0.2` no `x`, A soma `+0.2` no `y`. W + A juntos dão `x` e
`y` ao mesmo tempo: diagonal. W + S se cancelam: `0`.

### Quem pega o `Ctrl+C`

Normalmente, o `rclcpp::init` faz o ROS pegar o `Ctrl+C`. Aí o ROS desliga antes de o seu código
mandar o `0` final, e o robô seguiria andando (a Titan repete o último comando, lição 1).

Por isso, aqui o `init` ganha uma opção a mais, `rclcpp::SignalHandlerOptions::None`, que diz "ROS,
não pegue o `Ctrl+C`". Quem pega passa a ser a SDL, que transforma o `Ctrl+C` no mesmo aviso de
"fecharam a janela" (`SDL_QUIT`). O seu `while` vê esse aviso, sai, manda o `0` e desliga tudo
direitinho.

---

## Passo 1: escrever o arquivo

Se você já tem um `teclado_wasd.cpp` (do terminal), **apague tudo** dentro dele e escreva este no
lugar. Se não tem, crie:

```bash
code ~/studica_ws/src/meu_robo/src/teclado_wasd.cpp
```

Digite:

```cpp
#include <SDL2/SDL.h>

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"

const double VELOCIDADE = 0.2;  // m/s, teclas de andar
const double GIRO = 0.5;        // rad/s, teclas de girar

// Igual o gamepad1 da FTC: cada tecla é true enquanto está apertada
struct Teclado {
    bool w, a, s, d, q, e, espaco;
};

Teclado teclado1;

// Lê o teclado e preenche o teclado1. Chame uma vez em cada volta do while
void atualizar_teclado() {
    const Uint8 * t = SDL_GetKeyboardState(NULL);  // 1 = apertada, 0 = solta
    teclado1.w = t[SDL_SCANCODE_W];
    teclado1.a = t[SDL_SCANCODE_A];
    teclado1.s = t[SDL_SCANCODE_S];
    teclado1.d = t[SDL_SCANCODE_D];
    teclado1.q = t[SDL_SCANCODE_Q];
    teclado1.e = t[SDL_SCANCODE_E];
    teclado1.espaco = t[SDL_SCANCODE_SPACE];
}

int main(int argc, char ** argv) {
    // None: o ROS deixa o Ctrl+C para a SDL, que avisa o nosso while
    rclcpp::init(argc, argv, rclcpp::InitOptions(), rclcpp::SignalHandlerOptions::None);
    auto no = rclcpp::Node::make_shared("teclado_wasd");
    auto pub = no->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window * janela = SDL_CreateWindow("Teclado do robo",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 300, 200, 0);

    printf("Clique na janela. W/S: frente/tras  A/D: esquerda/direita  Q/E: girar  Espaco: freio\n");
    printf("Para sair: feche a janela ou Ctrl+C aqui\n");

    bool rodando = true;
    while (rodando) {
        SDL_Event evento;
        while (SDL_PollEvent(&evento)) {  // lê o que aconteceu na janela
            if (evento.type == SDL_QUIT) rodando = false;  // fechou a janela ou Ctrl+C
        }

        atualizar_teclado();

        geometry_msgs::msg::Twist cmd;  // começa com tudo 0
        if (teclado1.w) cmd.linear.x += VELOCIDADE;
        if (teclado1.s) cmd.linear.x -= VELOCIDADE;
        if (teclado1.a) cmd.linear.y += VELOCIDADE;
        if (teclado1.d) cmd.linear.y -= VELOCIDADE;
        if (teclado1.q) cmd.angular.z += GIRO;
        if (teclado1.e) cmd.angular.z -= GIRO;
        if (teclado1.espaco) cmd = geometry_msgs::msg::Twist();  // freio: tudo 0

        pub->publish(cmd);
        SDL_Delay(20);  // espera 20 ms: 50 vezes por segundo
    }

    pub->publish(geometry_msgs::msg::Twist());  // para o robô antes de sair
    SDL_DestroyWindow(janela);
    SDL_Quit();
    rclcpp::shutdown();
    return 0;
}
```

O que cada parte faz:

| Parte | O que faz |
|---|---|
| `#include <SDL2/SDL.h>` | Traz a SDL2 |
| `struct Teclado` e `Teclado teclado1` | A "caixa" com um `bool` para cada tecla, igual o `gamepad1` |
| `atualizar_teclado()` | Copia a lista da SDL (`1`/`0`) para o `teclado1` (`true`/`false`) |
| `rclcpp::SignalHandlerOptions::None` | O ROS não pega o `Ctrl+C`, a SDL pega (veja lá em cima) |
| `SDL_Init(SDL_INIT_VIDEO)` | Liga a parte de janelas da SDL (o teclado vem junto) |
| `SDL_CreateWindow(...)` | Abre uma janela de 300 x 200 no meio da tela, com esse título |
| `while (SDL_PollEvent(&evento))` | Lê **todos** os avisos que a janela recebeu desde a última volta. É ele que atualiza a lista de teclas |
| `evento.type == SDL_QUIT` | Alguém fechou a janela (no X) ou apertou `Ctrl+C` no terminal |
| `geometry_msgs::msg::Twist cmd;` | Fica **dentro** do `while`: começa do zero toda volta |
| `cmd.linear.x += VELOCIDADE` | **Soma** em vez de trocar. Assim, W + S dá `0`, e W + A dá diagonal |
| `if (teclado1.espaco) cmd = ...Twist();` | Freio: vem **depois** das outras teclas, para ganhar delas |
| `SDL_Delay(20)` | Espera 20 ms. Sem ele, o loop rodaria milhares de vezes por segundo à toa |
| `SDL_DestroyWindow` e `SDL_Quit` | Fecham a janela e desligam a SDL, na ordem contrária de como foram abertas |

## Passo 2: avisar o CMake

```bash
code ~/studica_ws/src/meu_robo/CMakeLists.txt
```

**Junto dos outros `find_package`** (logo abaixo do `find_package(geometry_msgs REQUIRED)`):

```cmake
find_package(SDL2 REQUIRED)
```

**Logo acima** da linha `if(BUILD_TESTING)`, abaixo das linhas do `receber_cmd_vel`. Se você já
tem as linhas do `teclado_wasd`, só falta a do meio, o `target_link_libraries`:

```cmake
add_executable(teclado_wasd src/teclado_wasd.cpp)
ament_target_dependencies(teclado_wasd rclcpp geometry_msgs)
target_link_libraries(teclado_wasd SDL2::SDL2)
install(TARGETS teclado_wasd DESTINATION lib/${PROJECT_NAME})
```

O `ament_target_dependencies` serve para pacotes do ROS. A SDL2 não é do ROS, então ela entra pelo
`target_link_libraries`.

## Passo 3: avisar o `package.xml`

```bash
code ~/studica_ws/src/meu_robo/package.xml
```

Abaixo do `<depend>geometry_msgs</depend>`:

```xml
  <depend>libsdl2-dev</depend>
```

## Passo 4: compilar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
```

Espere aparecer `Summary: 1 package finished`.

## Passo 5: ligar o simulador e o `receber_cmd_vel`

Terminal 1:

```bash
ros2 launch studica_sim sim.launch.py
```

Terminal 2:

```bash
ros2 run meu_robo receber_cmd_vel
```

**Só um teclado de cada vez.** Se algum outro node que manda no `/cmd_vel` estiver aberto (um teclado
antigo ou o `teleop_twist_keyboard`), feche ele com `Ctrl+C`. Dois nodes mandando no `/cmd_vel`
brigam.

## Passo 6: ligar o teclado (terminal 3)

```bash
ros2 run meu_robo teclado_wasd
```

Abre uma janelinha chamada **Teclado do robo**. Ela fica vazia (preta), e é assim mesmo. Ela só
existe para receber as teclas.

## Passo 7: dirigir

**Clique na janela** antes de apertar as teclas. Agora as teclas vão para ela, não para o terminal.

1. **Segure** o `W`: anda para a frente. **Solte**: para **na hora**.
2. Segure `W` e, sem soltar, segure `A`: **diagonal**.
3. Continue segurando o `A` e **solte só o `W`**: vira só esquerda.
4. Segure `A` e `Q` juntos: anda de lado girando.
5. Segure `W` e `S` juntos: fica parado (um cancela o outro).
6. Segurando o `W`, aperte **espaço**: freia, mesmo com o W apertado.
7. Segurando o `W`, **clique fora da janela** (no terminal, por exemplo): o robô para. A SDL solta
   todas as teclas quando a janela perde o foco. É uma segurança de graça.

Para ver o que está sendo mandado, abra um terminal 4:

```bash
ros2 topic echo /cmd_vel
```

## Passo 8: fechar

Feche a janela no **X**, ou aperte `Ctrl+C` no terminal 3. Nos dois casos, ele manda o `0` antes de
sair.

**Pronto: parte 1 concluída.**

---

# Parte 2: o heading (field centric)

## O que você precisa saber antes

### Robot centric x field centric

Na parte 1, o `W` manda `linear.x`, que é "para a frente **do robô**". Isso se chama **robot
centric**. O problema aparece quando o robô gira:

```
   robô apontando para cima          robô virado para a esquerda (girou 90°)

          ▲  W = sobe                       W = vai para a ESQUERDA da tela
          │                                 ◄──
         [R]                                [R]
```

Quem está olhando de fora tem que ficar pensando "para onde o robô está virado?" antes de cada
tecla.

No **field centric** (o nome que a FTC usa), as teclas são **da arena**:

| Tecla | Robot centric (parte 1) | Field centric (parte 2) |
|---|---|---|
| `W` | para a frente **do robô** | sempre para a **frente da arena** |
| `A` | para a esquerda **do robô** | sempre para a **esquerda da arena** |
| `Q` / `E` | gira | gira (igual) |

O robô pode estar virado para qualquer lado: o `W` sempre leva ele para o mesmo lugar da arena.

### A IMU e o heading

A **IMU** é o sensor que mede o giro do robô (na Studica, é a navX, que fica dentro do VMX). O
simulador também tem uma. Ela publica no tópico `/imu`, com a mensagem `sensor_msgs/msg/Imu`.

Para onde o robô aponta (o **heading**) vem no campo `orientation`, num formato chamado
**quaternion** (4 números: `x`, `y`, `z`, `w`). Não precisa entender o quaternion. Para um robô que
anda no chão, o ângulo sai com esta conta:

```cpp
heading = 2 * std::atan2(msg.orientation.z, msg.orientation.w);   // em radianos
```

| Robô... | `heading` |
|---|---|
| como estava quando a IMU ligou | `0` |
| girou 90° para a esquerda (com o `Q`) | `+1.57` (90°) |
| girou 90° para a direita (com o `E`) | `-1.57` (-90°) |

### A conta: girar a direção

O programa faz duas coisas:

1. olha o `teclado1` e monta a direção **na arena**: `frente` (W/S) e `esquerda` (A/D);
2. **gira** essa direção pelo heading, para o ponto de vista do robô, e manda no `/cmd_vel`.

A conta do passo 2:

```cpp
cmd.linear.x =  frente * cos(h) + esquerda * sin(h);
cmd.linear.y = -frente * sin(h) + esquerda * cos(h);
```

Não precisa decorar. Confira com um exemplo: o robô girou 90° para a esquerda (`h` = 90°,
`cos` = 0, `sin` = 1) e você aperta `W` (`frente = 0.2`, `esquerda = 0`):

```
linear.x =  0.2 * 0 + 0 * 1 =  0
linear.y = -0.2 * 1 + 0 * 0 = -0.2     → anda para a DIREITA do robô
```

O robô está virado para a esquerda da arena, então a **direita dele** é a **frente da arena**. Certo!

| Robô virado | Você aperta `W` | O robô recebe | Na arena, ele vai para... |
|---|---|---|---|
| 0° | `frente = 0.2` | `x = 0.2` (frente dele) | frente ✅ |
| 90° esquerda | `frente = 0.2` | `y = -0.2` (direita dele) | frente ✅ |
| 180° (de costas) | `frente = 0.2` | `x = -0.2` (trás dele) | frente ✅ |

### A tecla R: "esta é a frente"

A IMU começa em `0` quando o simulador liga (ou, no robô de verdade, quando o VMX liga). Então a
"frente da arena" é **para onde o robô apontava naquele momento**.

Para escolher outra frente, a tecla `R` guarda o heading atual em `heading_zero`. A conta passa a
usar `heading - heading_zero`, ou seja, "quanto o robô girou **desde que você apertou o R**". Na
FTC, isso é o botão de "reset do IMU".

Também serve para corrigir a **deriva**: a IMU mede o giro somando pedacinhos, e um errinho vai se
acumulando com o tempo. O simulador imita isso, com cerca de 1° por minuto. Se o `W` começar a sair
meio torto, aponte o robô para a frente e aperte `R`.

### `spin_some`: receber a IMU sem travar

Para o `chegou_imu` rodar quando chega mensagem, o ROS precisa de um `spin`. Mas o `rclcpp::spin`
trava o programa ali dentro para sempre, e o nosso `while` nunca rodaria.

O `rclcpp::spin_some(no)` faz só um pouquinho: entrega as mensagens que **já chegaram** e volta na
hora. Chamando ele uma vez em cada volta do `while`, o heading fica sempre atualizado.

---

## Passo 9: mudar o arquivo

Abra o mesmo `teclado_wasd.cpp`. As partes novas estão marcadas com `// NOVO`:

```cpp
#include <SDL2/SDL.h>
#include <cmath>  // NOVO: atan2, cos, sin

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"  // NOVO

const double VELOCIDADE = 0.2;  // m/s, teclas de andar
const double GIRO = 0.5;        // rad/s, teclas de girar

// Igual o gamepad1 da FTC: cada tecla é true enquanto está apertada
struct Teclado {
    bool w, a, s, d, q, e, espaco, r;  // NOVO: r
};

Teclado teclado1;

double heading = 0;       // NOVO: para onde o robô aponta, segundo a IMU (rad)
double heading_zero = 0;  // NOVO: o heading que conta como "frente da arena"

// Lê o teclado e preenche o teclado1. Chame uma vez em cada volta do while
void atualizar_teclado() {
    const Uint8 * t = SDL_GetKeyboardState(NULL);  // 1 = apertada, 0 = solta
    teclado1.w = t[SDL_SCANCODE_W];
    teclado1.a = t[SDL_SCANCODE_A];
    teclado1.s = t[SDL_SCANCODE_S];
    teclado1.d = t[SDL_SCANCODE_D];
    teclado1.q = t[SDL_SCANCODE_Q];
    teclado1.e = t[SDL_SCANCODE_E];
    teclado1.espaco = t[SDL_SCANCODE_SPACE];
    teclado1.r = t[SDL_SCANCODE_R];  // NOVO
}

// NOVO: roda toda vez que chega mensagem no /imu
void chegou_imu(const sensor_msgs::msg::Imu & msg) {
    heading = 2 * std::atan2(msg.orientation.z, msg.orientation.w);
}

int main(int argc, char ** argv) {
    rclcpp::init(argc, argv, rclcpp::InitOptions(), rclcpp::SignalHandlerOptions::None);
    auto no = rclcpp::Node::make_shared("teclado_wasd");
    auto pub = no->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
    auto sub = no->create_subscription<sensor_msgs::msg::Imu>("/imu", 10, chegou_imu);  // NOVO

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window * janela = SDL_CreateWindow("Teclado do robo",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 300, 200, 0);

    printf("Clique na janela. W/S/A/D: andar na arena  Q/E: girar  Espaco: freio  R: esta e a frente\n");
    printf("Para sair: feche a janela ou Ctrl+C aqui\n");

    bool rodando = true;
    while (rodando) {
        SDL_Event evento;
        while (SDL_PollEvent(&evento)) {
            if (evento.type == SDL_QUIT) rodando = false;
        }

        rclcpp::spin_some(no);  // NOVO: deixa o chegou_imu rodar, se chegou mensagem
        atualizar_teclado();

        if (teclado1.r) heading_zero = heading;  // NOVO: para onde aponta agora vira a frente

        // NOVO: 1. para onde ir, NA ARENA
        double frente = 0, esquerda = 0;
        if (teclado1.w) frente += VELOCIDADE;
        if (teclado1.s) frente -= VELOCIDADE;
        if (teclado1.a) esquerda += VELOCIDADE;
        if (teclado1.d) esquerda -= VELOCIDADE;

        // NOVO: 2. gira essa direção para o ponto de vista do robô
        double h = heading - heading_zero;  // quanto o robô girou desde a "frente"
        geometry_msgs::msg::Twist cmd;
        cmd.linear.x = frente * std::cos(h) + esquerda * std::sin(h);
        cmd.linear.y = -frente * std::sin(h) + esquerda * std::cos(h);

        if (teclado1.q) cmd.angular.z += GIRO;
        if (teclado1.e) cmd.angular.z -= GIRO;
        if (teclado1.espaco) cmd = geometry_msgs::msg::Twist();  // freio: tudo 0

        pub->publish(cmd);
        SDL_Delay(20);
    }

    pub->publish(geometry_msgs::msg::Twist());
    SDL_DestroyWindow(janela);
    SDL_Quit();
    rclcpp::shutdown();
    return 0;
}
```

O que mudou em relação à parte 1:

| Parte | O que faz |
|---|---|
| `r` na `struct` e no `atualizar_teclado` | A tecla nova, igual às outras |
| `double heading`, `double heading_zero` | Globais, para o `chegou_imu` e o `main` enxergarem as duas |
| `chegou_imu` | Igual ao `chegou_cmd_vel` da lição 5, só que para o `/imu`. Tira o ângulo do quaternion |
| `create_subscription<...Imu>("/imu", ...)` | Liga o `chegou_imu` ao tópico `/imu` |
| `rclcpp::spin_some(no)` | Entrega as mensagens que já chegaram e volta na hora (veja lá em cima) |
| `if (teclado1.r) heading_zero = heading;` | `R` = "para onde o robô aponta agora é a frente" |
| `frente` e `esquerda` | A direção **na arena**. Antes as teclas iam direto no `cmd`, agora vão aqui primeiro |
| `double h = heading - heading_zero` | Quanto o robô girou desde a "frente" |
| As duas linhas com `cos` e `sin` | Giram a direção da arena para o ponto de vista do robô |
| `Q`, `E` e espaço | Iguais à parte 1: girar e frear não dependem do heading |

## Passo 10: avisar o CMake do `sensor_msgs`

No `CMakeLists.txt`, acrescente `sensor_msgs` na linha do `ament_target_dependencies` do
`teclado_wasd`:

```cmake
ament_target_dependencies(teclado_wasd rclcpp geometry_msgs sensor_msgs)
```

O `find_package(sensor_msgs REQUIRED)` e o `<depend>sensor_msgs</depend>` já estão no projeto desde
o começo.

## Passo 11: compilar e ligar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
ros2 run meu_robo teclado_wasd
```

O simulador e o `receber_cmd_vel` continuam rodando nos terminais 1 e 2.

## Passo 12: dirigir pela arena

Clique na janela.

1. Segure `W`: o robô sobe no RViz (para onde ele apontava quando o simulador ligou).
2. Segure `Q` até ele ficar virado para a **esquerda** (90°). Solte.
3. Segure `W` de novo: ele continua **subindo**, andando de lado. Na parte 1, ele iria para a
   esquerda.
4. Segure `A`: ele vai para a **esquerda da arena**, que agora é a frente dele.
5. Segure `W` **e** `Q` juntos: ele sobe **girando**, sem sair da linha. Isso é difícil de fazer
   sem field centric.
6. Com o robô virado para a esquerda, aperte `R`. Agora segure `W`: ele vai para a **esquerda**,
   porque você disse que a frente é para onde ele aponta.

Para ver o heading ao vivo, abra um terminal 4:

```bash
ros2 topic echo /imu --field orientation
```

Feche como antes: no X da janela, ou `Ctrl+C` no terminal 3.

**Pronto: lição concluída.**

---

## O limite desta lição

- **Precisa de tela.** A janela só abre onde tem monitor. No seu computador (WSL) funciona. No robô
  de verdade, sem monitor, você roda este node **no computador** e o resto no robô: o `/cmd_vel`
  viaja pela rede (mesmo `ROS_DOMAIN_ID` nos dois).
- **Tecla é tudo ou nada.** Apertada é `0.2`, solta é `0`. Não tem "meio apertado", como no
  analógico de um controle.
- **Sem IMU, ele vira robot centric.** Se o `/imu` não estiver publicando, o `heading` fica `0` para
  sempre, e o programa funciona igual à parte 1. Confira com `ros2 topic hz /imu`.
- **A deriva vai acumulando.** O `R` corrige, mas só se você apontar o robô para a frente antes.
- **A frente é a do começo, não a sua.** Se você estiver olhando a arena por outro lado, gire o
  robô para onde você quer que seja a frente e aperte `R`.

---

## Para experimentar

- **Turbo:** segurando `Shift`, andar com o dobro da velocidade. Dica: põe um `shift` na `struct`
  (`SDL_SCANCODE_LSHIFT`), cria `double v = VELOCIDADE;`, faz `if (teclado1.shift) v = 2 * VELOCIDADE;`
  e usa `v` no lugar de `VELOCIDADE` nas teclas de andar. Com velocidade alta, aparece o
  `Rápido demais` do `receber_cmd_vel`, e isso é normal.
- **"Acabou de apertar", igual o `wasPressed` da FTC:** às vezes você quer fazer algo **uma vez só**
  quando a tecla desce, e não enquanto ela está apertada. Guarde o valor da volta anterior:
  `bool f_antes = false;` fora do `while`, e dentro:
  `if (teclado1.f && !f_antes) { ... }` e, no fim da volta, `f_antes = teclado1.f;`.
- **Ligar e desligar o field centric com o `F`:** use o "acabou de apertar" acima para trocar uma
  variável `bool arena = true;` (`arena = !arena;`). Quando `arena` for `false`, faça `h = 0;` logo
  depois de calcular o `h`: com `h = 0`, o `cos` dá `1` e o `sin` dá `0`, e a conta vira robot
  centric.
- **Mais rápido ou mais devagar:** troque o `SDL_Delay(20)` por `SDL_Delay(100)` (10 vezes por
  segundo) e sinta o robô responder um pouco mais tarde. Volte para `20`.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `SDL2/SDL.h: No such file or directory` | Falta a biblioteca: `sudo apt install libsdl2-dev` |
| `Could not find a package configuration file provided by "SDL2"` | Mesma coisa: `sudo apt install libsdl2-dev` |
| `undefined reference to SDL_Init` (e outros `SDL_...`) | Faltou o `target_link_libraries(teclado_wasd SDL2::SDL2)` no `CMakeLists.txt` |
| `'SignalHandlerOptions' is not a member of 'rclcpp'` | Confira se escreveu igual: `rclcpp::SignalHandlerOptions::None` |
| `'atan2' is not a member of 'std'` | Faltou o `#include <cmath>` no topo |
| `sensor_msgs/msg/imu.hpp: No such file or directory` | Faltou o `sensor_msgs` no `ament_target_dependencies(teclado_wasd ...)` |
| A janela não abre | Rode `echo $DISPLAY`. Se sair vazio, o WSL está sem tela: atualize o WSL (`wsl --update` no PowerShell do Windows) |
| A janela abre, mas as teclas não fazem nada | Clique **dentro** da janela antes. As teclas vão para a janela selecionada |
| O robô não anda, mas o `ros2 topic echo /cmd_vel` mostra os valores | O `receber_cmd_vel` tem que estar rodando no terminal 2 |
| O robô vai e volta, meio louco | Tem outro node mandando no `/cmd_vel` (o teleop, por exemplo). Confira com `ros2 topic info /cmd_vel`: tem que ser `Publisher count: 1` |
| Depois do `Ctrl+C`, o robô continua andando | Faltou o `rclcpp::SignalHandlerOptions::None` no `init`. Para parar agora: `ros2 topic pub --once /cmd_vel geometry_msgs/msg/Twist "{}"` |
| Parte 2: funciona, mas igual à parte 1 (o W segue o robô) | O heading não está chegando. Faltou o `spin_some`, ou o `/imu` está parado (`ros2 topic hz /imu`) |
| Parte 2: o `W` vai para o lado contrário quando o robô gira | Um sinal trocado nas linhas do `cos` e `sin`. O `-` vai só na frente do `frente * std::sin(h)` |
| Parte 2: o `W` vai meio torto | Deriva da IMU: aponte o robô para a frente e aperte `R` |
| O robô bateu e ficou preso | `ros2 service call /sim/reset std_srvs/srv/Trigger` (e, na parte 2, depois `R`) |
