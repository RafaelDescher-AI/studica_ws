# Studica ROS2 no PC (simulador): instalação e uso

Este workspace segue o tutorial oficial da Studica
([learn.studica.com › WorldSkills AMR › ROS2](https://learn.studica.com/docs/ws/ros2/intro)
e o [README do repositório](README_STUDICA.md), que tem o mesmo conteúdo), na mesma
ordem: **Instalação → Configuração → Compilação → Execução → Exemplos → Integração**.

A única diferença: no PC não existe VMX. No lugar do driver, o executável
`manual_composition` do pacote `studica_control` é um **simulador**. Os nomes dos pacotes,
executáveis, launch files, tópicos, serviços e o formato do `params.yaml` são os oficiais.
Por isso os comandos do tutorial funcionam aqui, e o que você escrever aqui funciona no robô.

Cada passo abaixo diz o que o tutorial oficial manda e, quando o PC é diferente, o que muda.

```
~/studica_ws/
├── INSTALACAO.md              este arquivo
├── SIMULADOR.md               o robô simulado: geometria, imperfeições, desafios
├── README_STUDICA.md          README oficial da Studica (cópia, sem mudança)
└── src/
    ├── studica_control/       VERSÃO DE PC do pacote oficial
    │   ├── msg/ srv/                       oficiais, sem mudança
    │   ├── src/components/examples/        os 26 exemplos oficiais, sem mudança
    │   ├── config/params_template.yaml     oficial, sem mudança
    │   ├── config/params.yaml              feito pelo Quick Start oficial (passo 3)
    │   ├── config/sim.yaml                 SÓ PC: arena e medidas do robô simulado
    │   ├── launch/studica_launch.py        mesmo nome e argumentos, sem sudo
    │   └── src/manual_composition.cpp      SÓ PC: o simulador no lugar do driver
    └── studica_sim/           SÓ PC: modelo URDF do robô omni e RViz
```

---

## 1. Pré-requisitos

| Tutorial oficial (robô) | No PC |
|---|---|
| VMX com a imagem oficial (Ubuntu 22.04 + VMX HAL) | Windows + WSL 2 com Ubuntu 22.04. Não precisa de VMX HAL |
| ROS 2 Humble | ROS 2 Humble (igual) |
| `drivers/` da Studica (`make && sudo make install`) | **Não se aplica** (só existe para o hardware) |

### 1.1 Ubuntu 22.04 no WSL (só em PC novo)

No PowerShell do Windows, como administrador:

```powershell
wsl --install -d Ubuntu-22.04
```

### 1.2 ROS 2 Humble (só se ainda não tiver)

```bash
sudo apt update && sudo apt install -y software-properties-common curl
sudo add-apt-repository -y universe
export ROS_APT_SOURCE_VERSION=$(curl -s https://api.github.com/repos/ros-infrastructure/ros-apt-source/releases/latest | grep -F "tag_name" | awk -F\" '{print $4}')
curl -L -o /tmp/ros2-apt-source.deb "https://github.com/ros-infrastructure/ros-apt-source/releases/download/${ROS_APT_SOURCE_VERSION}/ros2-apt-source_${ROS_APT_SOURCE_VERSION}.$(. /etc/os-release && echo $VERSION_CODENAME)_all.deb"
sudo dpkg -i /tmp/ros2-apt-source.deb
sudo apt update && sudo apt upgrade -y
sudo apt install -y ros-humble-desktop ros-dev-tools
```

### 1.3 Dependências ROS 2 (lista oficial + o que o simulador usa)

A lista oficial é a primeira linha. A segunda é só do simulador e do RViz:

```bash
sudo apt update
sudo apt install -y ros-humble-rclcpp ros-humble-rclcpp-components ros-humble-sensor-msgs \
  ros-humble-geometry-msgs ros-humble-std-msgs ros-humble-rmw-cyclonedds-cpp ros-humble-joy
sudo apt install -y ros-humble-xacro ros-humble-robot-state-publisher ros-humble-rviz2 \
  ros-humble-nav-msgs ros-humble-visualization-msgs ros-humble-tf2-ros ros-humble-std-srvs
```

**Por que CycloneDDS:** no robô o driver roda como root, e o DDS padrão (Fast-DDS) usa
memória compartilhada que um usuário comum não consegue ler. Por isso a Studica exige
CycloneDDS. No PC ninguém roda como root, mas use o mesmo DDS para que PC e robô
conversem do mesmo jeito.

## 2. Instalação (o workspace)

| Tutorial oficial | No PC |
|---|---|
| `git clone https://github.com/Studica-Robotics/ROS2.git ~/studica_ws` | Este `~/studica_ws` já está pronto. O `studica_control` dele é a versão de PC, então **não clone o oficial por cima** |

Para levar para outro PC, empacote sem as pastas da compilação e desempacote em `~`:

```bash
cd ~ && tar --exclude=studica_ws/build --exclude=studica_ws/install --exclude=studica_ws/log -czf studica_ws.tgz studica_ws
# no outro PC:
cd ~ && tar -xzf studica_ws.tgz
```

## 3. Configuração (`params.yaml`)

Igual ao oficial. A configuração toda fica em:

```
src/studica_control/config/params.yaml
```

Só os componentes com `enabled: true` são iniciados. O `params.yaml` daqui já foi criado
pelo "Quick Start" oficial:

```bash
cp src/studica_control/config/params_template.yaml src/studica_control/config/params.yaml
```

Depois disso, foi colocado `enabled: true` em `titan`, `imu`, `ultrasonic` e `sharp`, com os nomes do template
(`titan0`, `imu`, `ultrasonic`, `sharp`). Por isso os tópicos são os mesmos dos exemplos oficiais.

O simulador simula **titan, imu, ultrasonic e sharp**. Os outros (servo, cobra, dio, encoder,
parsec, colore, light_tower, duty_cycle, gamepad) podem ficar no arquivo. Se algum deles
estiver `enabled: true`, o simulador avisa que não o simula e segue.

Para ter mais sensores, faça como no tutorial: acrescente o nome na lista `sensors` e um
bloco com esse nome. No PC, acrescente também a posição dele em `sim.mount` no `sim.yaml`.

**Só no PC:** `src/studica_control/config/sim.yaml` guarda o que não existe no robô:
o tamanho da arena, as medidas do robô e as imperfeições. Veja o [SIMULADOR.md](SIMULADOR.md).

## 4. Compilação

### 4.1 Ambiente do terminal (uma vez)

O comando oficial acrescenta ao `~/.bashrc` o ROS, o workspace e o CycloneDDS:

```bash
echo -e '\nsource /opt/ros/humble/setup.bash\n[ -f ~/studica_ws/install/setup.bash ] && source ~/studica_ws/install/setup.bash\nexport RMW_IMPLEMENTATION=rmw_cyclonedds_cpp' >> ~/.bashrc
source ~/.bashrc
```

**Antes disso, neste PC:** abra o `~/.bashrc` (`code ~/.bashrc`) e apague ou comente
(`#` no começo) a linha `source ~/learn_ws/install/setup.bash`. O `learn_ws` tem uma cópia
antiga do `studica_control`. Com os dois workspaces carregados, o ROS vê dois pacotes com o
mesmo nome, e o `colcon build` avisa: `studica_control ... overriding a package in underlay`.
Use **um workspace por vez**.

Também no `~/.bashrc`: `export ROS_LOCALHOST_ONLY=1` faz o ROS só conversar dentro deste PC.
Para o simulador está certo. Para falar com o robô real pela rede, essa linha precisa sair.

### 4.2 Compilar

| Tutorial oficial | No PC |
|---|---|
| `colcon build --packages-select studica_control` | `colcon build` (compila também o `studica_sim`, do RViz) |

```bash
cd ~/studica_ws
colcon build
source ~/.bashrc
```

Esperado: `Summary: 2 packages finished`, sem `Failed` e sem `stderr output`.
A primeira vez demora alguns minutos, porque compila os 13 exemplos C++.

O `source ~/.bashrc` depois da primeira compilação é o mesmo do tutorial: é quando o
`install/setup.bash` passa a existir.

### 4.3 Permissões de hardware

| Tutorial oficial | No PC |
|---|---|
| `./scripts/setup_permissions.sh` (sudo, pigpio, i2c) | **Não se aplica.** No PC nada roda como root |

## 5. Execução

### 5.1 Iniciar o "driver"

Igual ao oficial:

```bash
ros2 launch studica_control studica_launch.py
ros2 launch studica_control studica_launch.py params_file:=/caminho/do/seu/params.yaml
```

No PC, isso inicia o simulador sem janela. Para **ver** o robô, em outro terminal:

```bash
ros2 launch studica_sim view.launch.py
```

Ou tudo em um comando só:

```bash
ros2 launch studica_sim sim.launch.py                 # simulador + RViz
ros2 launch studica_sim sim.launch.py rviz:=false
ros2 launch studica_sim sim.launch.py truth_tf:=false # quando a sua odometria existir
```

Para parar: `Ctrl+C`.

### 5.2 Conferir os dados (comandos do tutorial)

```bash
ros2 node list               # /control_server /imu /sharp /titan0 /ultrasonic
ros2 topic list
ros2 topic echo /imu
ros2 topic echo /titan0/m_0/encoder
ros2 topic echo /titan0/m_0/rpm
ros2 topic echo /ultrasonic/range
ros2 topic echo /sharp/range
```

O tutorial usa `/drive/...` e `/front_sonar/...` porque lá o exemplo chama a Titan de `drive`
e o ultrassônico de `front_sonar`. Aqui os nomes são os do template (`titan0`, `ultrasonic`).
O nome no `params.yaml` define o nome do tópico.

Mexer um motor (a Titan repete o último comando para sempre, então pare depois):

```bash
ros2 topic pub -t 15 -r 10 /titan0/m_2/cmd std_msgs/msg/Float64 "{data: 0.5}"
ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: set_speed_all, initparams: {speed: 0.0}}"
```

### 5.3 Editar o `params.yaml`

O tutorial diz que, depois de editar só o `params.yaml`, basta relançar, sem recompilar.
Isso só vale quando o launch lê o arquivo da pasta `src/`. Por padrão, o `studica_launch.py`
lê a cópia instalada em `install/`, que só é atualizada pelo `colcon build` (conferi: é uma cópia, não um link).
Use uma destas três opções:

```bash
colcon build                     # atualiza a cópia instalada
# ou aponte direto para o arquivo editado:
ros2 launch studica_control studica_launch.py params_file:=$HOME/studica_ws/src/studica_control/config/params.yaml
# ou compile uma vez com links em vez de cópias, e aí relançar basta:
colcon build --symlink-install
```

## 6. Exemplos

Os 26 exemplos oficiais estão instalados, com os mesmos nomes:

```bash
ros2 run studica_control imu_example            # C++
ros2 run studica_control ultrasonic_example
ros2 run studica_control sharp_example
ros2 run studica_control titan_example
ros2 run studica_control imu_example.py         # Python
ros2 run studica_control titan_example.py
```

O que testei com o simulador:

| Exemplo | Resultado |
|---|---|
| `imu_example`, `imu_example.py` | funcionam |
| `ultrasonic_example`, `sharp_example` (C++) | funcionam |
| `titan_example.py` | funciona. Ele deixa os motores em modo PID, e depois disso o `/cmd` é ignorado até `set_pid_type` com `int_value: 0` ou até reiniciar |
| `titan_example` (C++) | cai com `Node has already been added to an executor`. É um bug do exemplo oficial (chama `spin_until_future_complete` dentro de um timer) e acontece no robô também |
| `ultrasonic_example.py`, `sharp_example.py` | não recebem nada. Escutam tópicos antigos (`ultrasonic_range`, `ir_range`). É um bug do exemplo oficial |
| servo, cobra, dio, encoder, dc_encoder, parsec, colore, light_tower, gamepad | ficam esperando, porque esses componentes não são simulados |

## 7. Integração no seu projeto

Igual ao oficial. O seu pacote vai em `~/studica_ws/src/` e depende do `studica_control`:

```xml
<!-- package.xml -->
<depend>studica_control</depend>
```

```cmake
# CMakeLists.txt
find_package(studica_control REQUIRED)
rosidl_get_typesupport_target(cpp_typesupport_target "studica_control" "rosidl_typesupport_cpp")
target_link_libraries(seu_no "${cpp_typesupport_target}")
ament_target_dependencies(seu_no studica_control rclcpp)
```

Se o seu pacote tiver um `params.yaml` próprio, o launch oficial é:

```python
Node(package='studica_control', executable='manual_composition',
     output='screen', parameters=[params_file])
```

No PC, esse mesmo launch inicia o simulador. Duas observações:

- **sim.yaml:** sem ele, o simulador usa as medidas padrão do robô, o mesmo conteúdo do `sim.yaml` original.
  Para usar o seu: `parameters=[params_file, sim_file]`.
- **sudo:** no robô o `manual_composition` precisa rodar como root. O `studica_launch.py` oficial
  usa `sudo -E` para isso, e o `Node(...)` do exemplo de integração não. No robô, confira se isso funciona.

---

## Problemas comuns

| Sintoma | Causa | Solução |
|---|---|---|
| `overriding a package in underlay` no `colcon build` | O `learn_ws` também está carregado no `.bashrc` | Passo 4.1: um workspace por vez |
| `Package 'studica_sim' not found` | Faltou o `source` ou a compilação | `colcon build` e `source ~/.bashrc` |
| `ros2` trava ou dá erro de RMW depois de mexer no `.bashrc` | `RMW_IMPLEMENTATION=rmw_cyclonedds_cpp` sem o pacote instalado | `sudo apt install ros-humble-rmw-cyclonedds-cpp` (passo 1.3) |
| Um terminal não vê os tópicos do outro | Terminais com DDS diferente (um com CycloneDDS, outro sem) | Todos os terminais com o mesmo `.bashrc` (abra terminais novos depois de editar) |
| RViz abre mas não aparece / fica preto | WSLg ("COPY MODE") | PowerShell: `wsl --shutdown` e abra o Ubuntu de novo; se continuar, `wsl --update` |
| Robô continua andando depois que o programa fechou | A Titan repete o último comando (igual à real) | `set_speed_all` com `speed: 0.0` (passo 5.2) |
| Mudei o `params.yaml` e nada mudou | O launch lê a cópia em `install/` | Passo 5.3 |
