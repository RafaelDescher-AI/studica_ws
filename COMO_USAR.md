# Como usar o simulador (sem programar)

Este guia ensina só a **usar**: ligar o simulador, ver o que ele publica, mandar comandos
pelo terminal e rodar programas. A programação você aprende pelo site da Studica.
Tudo o que você fizer aqui funciona igual no robô real.

---

## 1. O mínimo de ROS 2 para entender o resto

ROS 2 é um jeito de vários programas trocarem dados enquanto rodam. Cinco palavras bastam:

| Palavra | O que é | Exemplo neste robô |
|---|---|---|
| **Nó** (node) | Um programa rodando que faz parte do sistema | `/titan0` (controla os motores), `/ultrasonic` (lê o sensor) |
| **Tópico** (topic) | Um "canal" com nome, onde um nó publica dados continuamente e quem quiser escuta | `/ultrasonic/range` recebe a distância medida 20 vezes por segundo |
| **Mensagem** | O formato dos dados de um tópico | `/titan0/m_0/cmd` usa `std_msgs/msg/Float64`: um número só |
| **Serviço** (service) | Uma pergunta com resposta: você pede, o nó faz e responde uma vez | `/titan0/titan_cmd` com `reset_encoder` zera o encoder |
| **Launch** | Um arquivo que liga vários nós de uma vez, com a configuração certa | `studica_launch.py` liga todos os nós do robô |

O que isso significa na prática:
- **Seu programa nunca mexe no hardware direto.** Ele publica num tópico (ex.: velocidade
  do motor) e escuta tópicos (ex.: distância). Quem fala com o hardware são os nós da
  Studica. No PC, esses nós são o simulador. Por isso o mesmo programa roda nos dois.
- **Tópico serve para dados contínuos** (sensores, comandos de motor). **Serviço serve
  para ações pontuais** (zerar encoder, zerar o IMU).

E duas palavras sobre os arquivos:

| Palavra | O que é |
|---|---|
| **Workspace** | A pasta com os seus pacotes: `~/studica_ws`. O código fica em `src/` |
| **Pacote** (package) | Uma pasta dentro de `src/` com programas e configurações. Aqui: `studica_control` e `studica_sim` |

---

## 2. Preparar o PC (uma vez só)

Se já fez isso, pule para o passo 3.

**2.1 Instalar o CycloneDDS** (o sistema de comunicação que a Studica usa):

```bash
sudo apt install -y ros-humble-rmw-cyclonedds-cpp
```

**2.2 Arrumar o `~/.bashrc`.** É o arquivo que o terminal executa toda vez que abre.
Ele precisa "carregar" o ROS e o seu workspace, senão o terminal não conhece os comandos `ros2`.

```bash
code ~/.bashrc
```

Apague a linha `source ~/learn_ws/install/setup.bash` (ou coloque `#` no começo dela).
Salve, feche e rode o comando oficial da Studica:

```bash
echo -e '\nsource /opt/ros/humble/setup.bash\n[ -f ~/studica_ws/install/setup.bash ] && source ~/studica_ws/install/setup.bash\nexport RMW_IMPLEMENTATION=rmw_cyclonedds_cpp' >> ~/.bashrc
```

**2.3 Compilar** (transformar o código em programas que rodam):

```bash
cd ~/studica_ws
colcon build
source ~/.bashrc
```

Espere aparecer `Summary: 2 packages finished`. A primeira vez demora alguns minutos.

**Feche todos os terminais e abra novos.** Terminais abertos antes ainda estão com a configuração antiga.

---

## 3. Ligar o simulador

Você vai usar **vários terminais ao mesmo tempo**: um deixa o simulador ligado, os outros
você usa para olhar e mandar comandos. No VS Code: `Ctrl+'` abre um terminal, e o botão
`+` (ou `Ctrl+Shift+'`) abre outro.

**Terminal 1**, ligue o simulador e deixe rodando:

```bash
ros2 launch studica_sim sim.launch.py
```

Abre a janela do RViz:

| No RViz | O que é |
|---|---|
| Retângulo claro com bordas pretas | o campo de Mobile Robotics (2,46 m × 2,00 m), com 2 paredes internas brancas |
| Blocos azul, vermelho, amarelo e verde | objetos físicos: o robô bate neles e os sensores os enxergam |
| Linhas pretas e círculo cinza no chão | marcas pintadas (só visual). O círculo é a área de partida, onde o robô começa |
| Robô azul de rodas amarelas | o robô |
| Círculo verde | onde o robô **realmente** está (fica vermelho quando bate na parede) |
| Linha verde saindo do robô | o feixe do ultrassônico, até onde ele está medindo |
| Texto branco à direita | posição e leituras dos sensores |

Mexer na vista: roda do mouse = zoom, botão do meio arrastando = mover.

O terminal 1 fica mostrando mensagens do simulador. Não digite nele.
**Para desligar tudo: `Ctrl+C` no terminal 1.**

---

## 4. Olhar o que está acontecendo

**Terminal 2**. Cada comando abaixo é independente. Os que ficam rodando sem parar
você interrompe com `Ctrl+C`.

### Quem está rodando

```bash
ros2 node list
```

```
/control_server     o nó principal: leu o params.yaml e criou os outros
/imu                o IMU (giroscópio da VMX)
/robot_state_publisher   desenha o robô no RViz (só visual)
/sharp              sensor infravermelho do lado direito
/titan0             controlador dos motores
/ultrasonic         sensor ultrassônico da frente
/rviz               a janela do RViz
```

Também aparece um `/transform_listener_impl_...`, que é uma parte interna do RViz.

### Quais tópicos existem

```bash
ros2 topic list
```

### Ver os dados de um tópico

```bash
ros2 topic echo /ultrasonic/range
```

Aparece uma mensagem atrás da outra. O campo que importa é `range:` (distância em metros).
`.inf` significa "sem leitura válida" (nada dentro do alcance). `Ctrl+C` para parar.

Para ver uma mensagem só:

```bash
ros2 topic echo --once /ultrasonic/range
```

Experimente também:

```bash
ros2 topic echo /sharp/range             # infravermelho (alcance 0,10 a 0,80 m)
ros2 topic echo /imu                     # orientação, giro e aceleração
ros2 topic echo /titan0/m_0/encoder      # encoder do motor 0
ros2 topic echo /titan0/m_0/rpm          # rotação do motor 0
```

### Saber o formato de um tópico

```bash
ros2 topic info /ultrasonic/range        # tipo da mensagem e quem publica/escuta
ros2 interface show sensor_msgs/msg/Range    # todos os campos dessa mensagem
ros2 topic hz /ultrasonic/range          # quantas mensagens por segundo (deve dar ~20)
```

Você vai usar muito esses três quando for programar: para escrever um programa que
lê um tópico, você precisa saber o nome dele e o tipo da mensagem.

---

## 5. Mandar comandos

### Mexer um motor

O robô tem 3 motores: `m_0`, `m_1` e `m_2`. Cada um recebe um número entre -1.0 e 1.0
(a "potência", chamada de duty: 0.5 = metade, negativo = ao contrário).

```bash
ros2 topic pub -r 10 /titan0/m_0/cmd std_msgs/msg/Float64 "{data: 0.3}"
```

Lendo o comando: `pub` = publicar, `-r 10` = 10 vezes por segundo, depois vêm o tópico, o tipo
da mensagem e o conteúdo. Olhe o RViz: o robô se mexe. `Ctrl+C` para de publicar.

**Atenção: o robô continua andando depois do `Ctrl+C`.** A Titan repete o último comando
recebido para sempre. No robô real é igual, e por isso todo programa precisa mandar 0 antes de sair.
Para parar todos os motores:

```bash
ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: set_speed_all, initparams: {speed: 0.0}}"
```

Guarde esse comando: ele é o "freio de emergência" pelo terminal.

Tente: mande 0.3 em cada motor, um de cada vez, e veja para que lado cada roda empurra o robô.
Depois, que combinação dos três faz o robô ir para a frente? Isso é o começo da cinemática.

### Serviços: ações pontuais

```bash
ros2 service list                        # serviços disponíveis
```

```bash
# ler a contagem do encoder do motor 0
ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: get_encoder_count, initparams: {n_encoder: 0}}"

# zerar o encoder do motor 0
ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: reset_encoder, initparams: {n_encoder: 0}}"

# zerar o ângulo (yaw) do IMU
ros2 service call /imu/get_imu_data studica_control/srv/SetData "{params: zero_yaw}"
```

A resposta aparece no fim: `success=True, message='...'`.

---

## 6. Comandos que só existem no simulador

Úteis para testar. **Não use em programas que vão para o robô** (lá eles não existem).

```bash
ros2 topic echo /sim/pose                                 # posição real: x, y (m) e theta (rad)
ros2 service call /sim/reset std_srvs/srv/Trigger         # volta o robô para o início
```

O `/sim/reset` não zera os encoders nem para os motores.

---

## 7. Rodar programas

Um programa ROS 2 roda com `ros2 run <pacote> <programa>`. Os exemplos oficiais da
Studica já estão instalados (são os mesmos do site):

```bash
ros2 run studica_control ultrasonic_example     # imprime a distância do ultrassônico
ros2 run studica_control sharp_example          # imprime a distância do infravermelho
ros2 run studica_control imu_example            # imprime dados do IMU
ros2 run studica_control imu_example.py         # o mesmo, em Python
ros2 run studica_control titan_example.py       # liga e desliga o motor 0 três vezes
```

`Ctrl+C` para parar. Abra o código deles em `~/studica_ws/src/studica_control/src/components/examples/`
para ver como foram feitos. É por eles que o site ensina.

Depois do `titan_example.py`, os motores ficam em "modo PID" e o `/cmd` passa a ser ignorado.
Reinicie o simulador (passo 3) para voltar ao normal.

---

## 8. Quando você escrever o seu programa

O site da Studica (seção **Integration**) ensina a programar. O caminho no PC é:

1. Crie o seu pacote dentro de `src/`:
   ```bash
   cd ~/studica_ws/src
   ros2 pkg create --build-type ament_cmake meu_robo --dependencies rclcpp std_msgs sensor_msgs studica_control
   ```
2. Escreva o código em `~/studica_ws/src/meu_robo/src/` e registre o programa no `CMakeLists.txt` do pacote (o site mostra como).
3. Compile e recarregue:
   ```bash
   cd ~/studica_ws
   colcon build
   source ~/.bashrc
   ```
4. Com o simulador ligado (terminal 1), rode em outro terminal:
   ```bash
   ros2 run meu_robo nome_do_programa
   ```

**Sempre que mudar código: `colcon build` de novo.** O `source ~/.bashrc` só é necessário
quando você cria um pacote novo (ou abra um terminal novo, que faz isso sozinho).

---

## 9. Mudar a configuração

| Quer mudar… | Arquivo | Depois |
|---|---|---|
| Sensores, nomes, motores (igual ao robô real) | `src/studica_control/config/params.yaml` | `colcon build` e reiniciar o simulador |
| Arena, posição inicial, medidas do robô (só simulador) | `src/studica_control/config/sim.yaml` | `colcon build` e reiniciar o simulador |

---

## 10. Cola rápida

| Quero… | Comando |
|---|---|
| Ligar o simulador | `ros2 launch studica_sim sim.launch.py` |
| Ligar sem a janela | `ros2 launch studica_sim sim.launch.py rviz:=false` |
| Desligar | `Ctrl+C` no terminal do simulador |
| Ver nós / tópicos / serviços | `ros2 node list` · `ros2 topic list` · `ros2 service list` |
| Ver dados de um tópico | `ros2 topic echo /nome/do/topico` |
| Tipo e campos de um tópico | `ros2 topic info /topico` · `ros2 interface show <tipo>` |
| Mexer o motor N | `ros2 topic pub -r 10 /titan0/m_N/cmd std_msgs/msg/Float64 "{data: 0.3}"` |
| **Parar todos os motores** | `ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: set_speed_all, initparams: {speed: 0.0}}"` |
| Posição real (só sim) | `ros2 topic echo /sim/pose` |
| Robô de volta ao início (só sim) | `ros2 service call /sim/reset std_srvs/srv/Trigger` |
| Rodar um programa | `ros2 run <pacote> <programa>` |
| Compilar depois de mudar algo | `cd ~/studica_ws && colcon build` |
| Ver o diagrama de quem fala com quem | `rqt_graph` |

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `ros2: command not found` ou `Package ... not found` | Faltou o passo 2, ou o terminal foi aberto antes dele: abra um terminal novo |
| `ros2 topic list` não mostra os tópicos do robô | O simulador não está ligado, ou os terminais estão com configurações diferentes: feche todos e abra de novo |
| O robô não para | O "freio de emergência" do passo 5 |
| O motor não obedece ao `/cmd` | Rodou o `titan_example.py` antes: reinicie o simulador |
| A janela do RViz não aparece | No PowerShell do Windows: `wsl --shutdown`, depois abra o Ubuntu de novo |

Detalhes da instalação: [INSTALACAO.md](INSTALACAO.md). Detalhes do robô simulado: [SIMULADOR.md](SIMULADOR.md).
