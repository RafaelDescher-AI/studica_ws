# Plano de estudo: ROS 2 para a WorldSkills (Robótica Móvel Autônoma)

Este workspace replica o processo que o nosso parceiro usou. Ele tem o **simulador** do robô
Studica e as **lições**, mas **não** tem o código dele (o pacote `meu_robo`). Esse código é nosso
para escrever.

## Como o processo funciona

1. **Simulador no PC.** O `studica_control` daqui imita a VMX e a Titan: mesmos tópicos
   (`/titan0/m_N/cmd`, `/titan0/m_N/encoder`, `/imu`, `/ultrasonic/range`...) e mesmos serviços
   do robô real. O que funciona aqui funciona no robô. Ele imita até os defeitos do hardware
   (motores diferentes, zona morta, escorregamento, deriva do giroscópio).
2. **Lições curtas, uma ideia por vez**, em `licoes/`. Cada uma traz a teoria, o código para
   **digitar** (não colar sem ler), como compilar, como conferir e o que pode dar errado.
3. **O Claude explica, nós aplicamos.** O Claude escreve só o texto das lições e tira dúvidas;
   quem escreve, compila e testa o código somos nós. As regras estão no `CLAUDE.md`.
4. **Um commit no git por lição**, para ver o progresso e poder voltar atrás.

---

## Etapa 0: preparar o PC (uma vez)

1. Siga o [INSTALACAO.md](INSTALACAO.md), seções 1.1 a 1.3: WSL com Ubuntu 22.04, ROS 2 Humble e
   as dependências.
2. Copie este workspace para dentro do Ubuntu (no terminal do Ubuntu):
   ```bash
   cp -r "/mnt/c/Users/rafad/OneDrive/Área de Trabalho/ROS2/nosso_estudo/studica_ws" ~/
   ```
   Ajuste o caminho se a pasta estiver em outro lugar. **Se o workspace do parceiro já estiver em
   `~/studica_ws` neste mesmo Ubuntu**, renomeie o dele antes (`mv ~/studica_ws ~/studica_ws_parceiro`):
   todas as lições usam o caminho `~/studica_ws`.
3. Siga o [COMO_USAR.md](COMO_USAR.md), seção 2: o `~/.bashrc` e o primeiro `colcon build`.
   A parte de apagar a linha do `learn_ws` só vale se ela existir no seu `.bashrc`.
4. Comece o controle de versão:
   ```bash
   cd ~/studica_ws
   printf "build/\ninstall/\nlog/\n" > .gitignore
   git init && git add . && git commit -m "workspace inicial com o simulador"
   ```
5. Teste: `ros2 launch studica_sim sim.launch.py` precisa abrir o RViz com o robô na arena.

## Etapa 1: usar sem programar

Faça o [COMO_USAR.md](COMO_USAR.md) inteiro, seções 3 a 7: ligar o simulador, `ros2 node list`,
`ros2 topic echo`, mexer um motor com `ros2 topic pub`, chamar serviços e o "freio de emergência".
Depois faça o **desafio 1** do [SIMULADOR.md](SIMULADOR.md): descubra para que lado cada roda
empurra o robô.

## Etapa 2: as lições

Marque `[x]` quando terminar e fizer o commit.

| ✓ | Lição | O que você aprende de ROS 2 | Programa |
|---|---|---|---|
| [ ] | [1. Rodar um motor](licoes/01_rodar_um_motor.md) | Pacote, nó, **publisher**, `colcon build`, `ros2 run` | `rodar_motor` |
| [ ] | [2. Ler o encoder](licoes/02_ler_o_encoder.md) | **Subscriber**, callback, `spin`, registrar no `CMakeLists.txt` | `ler_encoder` |
| [ ] | [3. Os três motores](licoes/03_rodar_os_tres_motores.md) | Vários publishers, `/sim/pose`, por que só tempo não é preciso | `tres_motores` |
| [ ] | [4. Cinemática inversa](licoes/04_cinematica_inversa.md) | (vx, vy, ω) → duty de cada roda omni | `cinematica` |
| [ ] | [5. Receber o `/cmd_vel`](licoes/05_receber_cmd_vel.md) | `geometry_msgs/Twist`, o padrão de todo robô ROS | `receber_cmd_vel` |
| [ ] | [7. Teclado e heading](licoes/07_controle_pelo_teclado.md) | Node de teleop próprio (SDL2), IMU, field centric | `teclado_wasd` |
| [ ] | [8. Cinemática direta](licoes/08_cinematica_direta.md) | Odometria pelos encoders, `nav_msgs/Odometry` em `/odom` | `odometria` |
| [ ] | [9. Publicar e conferir](licoes/09_publicar_e_conferir.md) | `rqt_graph`, `rqt_plot`, olhar os sensores | `odometria` |
| [ ] | [10. Parâmetros](licoes/10_parametros.md) | Parâmetros do ROS e arquivo `.yaml` | `robo.yaml` |
| [ ] | [11. Launch file](licoes/11_launch_file.md) | Ligar tudo com um comando | `robo.launch.py` |
| [ ] | [12. RViz e TF](licoes/12_visualizar_no_rviz.md) | Árvore TF, `world → base_link`, caminho no RViz | `odometria` |
| [ ] | [13. Nav2](licoes/13_nav2_so_com_odometria.md) | Nav2, costmap, ações, `FollowWaypoints` | `passeio_nav2` |

Não existe lição 6: a numeração do parceiro pula do 5 para o 7.

**Em cada lição:**
1. Leia a parte "O que você precisa saber antes" e faça as contas no papel.
2. Digite o código, entendendo cada linha (a tabela "Como o programa funciona" ajuda).
3. Compile, rode e **confira com os números** (`ros2 topic echo`, `/sim/pose`, `/sim/ground_truth`).
4. Faça pelo menos um item de "Para experimentar".
5. `git add . && git commit -m "licao N concluida"`.

## Etapa 3: depois da lição 13

O parceiro parou na 13. As próximas lições a pedir ao Claude, na ordem dos desafios do
[SIMULADOR.md](SIMULADOR.md):

- **Quadrado de 1 m:** andar um quadrado e medir o erro final da odometria (desafio 6).
- **IMU na odometria:** usar o yaw da IMU no lugar do yaw dos encoders e comparar em 1 e 10 minutos (desafio 7).
- **PID por roda:** velocidade em malha fechada com o encoder, vencendo zona morta e motor fraco (desafio 8).
- **Sensores para decidir:** parar antes da parede com o ultrassônico, seguir a parede com o Sharp
  (filtrando leituras `inf`).
- **Levar para o robô real:** seção 7 do [SIMULADOR.md](SIMULADOR.md).

---

## Como trabalhar com o Claude

Abra a pasta `~/studica_ws` com o Claude (o `CLAUDE.md` já passa as regras). Exemplos de pedido:

- "Vamos fazer a lição 3. Me explica a parte da geometria antes de eu começar."
- "Deu este erro no `colcon build`: (cole o erro). Onde está o problema?" → ele aponta, você corrige.
- "Não entendi por que o encoder usa a diferença entre leituras. Explica com um exemplo."
- "Terminei a lição 13. Escreve a lição 14 sobre a IMU na odometria, no mesmo formato das outras."
- "Me faz 5 perguntas sobre a lição 8 para eu ver se entendi."
