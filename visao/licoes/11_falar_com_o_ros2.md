# Lição 11: mandar o resultado para o ROS 2

**Objetivo:** fazer o programa de visão **publicar** o que ele vê em tópicos do ROS 2: quantos
moldes tem, o que está em cada baia e o texto da ordem de produção. Assim, qualquer outro programa
(o do robô, por exemplo) recebe essas respostas sem saber nada de câmera.

**Antes de começar:** as lições [6](06_baias_vazias_ou_ocupadas.md), [7](07_ler_o_qr_code.md) e
[8](08_ordem_de_producao.md) precisam estar feitas. Do curso de ROS, você usa o que aprendeu nas
lições 1 e 2: publisher, tópico e `ros2 topic echo`.

---

## O que você precisa saber antes

### `rclpy` é o `rclcpp` do Python

No curso de ROS você usou o `rclcpp` (ROS 2 em C++). Em Python, a biblioteca é o **`rclpy`**, e as
ideias são exatamente as mesmas:

| C++ (`rclcpp`), lição 1 de ROS | Python (`rclpy`) |
|---|---|
| `rclcpp::init(argc, argv);` | `rclpy.init()` |
| `auto no = rclcpp::Node::make_shared("rodar_motor");` | `no = rclpy.create_node("visao_bancada")` |
| `no->create_publisher<std_msgs::msg::Float64>("/titan0/m_0/cmd", 10);` | `no.create_publisher(Float64, "/titan0/m_0/cmd", 10)` |
| `std_msgs::msg::Float64 msg; msg.data = 0.5;` | `msg = Float64()` e `msg.data = 0.5` |
| `motor0->publish(msg);` | `pub.publish(msg)` |
| `rclcpp::ok()` | `rclpy.ok()` |
| `rclcpp::shutdown();` | `rclpy.shutdown()` |

Como o Python não compila, **não precisa de pacote, `CMakeLists.txt` nem `colcon build`**: o
programa roda direto com `python3`, desde que o terminal tenha o ROS carregado (o seu `~/.bashrc`
já faz isso).

### Os tópicos da visão

Os tópicos foram escolhidos para serem fáceis de usar **do outro lado**, inclusive em C++:

| Tópico | Tipo | Exemplo | Por quê assim |
|---|---|---|---|
| `/visao/quantidade` | `std_msgs/Int32` | `5` | Um número inteiro: qualquer programa usa direto |
| `/visao/baias` | `std_msgs/String` | `1=vermelho;2=azul;3=vazia;...` | O **mesmo formato** da ordem de produção: quem recebe pode usar a `interpretar_ordem` da lição 8 |
| `/visao/ordem` | `std_msgs/String` | `OP=0042;AZUL=3;...` | O texto do QR code, do jeito que veio. Publicado só quando o QR code é lido |

### Repetir de tempos em tempos

O programa vai ficar num `while`, publicando **5 vezes por segundo**: lê a imagem, calcula, publica,
espera 0,2 s. É o mesmo jeito do `for` com `sleep_for` da lição 1 de ROS. Quem escuta sempre tem a
informação mais nova, e se a visão travar, o outro lado percebe porque as mensagens param de
chegar (o "vigia" da lição 5 de ROS).

---

## Passo 1: escrever o `visao_ros.py`

Na pasta `~/studica_ws/visao` (no **Ubuntu**: o `rclpy` não existe no Python do Windows):

```python
import time

import cv2
import rclpy
from std_msgs.msg import Int32, String

from bancada import BAIAS, achar_moldes, ler_qrcode, molde_na_baia

USAR_CAMERA = False  # False = usa a foto abaixo; True = câmera ao vivo
FOTO = "imagens/bancada_com_ordem.png"

rclpy.init()
no = rclpy.create_node("visao_bancada")
pub_quantidade = no.create_publisher(Int32, "/visao/quantidade", 10)
pub_baias = no.create_publisher(String, "/visao/baias", 10)
pub_ordem = no.create_publisher(String, "/visao/ordem", 10)

if USAR_CAMERA:
    camera = cv2.VideoCapture(0)

print("Publicando em /visao/quantidade, /visao/baias e /visao/ordem. Ctrl+C para sair")
try:
    while rclpy.ok():
        if USAR_CAMERA:
            ok, imagem = camera.read()
            if not ok:
                break
        else:
            imagem = cv2.imread(FOTO)

        moldes = achar_moldes(imagem)

        # quantos moldes: um número inteiro
        msg = Int32()
        msg.data = len(moldes)
        pub_quantidade.publish(msg)

        # cada baia: "1=vermelho;2=azul;3=vazia;..." (o mesmo formato da ordem, lição 8)
        partes = []
        for numero, baia in enumerate(BAIAS, start=1):
            molde = molde_na_baia(moldes, baia)
            if molde is None:
                partes.append(f"{numero}=vazia")
            else:
                partes.append(f"{numero}={molde['cor']}")
        msg = String()
        msg.data = ";".join(partes)
        pub_baias.publish(msg)

        # a ordem de produção, só quando conseguir ler o QR code
        texto, _ = ler_qrcode(imagem)
        if texto != "":
            msg = String()
            msg.data = texto
            pub_ordem.publish(msg)

        time.sleep(0.2)  # 5 vezes por segundo
except KeyboardInterrupt:
    pass

if rclpy.ok():
    rclpy.shutdown()
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `import rclpy` e `from std_msgs.msg import Int32, String` | O ROS 2 em Python e os dois tipos de mensagem. É o `#include "std_msgs/msg/float64.hpp"` do C++ |
| `USAR_CAMERA = False` | Com `False`, usa sempre a mesma foto: bom para testar sem webcam. Com `True`, usa a câmera (lição 10) |
| `rclpy.create_node("visao_bancada")` | Cria o nó, com o nome que aparece no `ros2 node list` |
| `no.create_publisher(Int32, "/visao/quantidade", 10)` | Um publisher por tópico, igual ao C++ |
| `try:` ... `except KeyboardInterrupt:` | O `Ctrl+C` no Python vira um "erro" chamado `KeyboardInterrupt`. O `try` pega esse erro e, em vez de o programa quebrar com uma mensagem feia, segue para o fim e desliga o ROS direitinho |
| `partes.append(f"{numero}=vazia")` | Monta a lista de pedaços: `["1=vermelho", "2=azul", "3=vazia", ...]` |
| `";".join(partes)` | Junta os pedaços com `;` entre eles. É o contrário do `split(";")` da lição 8 |
| `texto, _ = ler_qrcode(imagem)` | Os cantos não interessam aqui: `_` joga fora |
| `time.sleep(0.2)` | Espera 0,2 s |
| `if rclpy.ok(): rclpy.shutdown()` | Desliga o ROS, se ele ainda não foi desligado pelo `Ctrl+C` |

## Passo 2: rodar

No terminal 1:

```bash
cd ~/studica_ws/visao
python3 visao_ros.py
```

```
Publicando em /visao/quantidade, /visao/baias e /visao/ordem. Ctrl+C para sair
```

## Passo 3: conferir de fora (terminal 2)

Os mesmos comandos do curso de ROS:

```bash
ros2 node list
ros2 topic list | grep visao
ros2 topic echo /visao/baias
```

O `node list` mostra o `/visao_bancada`, o `topic list` mostra os três tópicos, e o `echo` mostra:

```
data: 1=vermelho;2=azul;3=vazia;4=verde;5=amarelo;6=azul
---
data: 1=vermelho;2=azul;3=vazia;4=verde;5=amarelo;6=azul
---
```

E os outros dois:

```bash
ros2 topic echo --once /visao/quantidade
ros2 topic echo --once /visao/ordem
ros2 topic hz /visao/quantidade
```

| Comando | O que deve aparecer |
|---|---|
| `echo --once /visao/quantidade` | `data: 5` |
| `echo --once /visao/ordem` | `data: OP=0042;AZUL=3;VERMELHO=1;AMARELO=1` |
| `hz /visao/quantidade` | `average rate: 5.000` (mais ou menos): as 5 vezes por segundo |

Troque a `FOTO` para `imagens/moldes_2.png`, rode de novo e veja o `/visao/baias` mudar. Repare que
o `/visao/ordem` **para de chegar**: essa foto não tem QR code.

Para desligar: `Ctrl+C` no terminal 1.

**Pronto: lição concluída.** A visão agora conversa com o resto do sistema.

---

## O limite desta lição: o outro lado precisa saber o formato

O `/visao/baias` é um texto. Quem recebe precisa saber que ele vem como `numero=cor;numero=cor` e
separar os pedaços. Para o seu time, isso está combinado (é o mesmo formato da ordem). Num projeto
maior, o normal é criar uma **mensagem própria** do ROS, com campos de verdade (por exemplo, uma
lista de cores e uma lista de posições), como o pacote `studica_control` faz com as mensagens dele
(pasta `msg/`). Isso dá mais trabalho e não é necessário agora.

E com o caminho B da lição 10 (webcam pelo Python do Windows), este programa só funciona com
**fotos**, porque o ROS 2 está no Ubuntu. Salve as fotos com o `camera_ao_vivo.py` no Windows (F) e
use elas aqui.

---

## Para experimentar

- **Objetos novos:** publique em `/visao/objetos_novos` (um `Int32`) quantos objetos novos a lição 9
  encontrou. Você vai precisar carregar a foto da bancada vazia antes do `while`.
- **Ouvir a visão em C++:** no pacote `meu_robo` do curso de ROS, faça um nó que assina o
  `/visao/quantidade` (`std_msgs/msg/Int32`) e escreve `RCLCPP_INFO` quando o número mudar. É a lição 2
  de ROS, com outro tipo de mensagem.
- **Ouvir a visão em Python:** um programa com `no.create_subscription(String, "/visao/baias", chegou_baias, 10)`
  e um `rclpy.spin(no)`. O `chegou_baias(msg)` recebe a mensagem e pode usar a `interpretar_ordem`
  da lição 8 no `msg.data`. Repare que, no Python, a ordem dos argumentos do `create_subscription` é:
  tipo, tópico, **função**, fila.
- **Publicar só quando mudar:** guarde o último texto das baias numa variável e só publique quando
  for diferente. Qual a vantagem e qual o risco (lembre do vigia da lição 5 de ROS)?
- **Juntar no launch:** coloque o `visao_ros.py` no `robo.launch.py` (lição 11 de ROS). Dica: um
  programa Python solto pode ser ligado pelo launch com `ExecuteProcess(cmd=["python3", "caminho/visao_ros.py"])`.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `ModuleNotFoundError: No module named 'rclpy'` | O terminal não carregou o ROS. Abra um terminal novo (o `~/.bashrc` faz o `source`), ou você está no Python do Windows |
| O `ros2 topic list` não mostra os tópicos `/visao/...` | Os dois terminais têm que ter o mesmo `~/.bashrc` (mesmo `RMW_IMPLEMENTATION`). Abra terminais novos |
| `ros2 topic echo` não mostra nada, mas o tópico aparece na lista | O programa travou ou terminou. Olhe o terminal 1 |
| `/visao/ordem` nunca aparece | A foto não tem QR code, ou ele não está sendo lido. Teste a foto com o `ler_qrcode.py` (lição 7) |
| `TypeError` no `msg.data = ...` | O `Int32` só aceita número inteiro e o `String` só aceita texto. Confira o `len(moldes)` e o `";".join(...)` |
| O `Ctrl+C` mostra uma mensagem de erro grande | Faltou o `try` / `except KeyboardInterrupt` em volta do `while` |
