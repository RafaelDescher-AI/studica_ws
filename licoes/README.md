# Lições

Lições curtas, em ordem, para aprender a programar o robô omni no simulador.

| Lição | Assunto |
|---|---|
| [1](01_rodar_um_motor.md) | Rodar um motor |
| [2](02_ler_o_encoder.md) | Ler o encoder |
| [3](03_rodar_os_tres_motores.md) | Rodar os três motores |
| [4](04_cinematica_inversa.md) | Cinemática inversa |
| [5](05_receber_cmd_vel.md) | Receber o /cmd_vel |
| [7](07_controle_pelo_teclado.md) | O seu teclado, igual o `gamepad1` da FTC (e o heading) |
| [8](08_cinematica_direta.md) | Cinemática direta (odometria): publicar o `/odom` |
| [9](09_publicar_e_conferir.md) | Publicar as velocidades e conferir tudo com `rqt_graph`, `rqt_plot` e os sensores |
| [10](10_parametros.md) | Parâmetros: as medidas do robô num arquivo `.yaml` |
| [11](11_launch_file.md) | Launch file próprio: um comando abre o simulador e os seus programas |
| [12](12_visualizar_no_rviz.md) | Ver no RViz o que a sua odometria acha: a TF `world` → `base_link` e o caminho |
| [13](13_nav2_so_com_odometria.md) | Nav2 só com a odometria: clicar um ponto no RViz e fazer um passeio com `FollowWaypoints` |

---

## Regra: sempre o mais simples possível

Estas lições são para **iniciantes**. Todo código e todo texto daqui segue esta regra:
**mostrar só o que a lição ensina, do jeito mais simples que funcione.**

Na prática:

- **Uma ideia nova por lição.** O resto vem pronto das lições anteriores (`set_speed`, `mover`,
  `parar`...), sem mudar.
- **Funções soltas e variáveis globais**, sem classes, ponteiros espertos, templates ou lambdas,
  a não ser que a lição seja sobre isso.
- **Um programa = um arquivo `.cpp`**, que roda de cima para baixo no `main`.
- **Nada de "já que estou aqui"**: sem parâmetros do ROS, sem tratamento de erro elaborado, sem
  otimização, sem recurso extra que a lição não pede.
- **Nomes em português e comentários curtos**, explicando o *porquê*, não o óbvio.
- **Se der para tirar uma linha e o programa continuar ensinando a mesma coisa, tire.**

Quando o jeito simples tiver um limite importante (por exemplo, o robô não andar exatamente 1 m),
**explique o limite no texto da lição** em vez de complicar o código para resolver. A solução
fica para uma lição futura.

---

## Regra: o Claude explica, eu aplico

Quem escreve o código das lições sou **eu**, não o Claude. Ao criar ou explicar uma lição, o
Claude **nunca** aplica a solução no projeto.

Na prática:

- **Não criar nem editar** os arquivos `.cpp`, `CMakeLists.txt`, `package.xml` etc. da lição.
- **Não rodar** `colcon build` nem o programa da lição por mim.
- O Claude escreve **só o `.md` da lição**: o que fazer, o porquê, e o código como exemplo para eu
  digitar.
- Se eu pedir ajuda com um erro, o Claude **aponta onde está e explica**, mas quem corrige sou eu.
- Só mexer no código se eu pedir **explicitamente** ("pode aplicar", "faz para mim").
