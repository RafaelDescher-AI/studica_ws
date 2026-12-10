# Lição 1: abrir uma imagem e entender os pixels (Python)

**Objetivo:** abrir uma foto da bancada, descobrir o tamanho dela e a cor de um ponto, e fazer um
programinha em que você **clica** na imagem e ele mostra a posição (x, y) e a cor daquele ponto.

**Antes de começar:** não precisa de nada do curso de ROS. Só o Ubuntu (WSL) e o VS Code abertos
na pasta `~/studica_ws`.

---

## O que você precisa saber antes

### Python em 1 minuto, para quem veio do C++

| C++ | Python |
|---|---|
| `#include <cmath>` | `import math` |
| `double x = 1.5;` | `x = 1.5` (sem tipo e sem `;`) |
| `if (x > 3) { ... }` | `if x > 3:` e o bloco **mais para dentro**, com 4 espaços |
| `for (int i = 0; i < 10; i++)` | `for i in range(10):` |
| `RCLCPP_INFO(..., "x = %.2f", x);` | `print(f"x = {x:.2f}")` |
| `// comentário` | `# comentário` |
| compila com `colcon build` e depois roda | **não compila**: roda direto com `python3 arquivo.py` |

**Atenção:** em Python a indentação (os espaços no começo da linha) **faz parte do código**. É ela
que diz o que está dentro do `if` ou do `for`, no lugar das chaves `{ }` do C++. Use sempre 4 espaços.

### Uma imagem é uma tabela de números

Uma foto de 640 × 480 é uma tabela com 480 linhas e 640 colunas. Cada casinha é um **pixel**, e
cada pixel tem **3 números de 0 a 255**: quanto de azul, de verde e de vermelho ele tem.

```
 (0,0) ───────────────► x  (até 639)
   │
   │     cada pixel = [B, G, R]
   │     [  0,   0,   0] = preto
   │     [255, 255, 255] = branco
   ▼     [ 43,  43, 192] = vermelho (muito R, pouco B e G)
   y  (até 479)
```

Três detalhes que confundem todo mundo:

| Detalhe | Por quê importa |
|---|---|
| O OpenCV guarda as cores na ordem **B, G, R** (azul, verde, vermelho), e não R, G, B | Se você ler `[43, 43, 192]` achando que o primeiro é o vermelho, vai achar que o molde é azul |
| O ponto (0, 0) fica no canto de **cima** à esquerda, e o **y cresce para baixo** | É diferente do ROS e da matemática, onde o y cresce para cima |
| Para pegar um pixel, escreve-se `imagem[y, x]`: **linha primeiro**, coluna depois | Trocar a ordem é o erro mais comum de todos |

### As imagens de exemplo

Estão em `~/studica_ws/visao/imagens/`. Todas são de 640 × 480, com a câmera fixa olhando a
bancada de cima (um pouco inclinada, por isso aparece a face da frente de cada molde).

| Imagem | O que tem |
|---|---|
| `bancada_vazia.png` | só as 6 baias, sem nada |
| `moldes_1.png` | 5 moldes: baia 1 vermelho, 2 azul, 3 vazia, 4 verde, 5 amarelo, 6 azul |
| `moldes_2.png` | 5 moldes, baias 2 e 5 vazias, e um amarelo **fora** das baias |
| `iluminacao_ruim.png` | a mesma cena do `moldes_1`, com luz fraca e amarelada |
| `objeto_novo_sozinho.png` | um objeto que não é molde, sozinho na baia 5 |
| `objeto_novo_com_moldes.png` | os moldes do `moldes_1` e um objeto novo na baia 3 |
| `objeto_novo_encostado.png` | os moldes e um objeto novo encostado num molde |
| `objeto_novo_vermelho.png` | um objeto novo **vermelho e redondo**, da mesma cor de um molde |
| `qrcode_ordem.png` | um cartão com o QR code da ordem de produção |
| `bancada_com_ordem.png` | os moldes do `moldes_1` e o cartão da ordem no canto |

As baias são numeradas assim (o número está pintado no canto de cada uma):

```
 ┌───┐ ┌───┐ ┌───┐
 │ 1 │ │ 2 │ │ 3 │
 └───┘ └───┘ └───┘
 ┌───┐ ┌───┐ ┌───┐
 │ 4 │ │ 5 │ │ 6 │
 └───┘ └───┘ └───┘
```

---

## Passo 1: preparar (uma vez só)

Instale o OpenCV para Python e confira a versão:

```bash
sudo apt install -y python3-opencv
python3 -c "import cv2; print(cv2.__version__)"
```

No Ubuntu 22.04 aparece `4.5.4` (ou outro número começando com 4). Depois, entre na pasta do curso:

```bash
cd ~/studica_ws/visao
ls
```

Tem que aparecer `imagens  licoes`. **Todos os programas do curso ficam nesta pasta e rodam
daqui**, porque eles procuram as fotos em `imagens/...`.

## Passo 2: escrever o `abrir_imagem.py`

No VS Code, crie o arquivo `visao/abrir_imagem.py` e digite:

```python
import cv2

imagem = cv2.imread("imagens/moldes_1.png")
if imagem is None:
    print("Não achei a imagem. Rode o programa de dentro da pasta visao/")
    exit()

altura, largura, canais = imagem.shape
print("Tamanho:", largura, "x", altura, "pixels,", canais, "canais")

# um pixel: imagem[y, x]. A cor vem na ordem B, G, R (azul, verde, vermelho)
b, g, r = imagem[105, 120]
print("Pixel em x=120, y=105:  B =", b, " G =", g, " R =", r)

cv2.imshow("Bancada", imagem)
cv2.waitKey(0)  # espera você apertar uma tecla com a janela selecionada
cv2.destroyAllWindows()
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `import cv2` | Carrega o OpenCV. É o `#include` do Python |
| `cv2.imread("imagens/moldes_1.png")` | Lê a foto do disco e devolve a tabela de pixels |
| `if imagem is None:` | Se o arquivo não existe, o `imread` **não dá erro**: devolve `None` (nada). Sem esse `if`, o erro só aparece mais para frente, bem mais confuso |
| `altura, largura, canais = imagem.shape` | O `shape` é o tamanho da tabela: (linhas, colunas, cores). Em Python dá para guardar três valores de uma vez |
| `b, g, r = imagem[105, 120]` | Pega o pixel da **linha 105, coluna 120**, ou seja, x=120, y=105. É o meio do molde da baia 1 |
| `cv2.imshow("Bancada", imagem)` | Abre uma janela chamada "Bancada" com a imagem |
| `cv2.waitKey(0)` | Espera uma tecla. Sem ele, a janela abre e fecha na mesma hora. O `0` quer dizer "espere para sempre" |
| `cv2.destroyAllWindows()` | Fecha as janelas |

## Passo 3: rodar

```bash
python3 abrir_imagem.py
```

No terminal (resultado do teste):

```
Tamanho: 640 x 480 pixels, 3 canais
Pixel em x=120, y=105:  B = 43  G = 43  R = 192
```

**R** alto e **B** e **G** baixos: é vermelho, o molde da baia 1. A janela com a bancada abre.
Para fechar, **clique na janela** e aperte qualquer tecla.

## Passo 4: clicar para ver a posição e a cor (`clicar.py`)

Ficar adivinhando coordenadas não dá. Este programa mostra o x, o y e a cor de onde você clicar.
Você vai usar ele de verdade na lição 6, para medir onde fica cada baia.

Crie `visao/clicar.py`:

```python
import cv2

imagem = cv2.imread("imagens/moldes_1.png")


# o OpenCV chama esta função toda vez que o mouse faz algo na janela
def mouse(evento, x, y, flags, param):
    if evento == cv2.EVENT_LBUTTONDOWN:  # clique com o botão esquerdo
        b, g, r = imagem[y, x]
        print(f"x = {x}  y = {y}   B = {b}  G = {g}  R = {r}")


cv2.namedWindow("Clique na imagem")
cv2.setMouseCallback("Clique na imagem", mouse)
cv2.imshow("Clique na imagem", imagem)
cv2.waitKey(0)
cv2.destroyAllWindows()
```

A função `mouse` é um **callback**, igual ao `chegou_encoder` da lição 2 de ROS: você não chama
ela, quem chama é o OpenCV, toda vez que o mouse se mexe ou clica na janela. O `if` filtra só o
clique do botão esquerdo.

| Linha | O que faz |
|---|---|
| `def mouse(evento, x, y, flags, param):` | Cria a função. O OpenCV sempre manda esses 5 valores, mesmo que você só use 3 |
| `cv2.namedWindow(...)` | Cria a janela antes, para poder ligar o mouse nela |
| `cv2.setMouseCallback("Clique na imagem", mouse)` | "Quando o mouse fizer algo nesta janela, chame a função `mouse`" |
| `f"x = {x}  y = {y} ..."` | Texto com valores dentro: o que está entre `{ }` é trocado pelo valor. É o `%d` do `printf` |

Rode e clique em vários lugares:

```bash
python3 clicar.py
```

Resultados do teste:

| Onde cliquei | Resultado | Por quê |
|---|---|---|
| Meio do molde da baia 1 | `x = 120  y = 105   B = 43  G = 43  R = 192` | Vermelho: R alto |
| Meio do molde da baia 2 | `x = 275  y = 100   B = 185  G = 94  R = 35` | Azul: B alto |
| Bancada, canto de baixo | `x = 600  y = 450   B = 155  G = 162  R = 171` | Os três parecidos: é cinza |
| Fita da baia | `x = 55  y = 170   B = 54  G = 52  R = 57` | Os três baixos e parecidos: cinza escuro |

## Passo 5: tirar fotos da sua bancada

As imagens de exemplo servem para aprender, mas a prova é com a **sua** câmera. Monte a bancada,
prenda a webcam olhando para ela e tire fotos com o app **Câmera** do Windows:

- a bancada **vazia**;
- com moldes em várias baias (e algumas baias vazias);
- com um objeto qualquer que não seja molde (uma tampa, uma peça, um estojo);
- com o cartão do QR code.

**Não mexa na câmera entre uma foto e outra**, e não mude a luz. Depois copie as fotos para a pasta
do curso. O app Câmera costuma salvar em `Imagens\Álbum da Câmera` (no disco, `Pictures\Camera Roll`):

```bash
cp "/mnt/c/Users/SEU_USUARIO/Pictures/Camera Roll/"*.jpg ~/studica_ws/visao/imagens/
```

Troque `SEU_USUARIO` pelo seu usuário do Windows (`ls /mnt/c/Users/` mostra). Se as suas Imagens
estiverem no OneDrive, o caminho começa com `/mnt/c/Users/SEU_USUARIO/OneDrive/`.

Para abrir uma foto sua, troque o nome do arquivo no `imread`. Na lição 10 você vai poder salvar
fotos direto do programa, com uma tecla.

**Pronto: lição concluída.**

---

## O limite desta lição: a cor muda com a luz

Abra a `iluminacao_ruim.png` no `clicar.py` e clique no mesmo molde vermelho:

| Imagem | Pixel em x=120, y=105 |
|---|---|
| `moldes_1.png` | B = 43, G = 43, **R = 192** |
| `iluminacao_ruim.png` | B = 19, G = 27, **R = 125** |

É o mesmo molde, mas com luz fraca **os três números caíram**. Se o seu programa disser "vermelho é
R maior que 150", ele funciona numa foto e falha na outra. A lição 2 resolve isso com outro jeito de
descrever a cor, o **HSV**, em que a luz mexe bem menos no número que diz qual é a cor.

---

## Para experimentar

- **Linha e coluna trocadas:** troque `imagem[105, 120]` por `imagem[600, 100]`. Dá
  `IndexError: index 600 is out of bounds for axis 0 with size 480`: o primeiro número é a
  **linha** (y), e a imagem só tem 480 linhas.
- **Recortar um pedaço:** `pedaco = imagem[40:170, 55:185]` pega as linhas 40 a 169 e as colunas 55
  a 184, que é a baia 1. Mostre com `cv2.imshow("Baia 1", pedaco)`. De novo: **y primeiro**.
- **Salvar o recorte:** `cv2.imwrite("imagens/baia_1.png", pedaco)`.
- **Clicar nas suas fotos:** troque o nome da imagem no `clicar.py` e veja os números da sua
  bancada, dos seus moldes e da sua fita.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `Não achei a imagem...` | Você não está na pasta `visao`, ou o nome do arquivo está errado. Rode `cd ~/studica_ws/visao` e `ls imagens` |
| `ModuleNotFoundError: No module named 'cv2'` | Faltou o passo 1: `sudo apt install -y python3-opencv` |
| `IndentationError` | Os espaços no começo das linhas estão errados. Use sempre 4 espaços (o VS Code faz isso com o Tab) |
| `cv2.error: ... (-215:Assertion failed) !_src.empty()` | O `imread` não achou a imagem e você usou ela mesmo assim (veja a primeira linha da tabela) |
| O programa "travou" | Ele está esperando uma tecla: **clique na janela da imagem** e aperte qualquer tecla. Tecla apertada no terminal não conta |
| A janela não aparece | É o mesmo problema do RViz: no PowerShell, `wsl --shutdown`, e abra o Ubuntu de novo |
