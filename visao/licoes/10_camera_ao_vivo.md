# Lição 10: câmera ao vivo

**Objetivo:** trocar a foto pela **webcam**: o programa mostra o vídeo da bancada ao vivo, com os
moldes e as baias desenhados por cima, e com teclas para **salvar fotos** (para treinar) e salvar a
**bancada vazia** (para a lição 9).

**Antes de começar:** as lições [5](05_todas_as_cores_e_a_contagem.md) e
[6](06_baias_vazias_ou_ocupadas.md) precisam estar feitas. E a webcam precisa estar ligada no PC.

---

## O que você precisa saber antes

### Vídeo é uma foto atrás da outra

Uma webcam manda umas **30 fotos por segundo**. Cada foto se chama **quadro** (*frame*). O programa
fica num `while`: pega um quadro, faz tudo o que você já sabe fazer com uma foto, mostra, e pega o
próximo. É o mesmo formato do teclado da lição 7 de ROS e do `calibrar.py` da lição 3.

```python
camera = cv2.VideoCapture(0)    # abre a câmera
ok, quadro = camera.read()      # pega um quadro: ok = deu certo?
```

O `0` é a **primeira** câmera do computador. Se tiver mais de uma (por exemplo, a do notebook e a USB),
a USB pode ser a `1`.

### A webcam no WSL

O Ubuntu do WSL não enxerga as coisas USB do Windows sozinho. Existem dois caminhos:

| Caminho | Como | Prós e contras |
|---|---|---|
| **A: passar a webcam para o WSL** | Programa `usbipd` no Windows (Passo 1) | Tudo fica no Ubuntu, junto com o ROS 2 (lição 11). Mas nem todo WSL tem o "driver" de webcam; se não tiver, não funciona |
| **B: rodar o programa no Python do Windows** | Instalar Python e OpenCV no Windows (Passo 2) | Funciona com qualquer webcam. O código é **o mesmo**. Mas a lição 11 (ROS 2) precisa do Ubuntu |

Tente o A primeiro. Se não aparecer a câmera no fim do Passo 1, vá para o B.

No robô ou no computador da prova, que rodam Ubuntu de verdade (sem WSL), a webcam funciona direto,
sem nada disso.

---

## Passo 1 (caminho A): passar a webcam para o WSL

No **PowerShell do Windows, como administrador**, instale o `usbipd` (uma vez só):

```powershell
winget install --exact dorssel.usbipd-win
```

Feche e abra o PowerShell (de novo como administrador) e veja a lista de coisas USB:

```powershell
usbipd list
```

Procure a webcam na lista (algo como `USB Camera`, `HD Webcam`, ou a marca dela) e anote o **BUSID**
da primeira coluna, por exemplo `2-3`. Depois:

```powershell
usbipd bind --busid 2-3
usbipd attach --wsl --busid 2-3
```

Troque `2-3` pelo seu BUSID. O `bind` é uma vez só; o `attach` tem que ser repetido sempre que você
religar o PC ou desconectar a webcam. **Enquanto a webcam estiver no WSL, o Windows não consegue
usar ela** (para devolver: `usbipd detach --busid 2-3`).

No **Ubuntu**, confira:

```bash
ls /dev/video*
```

- **Apareceu `/dev/video0`** (e talvez `/dev/video1`): deu certo. Dê permissão para o seu usuário
  usar a câmera, feche o terminal e abra outro:

  ```bash
  sudo usermod -aG video $USER
  ```

  Pule para o Passo 3.
- **`No such file or directory`**: o WSL desse computador não tem o driver de webcam. Vá para o
  Passo 2.

## Passo 2 (caminho B): Python no Windows

No PowerShell do Windows (não precisa ser administrador):

```powershell
winget install Python.Python.3.12
```

Feche e abra o PowerShell e instale o OpenCV:

```powershell
pip install opencv-python
```

Os seus arquivos continuam no Ubuntu, e o Windows consegue abrir a pasta pelo caminho
`\\wsl.localhost\`. No PowerShell:

```powershell
cd \\wsl.localhost\Ubuntu-22.04\home\SEU_USUARIO\studica_ws\visao
python camera_ao_vivo.py
```

Troque `SEU_USUARIO` pelo seu usuário do **Ubuntu** (o que aparece antes do `@` no terminal). Os
mesmos `.py` rodam aqui sem mudar nada, inclusive o `bancada.py`. No Windows o comando é `python`,
e não `python3`.

## Passo 3: escrever o `camera_ao_vivo.py`

Na pasta `~/studica_ws/visao`:

```python
import cv2

from bancada import BAIAS, achar_moldes, desenhar_moldes, molde_na_baia

camera = cv2.VideoCapture(0)  # 0 = primeira câmera do computador
camera.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
camera.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)
if not camera.isOpened():
    print("Não consegui abrir a câmera")
    exit()

print("F = salvar foto   V = salvar bancada vazia   Q = sair")
numero_foto = 1
while True:
    ok, quadro = camera.read()  # um "quadro" é uma foto do vídeo
    if not ok:
        print("A câmera parou de mandar imagens")
        break

    limpo = quadro.copy()  # guarda a foto sem desenhos, para salvar
    moldes = achar_moldes(quadro)
    desenhar_moldes(quadro, moldes)

    ocupadas = 0
    for baia in BAIAS:
        x, y, w, h = baia
        if molde_na_baia(moldes, baia) is None:
            cor = (0, 200, 0)
        else:
            cor = (0, 0, 255)
            ocupadas += 1
        cv2.rectangle(quadro, (x, y), (x + w, y + h), cor, 2)

    texto = f"moldes: {len(moldes)}   baias ocupadas: {ocupadas}"
    cv2.putText(quadro, texto, (10, 25), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 255, 255), 2)
    cv2.imshow("Camera", quadro)

    tecla = cv2.waitKey(1) & 0xFF  # espera 1 ms: o vídeo não pode parar
    if tecla == ord("q"):
        break
    if tecla == ord("f"):
        nome = f"imagens/foto_{numero_foto}.png"
        cv2.imwrite(nome, limpo)
        print("Salvei", nome)
        numero_foto += 1
    if tecla == ord("v"):
        cv2.imwrite("imagens/minha_bancada_vazia.png", limpo)
        print("Salvei imagens/minha_bancada_vazia.png")

camera.release()
cv2.destroyAllWindows()
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `cv2.VideoCapture(0)` | Abre a câmera 0 |
| `camera.set(cv2.CAP_PROP_FRAME_WIDTH, 640)` | Pede 640 × 480, o mesmo tamanho das fotos de exemplo. As baias que você mediu valem para **um** tamanho só |
| `camera.isOpened()` | `False` se a câmera não existe ou está sendo usada por outro programa |
| `ok, quadro = camera.read()` | Pega o próximo quadro. Se a câmera desconectar, `ok` vem `False` |
| `limpo = quadro.copy()` | Uma cópia **antes** de desenhar. Senão a foto salva sai com os retângulos, e não serve para treinar |
| O meio do `while` | É o `contar_moldes.py` e o `baias.py` juntos, com o resultado escrito na própria imagem |
| `cv2.waitKey(1)` | Espera só **1 ms** por uma tecla. Com `0` (como nas lições anteriores), o vídeo congelaria até você apertar algo |
| `f"imagens/foto_{numero_foto}.png"` | Monta o nome: `foto_1.png`, `foto_2.png`... |
| `camera.release()` | Solta a câmera, para outros programas poderem usar |

## Passo 4: rodar

```bash
python3 camera_ao_vivo.py
```

Abre uma janela com o vídeo da webcam. Mova um molde para dentro e para fora de uma baia e veja o
retângulo da baia mudar de verde para vermelho, e a contagem mudar em cima. Com a janela
selecionada:

- **F** salva o quadro atual em `imagens/foto_1.png`, `foto_2.png`...
- **V** salva `imagens/minha_bancada_vazia.png`. Tire com a bancada **vazia**!
- **Q** sai.

Os retângulos das baias vão aparecer no lugar das baias **das imagens de exemplo**. Para a sua
bancada, salve uma foto vazia (V), meça as baias com o `clicar.py` (lição 6) e troque os números da
lista `BAIAS` no `bancada.py`. Faça o mesmo com as cores (`calibrar.py` numa foto salva com F).

**Pronto: lição concluída.**

---

## O limite desta lição: a webcam "pensa" sozinha

Quase toda webcam ajusta o **brilho** e o **balanço de branco** automaticamente: se você coloca a mão
na frente, ela clareia tudo; se entra um objeto escuro, ela muda a cor da imagem inteira. Para quem
calibrou as cores (lição 3) e tirou a foto da bancada vazia (lição 9), isso é péssimo: **as cores e o
fundo mudam sem nada mudar na bancada**.

No Ubuntu (caminho A), dá para ver e desligar esses ajustes:

```bash
sudo apt install -y v4l-utils
v4l2-ctl -d /dev/video0 --list-ctrls
```

Procure controles com nomes como `auto_exposure`, `exposure_time_absolute`,
`white_balance_automatic` e `white_balance_temperature`. Os nomes mudam de câmera para câmera. Por
exemplo:

```bash
v4l2-ctl -d /dev/video0 --set-ctrl=white_balance_automatic=0
v4l2-ctl -d /dev/video0 --set-ctrl=auto_exposure=1
```

(Em muitas webcams, `auto_exposure=1` é "manual" e `3` é "automático".) No Windows (caminho B), o
app Câmera tem parte desses ajustes nas configurações.

Se não der para desligar: **deixe a câmera ligada uns segundos antes de tirar a foto vazia e
calibrar**, para ela "assentar", e mantenha a luz do lugar sempre igual.

---

## Para experimentar

- **Objeto novo ao vivo:** antes do `while`, carregue `vazia = cv2.imread("imagens/minha_bancada_vazia.png")`.
  Dentro do `while`, use `achar_objetos_novos(quadro, vazia, moldes)` (lição 9) e desenhe os objetos
  em roxo. Tire a foto vazia com V antes!
- **QR code numa tecla:** ler o QR code em todo quadro deixa o vídeo mais lento. Faça a tecla **L**
  chamar o `ler_qrcode(limpo)` e o `interpretar_ordem` (lição 8) e imprimir a ordem.
- **Calibrar ao vivo:** no `calibrar.py`, troque o `imread` por uma câmera e leia um quadro novo
  dentro do `while`, antes do `cvtColor`. Agora você calibra vendo a cor mudar ao vivo.
- **Quadros por segundo:** use `import time` e `time.time()` antes e depois do `achar_moldes` para
  medir quanto tempo ele leva. Com o QR code junto, quanto fica?

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `Não consegui abrir a câmera` | A câmera não está no WSL (Passo 1), está sendo usada por outro programa (o app Câmera, uma chamada de vídeo), ou é a câmera `1` e não a `0` |
| `ls /dev/video*` não mostra nada depois do `attach` | O WSL deste PC não tem driver de webcam. Use o caminho B |
| `usbipd: error: ... not shared` no `attach` | Faltou o `usbipd bind` (como administrador) |
| `Permission denied` no `/dev/video0` | Faltou o `sudo usermod -aG video $USER`, ou o terminal é anterior a ele: abra outro |
| O vídeo abre mas fica preto, ou `A câmera parou de mandar imagens` | Tente `cv2.VideoCapture(1)`, e confira se a câmera funciona no app Câmera do Windows (com ela fora do WSL: `usbipd detach`) |
| O vídeo está lento ou travando | Pelo WSL o vídeo pode ser mais lento. Feche outros programas pesados, ou use o caminho B |
| As baias não batem com a minha bancada | Esperado: elas são das imagens de exemplo. Meça as suas (lição 6) |
| Os moldes somem e aparecem sozinhos | É a webcam mudando o brilho (veja o limite), ou a faixa da cor está no limite. Recalibre com uma foto salva com F |
