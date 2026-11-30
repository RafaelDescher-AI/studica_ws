# Simulador do robô omni (3 rodas a 120°)

VMX falso de um robô Studica com base triangular e três rodas omni (kiwi drive),
no estilo do robô WorldSkills. Ele usa os mesmos tópicos e serviços do
`studica_control` real e só aceita comandos **por motor**. Não tem `cmd_vel`,
cinemática nem teleop: essa parte é sua.

```
studica_control/src/manual_composition.cpp  o simulador (física + nós Titan, sensores, IMU)
studica_control/config/params.yaml          configuração no formato oficial da Studica
studica_control/config/sim.yaml             só do simulador: arena, medidas, imperfeições
studica_sim/urdf/omni_robot.urdf.xacro      modelo 3D para o RViz2 (lê os dois yaml)
studica_sim/launch/sim.launch.py            studica_launch.py + robot_state_publisher + RViz
```

## 1. Iniciar

Instalação e compilação: [INSTALACAO.md](INSTALACAO.md).

```bash
ros2 launch studica_sim sim.launch.py                   # simulador + RViz
ros2 launch studica_sim sim.launch.py rviz:=false
ros2 launch studica_sim sim.launch.py truth_tf:=false   # quando a sua odometria estiver pronta (seção 5)
```

Ou do jeito oficial, em dois terminais: `ros2 launch studica_control studica_launch.py`
e `ros2 launch studica_sim view.launch.py`.

No RViz:

| Cor | O que é |
|---|---|
| Modelo azul com rodas amarelas | o URDF, desenhado onde o TF diz que o `base_link` está |
| Círculo verde + seta | a posição **real** do robô (vermelho = encostado na parede) |
| Linha laranja | rastro real |
| Linhas verdes / cinzas | feixes dos sensores (cinza = sem leitura válida) |

Para ver o robô em 3D: no painel *Views* troque *TopDownOrtho* por *Orbit*.

## 2. Tópicos e serviços

Iguais ao robô real. Os nomes vêm do `params.yaml` (aqui, os do template oficial): o sensor
`sharp` publica em `/sharp/range`. Use os **mesmos nomes** no `params.yaml` do robô real.

| O quê | Tópico / serviço | Tipo |
|---|---|---|
| Comando do motor N (N = 0, 1, 2) | `/titan0/m_N/cmd` (você publica) | `std_msgs/Float64`, duty -1.0 … 1.0 |
| Encoder do motor N | `/titan0/m_N/encoder` | `std_msgs/Float64`, contagem × `dist_per_tick` |
| Velocidade do motor N | `/titan0/m_N/rpm` | `std_msgs/Float64`, rpm do eixo |
| Comandos da Titan | `/titan0/titan_cmd` | `studica_control/srv/SetData` |
| Ultrassônico (frente) | `/ultrasonic/range` | `sensor_msgs/Range`, 0.02–4.0 m, senão `inf` |
| Sharp IR (lado direito) | `/sharp/range` | `sensor_msgs/Range`, 0.10–0.80 m, senão `inf` |
| IMU (navX) | `/imu` | `sensor_msgs/Imu` |
| Comandos do IMU | `/imu/get_imu_data` | `SetData`, `params: zero_yaw` |

Todos os sensores e encoders publicam a 20 Hz. O `m_3` existe (a Titan tem 4 saídas), mas não tem roda.

**Só no simulador.** Não use em código que vai para o robô:

| Tópico / serviço | Para quê |
|---|---|
| `/sim/ground_truth` (`nav_msgs/Odometry`) | posição e velocidade reais (velocidade no referencial do robô), para comparar com a sua odometria |
| `/sim/pose` (`geometry_msgs/Pose2D`) | a mesma posição, em formato curto |
| `/sim/reset` (`std_srvs/Trigger`) | volta o robô para o início (encoders não zeram) |
| `/joint_states` | giro das rodas para o desenho (o robô real não publica isso) |

Parar tudo se um programa morreu com o robô andando (a Titan repete o último comando para sempre):

```bash
ros2 service call /titan0/titan_cmd studica_control/srv/SetData "{params: set_speed_all, initparams: {speed: 0.0}}"
```

## 3. Geometria (o que você precisa para a cinemática)

Convenção ROS (REP 103): **x para a frente, y para a esquerda, z para cima, ângulo positivo = anti-horário.**

```
                 frente (+x)
                     ▲
        m_0  ●───────┼───────●  m_1          m_0 em  +60°
              ╲      │      ╱                m_1 em  -60°
     +y ◄      ╲     │     ╱                 m_2 em  180°
                ╲    │    ╱                  (ângulo medido a partir de +x,
                 ╲   │   ╱                    anti-horário, no centro do robô)
                  ╲  │  ╱
                   ╲ │ ╱
                     ●  m_2   (atrás, perto da torre)
```

| Valor | No simulador | Origem |
|---|---|---|
| Raio da roda `r` | 0.05 m | roda omni Studica de 100 mm |
| Distância do centro até cada roda `L` | 0.18 m | **estimativa, meça no robô real** |
| Posição das rodas | m_0 +60°, m_1 −60°, m_2 180° | **estimativa, confira no robô real** |
| Contagens do encoder por volta | 1464 | **confira no robô real** |
| rpm máximo (duty 1.0) | 120 | **estimativa** |

Cada roda omni só empurra na direção em que gira, ou seja, **tangente ao círculo de raio L**.
Na direção do eixo, os roletes deixam a roda deslizar livre. É disso que sai a cinemática.

Uma coisa você **descobre** em vez de ler aqui, como faria no robô de verdade: para que lado
cada roda empurra o robô com duty positivo (desafio 1).

Tudo isso está em `studica_control/config/sim.yaml`. Ao mudar um valor lá,
a física **e** o modelo do RViz mudam juntos.

## 4. Imperfeições copiadas do hardware

| Problema | O que você vê | O que ensina |
|---|---|---|
| Titan repete o último comando | Mata o nó com o robô andando e ele continua | Sempre mande 0 antes de sair |
| Zona morta (duty < 0.05) | Duty pequeno não move nada | Controle fino perto do alvo trava |
| Motores com força diferente (1.00, 0.97, 1.02) | Comandos "perfeitos" fazem o robô girar um pouco | Malha aberta não basta; use encoder ou IMU |
| Raio real da roda 1% menor | Sua odometria mede ~1% a mais que o andado | Calibre medindo uma distância conhecida |
| Escorregamento dos roletes (~2%) | A odometria se afasta da verdade com o tempo | Odometria só é boa por pouco tempo |
| Batida na parede | O robô para ou desliza, os encoders continuam contando | Encoder mede a roda, não o robô |
| Deriva do giroscópio (~1°/min) | Yaw do IMU muda com o robô parado | Zere o yaw quando fizer sentido |
| Ultrassônico | Cone largo, sem eco em parede muito inclinada (> 40°), ~1% de leituras `inf` | Nunca decida com uma leitura só |
| Sharp abaixo de 10 cm | Lê longe demais | Monte o sensor onde nunca chegue a menos de 10 cm |

Todos esses valores ficam no `sim.yaml`. Zere um deles para ver o efeito que ele causa.

## 5. Comparar a sua odometria com a verdade

1. Seu nó lê os encoders, calcula `x, y, yaw` e publica:
   - `nav_msgs/Odometry` em `/odom` (`frame_id: odom`, `child_frame_id: base_link`)
   - o TF `odom → base_link`
2. Inicie com `ros2 launch studica_sim sim.launch.py truth_tf:=false`. O simulador para de publicar `world → base_link` e publica
   só `world → odom`, fixo na posição inicial. Assim a sua odometria começa exatamente onde o robô está.
3. No RViz, o modelo azul passa a ficar onde a **sua odometria** acha que o robô está.
   O círculo verde continua mostrando onde ele **realmente** está. A distância entre os dois é o erro.
4. Para comparar em números: `ros2 topic echo /odom` e `ros2 topic echo /sim/ground_truth`.

Se o modelo sumir com `truth_tf:=false`, ninguém está publicando `odom → base_link` ainda.

## 6. Desafios (sem solução, em ordem)

1. **Linha de comando.** Com `ros2 topic pub -r 10 /titan0/m_0/cmd std_msgs/msg/Float64 "{data: 0.3}"`,
   descubra para que lado cada roda empurra o robô com duty positivo (olhe o RViz e
   `ros2 topic echo /sim/ground_truth`). Depois, que combinação de duties faz o robô girar no lugar?
2. **Primeiro nó.** Um nó C++ que publica nos 3 motores por um timer e para tudo no Ctrl+C.
   Você pode reaproveitar `~/learn_ws/studica/studica_exercises/include/studica_exercises/safe_stop.hpp`.
3. **Encoders.** Converta contagem em metros percorridos pela borda de cada roda e calcule a
   velocidade de cada roda em m/s. Defina `dist_per_tick` no yaml ou pelo serviço `configure_encoder`.
4. **Cinemática inversa.** Um nó que recebe `geometry_msgs/Twist` em `/cmd_vel` (vx, vy, ω)
   e calcula o duty de cada motor. Teste: só para a frente, só para o lado, só girando,
   e para a frente girando ao mesmo tempo.
5. **Teleop.** Seu próprio nó de teclado que publica `/cmd_vel`.
6. **Cinemática direta e odometria.** Das velocidades das rodas para (vx, vy, ω) do robô,
   integre para `x, y, yaw` e publique como na seção 5. Faça um quadrado de 1 m e meça o erro final.
7. **IMU.** Use o yaw do IMU no lugar do yaw dos encoders. Qual erra menos em 1 minuto? E em 10?
8. **Velocidade em malha fechada.** Um PID por roda usando o encoder, para que a roda gire na
   velocidade pedida mesmo com motor fraco e zona morta. Repita o desafio 6 e compare.

## 7. Levando para o robô real

1. No robô, siga o tutorial oficial com o repositório da Studica. O `studica_launch.py` de lá
   inicia o driver real no lugar do simulador. Os seus pacotes não mudam.
2. Copie o seu `params.yaml` para o robô. O formato é o mesmo; ajuste `can_id`, portas
   (`ping`, `echo`, `port`) e `invert_*` conforme a montagem real. O `sim.yaml` fica só no PC.
3. Meça no robô real `wheel_radius`, `wheel_distance`, os ângulos das rodas e a posição
   de cada sensor. Corrija o `sim.yaml` e refaça os testes no simulador antes de confiar.
4. URDF no robô real: `ros2 launch studica_sim view.launch.py` funciona lá também, se o pacote
   `studica_sim` for copiado. O robô real não publica `/joint_states`, então as rodas aparecem
   com erro no RViz até você publicar os ângulos delas a partir dos encoders (bom exercício).
5. Primeiro teste com as rodas fora do chão e a mão perto do botão de emergência.
