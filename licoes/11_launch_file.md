# Lição 11: um comando só para ligar tudo (launch file)

**Objetivo:** criar o **seu** launch file, o `robo.launch.py`. Com **um comando** ele abre o
simulador, o `receber_cmd_vel`, a `odometria` e o `teclado_wasd`, já com o `robo.yaml`. Um
`Ctrl+C` fecha tudo.

**Antes de começar:** a [lição 10](10_parametros.md) precisa estar feita: os programas leem as
medidas do `robo.yaml`.

---

## O que você precisa saber antes

### O problema: 4 terminais toda vez

Na lição 10, para dirigir o robô você abriu 4 terminais e digitou comandos compridos:

```bash
ros2 launch studica_sim sim.launch.py
ros2 run meu_robo receber_cmd_vel --ros-args --params-file ~/studica_ws/src/meu_robo/config/robo.yaml
ros2 run meu_robo odometria --ros-args --params-file ~/studica_ws/src/meu_robo/config/robo.yaml
ros2 run meu_robo teclado_wasd
```

Toda vez. E se esquecer o `--params-file` em um deles, ele fecha com erro.

### A solução: uma lista de programas num arquivo

Um **launch file** é um arquivo com a **lista dos programas** que você quer ligar, e com que
opções. Você roda ele com `ros2 launch`, e ele faz o trabalho dos 4 terminais.

Ele é escrito em **Python**, não em C++. Mas não se assuste: você não vai programar nada em Python,
só preencher uma lista. Não precisa compilar.

### Você já usa launch files

O `ros2 launch studica_sim sim.launch.py` que você roda desde a lição 1 **é** um launch file. E
ele não liga os programas sozinho: ele **chama outros launch files**. A estrutura do projeto é
assim:

```
sim.launch.py            (pacote studica_sim)
├── studica_launch.py    (pacote studica_control)
│   └── manual_composition   ← o VMX simulado: motores, encoders, sensores e a física
└── view.launch.py       (pacote studica_sim)
    ├── robot_state_publisher  ← o desenho do robô (URDF) para o RViz
    └── rviz2                  ← a janela 3D
```

| Arquivo | O que liga | Para que serve separado |
|---|---|---|
| `studica_launch.py` | o `manual_composition` | É **o mesmo nome** do launch do robô real. No robô, você roda ele e pronto |
| `view.launch.py` | o `robot_state_publisher` e o `rviz2` | Só a parte de **ver** o robô. Dá para usar com o robô real também |
| `sim.launch.py` | os dois de cima | Junta tudo para você não precisar de 2 terminais |

O seu launch file vai fazer a mesma coisa: **chamar o `sim.launch.py`** e, junto, ligar os seus
três programas. Fica assim:

```
robo.launch.py           (pacote meu_robo, o SEU)
├── sim.launch.py        ← tudo aquilo de cima
├── receber_cmd_vel      ← com o robo.yaml
├── odometria            ← com o robo.yaml
└── teclado_wasd
```

### Onde os launch files ficam

Cada pacote guarda os launch files numa pasta `launch`. Mas o `ros2 launch` **não procura na
pasta `src`**: ele procura na pasta **`install`**, onde o `colcon build` copia as coisas.

```
src/meu_robo/launch/robo.launch.py
        │
        │  colcon build (copia)
        ▼
install/meu_robo/share/meu_robo/launch/robo.launch.py   ← aqui que o ros2 launch acha
```

Com o `robo.yaml` é igual: o launch file vai ler a **cópia** dele que fica em `install`. Por isso
você vai precisar dizer no `CMakeLists.txt` "copie as pastas `launch` e `config`" (Passo 2).

---

## Passo 1: criar o `robo.launch.py`

```bash
mkdir -p ~/studica_ws/src/meu_robo/launch
code ~/studica_ws/src/meu_robo/launch/robo.launch.py
```

Cole isto e salve:

```python
# Liga o simulador e os meus programas, com um comando só:
#   ros2 launch meu_robo robo.launch.py
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node


def generate_launch_description():
    # As pastas "share" dos pacotes, dentro do install/
    meu_robo = get_package_share_directory('meu_robo')
    studica_sim = get_package_share_directory('studica_sim')

    # O robo.yaml (a cópia que o colcon build pôs no install/)
    medidas = os.path.join(meu_robo, 'config', 'robo.yaml')

    # O simulador: igual a rodar "ros2 launch studica_sim sim.launch.py"
    simulador = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(studica_sim, 'launch', 'sim.launch.py'))
    )

    # Os meus programas: igual a "ros2 run meu_robo ..."
    receber_cmd_vel = Node(
        package='meu_robo',
        executable='receber_cmd_vel',
        parameters=[medidas],
        output='screen',
    )

    odometria = Node(
        package='meu_robo',
        executable='odometria',
        parameters=[medidas],
        output='screen',
    )

    teclado = Node(
        package='meu_robo',
        executable='teclado_wasd',
        output='screen',
    )

    # A lista de tudo que vai ser ligado
    return LaunchDescription([simulador, receber_cmd_vel, odometria, teclado])
```

### O que cada parte quer dizer

| Parte | O que faz | No terminal, era |
|---|---|---|
| `import ...` / `from ... import ...` | Igual ao `#include` do C++: traz as peças que o arquivo usa | — |
| `def generate_launch_description():` | A "função `main`" do launch file. O `ros2 launch` chama ela | — |
| `get_package_share_directory('meu_robo')` | Devolve a pasta `install/meu_robo/share/meu_robo` | — |
| `os.path.join(a, 'config', 'robo.yaml')` | Junta pedaços de um caminho com `/` no meio | `.../config/robo.yaml` |
| `IncludeLaunchDescription(...)` | "Rode **este outro launch file** também" | `ros2 launch studica_sim sim.launch.py` |
| `Node(package=..., executable=...)` | "Ligue **este programa**" | `ros2 run meu_robo receber_cmd_vel` |
| `parameters=[medidas]` | "Dê o `robo.yaml` para ele" | `--ros-args --params-file .../robo.yaml` |
| `output='screen'` | Mostra os `RCLCPP_INFO` do programa no terminal | — |
| `return LaunchDescription([...])` | A lista final. **Só liga o que estiver aqui dentro** | — |

**Três detalhes do Python:**

- **A indentação importa.** Tudo que está dentro da `def` tem 4 espaços a mais no começo da linha.
  É assim que o Python sabe o que está dentro da função (no C++ eram as `{ }`). Use espaços, nunca
  `Tab`.
- **Não tem `;`** no fim das linhas.
- **Texto vai entre aspas**: `'meu_robo'`. Simples ou duplas, tanto faz.

Repare que o `teclado` não tem `parameters`: ele não usa nenhuma medida do robô.

## Passo 2: mandar o `colcon build` copiar as pastas

```bash
code ~/studica_ws/src/meu_robo/CMakeLists.txt
```

Coloque esta linha **antes** do `if(BUILD_TESTING)`, depois do último `install(TARGETS ...)`:

```cmake
install(DIRECTORY launch config DESTINATION share/${PROJECT_NAME})
```

| Pedaço | O que quer dizer |
|---|---|
| `install(DIRECTORY launch config ...)` | "Copie as pastas `launch` e `config` inteiras" |
| `DESTINATION share/${PROJECT_NAME}` | "...para `install/meu_robo/share/meu_robo`" (`${PROJECT_NAME}` vira `meu_robo`) |

É o mesmo que o `studica_sim` faz no
[CMakeLists.txt dele](../src/studica_sim/CMakeLists.txt): `install(DIRECTORY launch rviz urdf ...)`.

## Passo 3: avisar o `package.xml`

```bash
code ~/studica_ws/src/meu_robo/package.xml
```

Coloque estas linhas junto dos outros `<depend>`:

```xml
  <exec_depend>launch_ros</exec_depend>
  <exec_depend>studica_sim</exec_depend>
```

`exec_depend` quer dizer "preciso disso para **rodar**, não para compilar". O seu launch file usa o
`launch_ros` (o `Node`) e chama o launch do `studica_sim`. No seu PC tudo já está instalado, então
nada muda hoje, mas o pacote fica dizendo do que ele precisa.

## Passo 4: compilar

```bash
cd ~/studica_ws
colcon build --packages-select meu_robo
source install/setup.bash
```

Espere aparecer `Summary: 1 package finished`.

Confira se as cópias foram parar no lugar certo:

```bash
ls ~/studica_ws/install/meu_robo/share/meu_robo/launch ~/studica_ws/install/meu_robo/share/meu_robo/config
```

Tem que aparecer o `robo.launch.py` e o `robo.yaml`.

## Passo 5: rodar

Feche tudo que estiver aberto das lições anteriores. Num terminal só:

```bash
ros2 launch meu_robo robo.launch.py
```

Abrem o **RViz** e a **janela do teclado**, e no terminal aparecem as mensagens de todos os
programas juntas. Cada linha começa com o nome de quem escreveu:

```
[receber_cmd_vel-2] [INFO] [receber_cmd_vel]: Medidas: raio = 0.050 m, L = 0.180 m, rpm max = 120.0
[receber_cmd_vel-2] [INFO] [receber_cmd_vel]: Esperando comandos no /cmd_vel...
[odometria-3] [INFO] [odometria]: Encoders OK, calculando a odometria...
```

Clique na janela do teclado e dirija com o W A S D. O robô tem que andar **igualzinho** à lição
10.

Repare que você **não chamou o `/sim/reset`**: o simulador acabou de ligar, então o robô já está
na posição de partida, a mesma que a odometria supõe.

Para desligar: `Ctrl+C` no terminal. **Todos** os programas fecham juntos.

## Passo 6: conferir de fora

Com o launch rodando, abra um **segundo terminal** (com o `source`) e veja quem está ligado:

```bash
ros2 node list
```

Tem que aparecer os seus três (`/receber_cmd_vel`, `/odometria`, e o do teclado) e os do
simulador (`/robot_state_publisher`, `/rviz2`...). Os mesmos que apareciam com 4 terminais.

**Pronto: lição concluída.** De 4 terminais e 4 comandos para 1 de cada.

---

## O limite desta lição

- **Mudou o `robo.yaml`? Rode o `colcon build`.** O launch file lê a **cópia** que fica no
  `install`. Se você mudar o arquivo da pasta `src` e não rodar o `colcon build`, a cópia continua
  velha. A boa notícia: o `colcon build` só copia o arquivo, ele **não compila** o C++ de novo, então
  é rápido.
- **O mesmo vale para o `robo.launch.py`.** Mudou ele, rode o `colcon build`.
- **O `cinematica` ficou de fora.** Ele também manda nos motores, então não pode rodar junto com o
  teclado. Veja o "Para experimentar".
- **Um programa que cai não volta sozinho.** Se a odometria der erro e fechar, o resto continua
  ligado. Olhe o terminal: o launch avisa `process has died`.

---

## Para experimentar

- **Sem o RViz.** O `sim.launch.py` tem uma opção `rviz`. Como o seu launch chama ele, a opção
  passa direto:

  ```bash
  ros2 launch meu_robo robo.launch.py rviz:=false
  ```

  Para ver todas as opções que dá para passar:

  ```bash
  ros2 launch meu_robo robo.launch.py --show-args
  ```

- **Um launch para o passeio.** Crie um segundo arquivo, `passeio.launch.py`, igual ao primeiro,
  mas com o `cinematica` (com `parameters=[medidas]`) no lugar do `receber_cmd_vel`, da `odometria`
  e do `teclado`. Rode o `colcon build` e depois `ros2 launch meu_robo passeio.launch.py`. O robô
  tem que fazer o passeio da lição 4 sozinho, logo que o simulador liga.

- **Esqueça um programa.** Tire o `odometria` da lista do `return LaunchDescription([...])`, rode o
  `colcon build` e o launch. O `/odom` sumiu (`ros2 topic list`)? É isso: criar o `Node` não basta,
  ele tem que estar **na lista**.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `Package 'meu_robo' not found` | Faltou o `source install/setup.bash` neste terminal |
| `file 'robo.launch.py' was not found in the share directory of package 'meu_robo'` | O `colcon build` não copiou a pasta `launch`. Confira a linha `install(DIRECTORY launch config ...)` do Passo 2, rode o `colcon build` de novo e o `ls` do Passo 4 |
| Erro falando de `robo.yaml` (não achou o arquivo) | Faltou o `config` no `install(DIRECTORY launch config ...)`, ou o nome/pasta do `.yaml` está diferente do `os.path.join(meu_robo, 'config', 'robo.yaml')` |
| `IndentationError` | Os espaços no começo das linhas do `.py` estão errados. Tudo dentro da `def` tem 4 espaços. Nada de `Tab` |
| `SyntaxError` | Falta uma `(`, `)`, `,` ou aspas. O erro diz o número da linha: olhe ela e a de cima |
| `NameError: name 'Node' is not defined` | Faltou (ou está escrita errada) a linha `from launch_ros.actions import Node` lá em cima |
| `Statically typed parameter 'raio_roda' must be initialized.` | Faltou o `parameters=[medidas]` no `Node` desse programa |
| Os programas ligam, mas não aparece nenhuma mensagem deles | Faltou o `output='screen'` no `Node` |
| O W A S D não faz nada | Clique na janela do teclado: ela precisa estar em foco, igual à lição 7 |
| Mudei o `robo.yaml` e nada mudou | O launch lê a cópia do `install`. Rode o `colcon build` e o launch de novo |
