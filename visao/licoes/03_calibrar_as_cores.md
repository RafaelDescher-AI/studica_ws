# Lição 3: calibrar as cores com barrinhas

**Objetivo:** fazer uma ferramenta com 6 barrinhas (H, S e V mínimo e máximo) que mostra a máscara
**na hora** enquanto você mexe. Com ela você acha a faixa certa de cada cor para a **sua** câmera e a
**sua** luz, em vez de chutar.

**Antes de começar:** a [lição 2](02_separar_uma_cor.md) precisa estar feita.

---

## O que você precisa saber antes

### Por que calibrar

No fim da lição 2, a mesma faixa do azul pegou 15 441 pixels numa foto e 12 701 na outra, porque a
luz mudou. Na prova vai ser igual: a luz do lugar da competição **não é** a da sua casa. Calibrar
as cores **no lugar da prova** é uma das primeiras coisas a fazer quando você chega lá.

### Como achar a faixa de uma cor

Comece com tudo aberto (H de 0 a 179, S e V de 0 a 255): a máscara mostra a imagem inteira. Depois:

1. **H:** feche o H min e o H max até sobrar só a cor que você quer. Use a tabela da lição 2 como
   ponto de partida.
2. **S min:** suba até a bancada e a fita sumirem (elas são cinza, S baixo).
3. **V min:** desça até as partes escuras do molde (a face da frente, as sombras) aparecerem, mas sem
   trazer de volta a fita escura.
4. Deixe **uma folga**: se o molde aparece com H de 100 a 112, use 95 a 120. A luz vai variar um pouco.

O objetivo é: **o molde inteiro branco, e nenhum pontinho branco fora dele**.

### Escolher a imagem sem mudar o código: `sys.argv`

Até agora o nome da imagem estava escrito no código. Para calibrar várias fotos, é melhor passar o
nome no comando:

```bash
python3 calibrar.py imagens/iluminacao_ruim.png
```

Em Python, `sys.argv` é a lista com as palavras do comando: `sys.argv[0]` é o nome do programa e
`sys.argv[1]` é a primeira coisa depois dele. É o mesmo `argv` do `main(int argc, char ** argv)` do
C++. A partir de agora, os programas do curso usam isso.

### Barrinhas no OpenCV

O `cv2.createTrackbar` põe uma barrinha numa janela, e o `cv2.getTrackbarPos` lê o valor dela. O
programa fica num `while`: lê as barrinhas, refaz a máscara e mostra, de novo e de novo, umas 30
vezes por segundo. É o mesmo jeito do teclado da lição 7 de ROS.

---

## Passo 1: escrever o `calibrar.py`

```python
import sys
import cv2

# qual imagem calibrar: a que vier depois do nome do programa, ou a moldes_1
arquivo = "imagens/moldes_1.png"
if len(sys.argv) > 1:
    arquivo = sys.argv[1]

imagem = cv2.imread(arquivo)
hsv = cv2.cvtColor(imagem, cv2.COLOR_BGR2HSV)


def nada(valor):
    pass  # o OpenCV exige uma função aqui, mas lemos as barrinhas no loop


cv2.namedWindow("Calibrar")
cv2.createTrackbar("H min", "Calibrar", 0, 179, nada)
cv2.createTrackbar("H max", "Calibrar", 179, 179, nada)
cv2.createTrackbar("S min", "Calibrar", 0, 255, nada)
cv2.createTrackbar("S max", "Calibrar", 255, 255, nada)
cv2.createTrackbar("V min", "Calibrar", 0, 255, nada)
cv2.createTrackbar("V max", "Calibrar", 255, 255, nada)

print("Mexa nas barrinhas. P = mostrar os valores, Q = sair")
while True:
    h_min = cv2.getTrackbarPos("H min", "Calibrar")
    h_max = cv2.getTrackbarPos("H max", "Calibrar")
    s_min = cv2.getTrackbarPos("S min", "Calibrar")
    s_max = cv2.getTrackbarPos("S max", "Calibrar")
    v_min = cv2.getTrackbarPos("V min", "Calibrar")
    v_max = cv2.getTrackbarPos("V max", "Calibrar")

    mascara = cv2.inRange(hsv, (h_min, s_min, v_min), (h_max, s_max, v_max))
    so_a_cor = cv2.bitwise_and(imagem, imagem, mask=mascara)  # apaga o que não é da cor
    cv2.imshow("Calibrar", so_a_cor)

    tecla = cv2.waitKey(30) & 0xFF
    if tecla == ord("p"):
        print(f"(({h_min}, {s_min}, {v_min}), ({h_max}, {s_max}, {v_max}))   pixels: {cv2.countNonZero(mascara)}")
    if tecla == ord("q"):
        break

cv2.destroyAllWindows()
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `if len(sys.argv) > 1:` | Se veio alguma coisa depois do nome do programa, usa como nome da imagem |
| `def nada(valor): pass` | O `createTrackbar` exige uma função para chamar quando a barrinha mexe. Como lemos as barrinhas no loop, ela não faz nada (`pass` = "nada") |
| `cv2.createTrackbar("H min", "Calibrar", 0, 179, nada)` | Barrinha "H min" na janela "Calibrar", começando em 0, indo até 179 |
| `cv2.getTrackbarPos("H min", "Calibrar")` | Lê onde a barrinha está agora |
| `cv2.bitwise_and(imagem, imagem, mask=mascara)` | Mantém a cor original onde a máscara é branca e pinta de preto o resto. Assim você vê **o que** está sendo pego, não só um borrão branco |
| `cv2.waitKey(30) & 0xFF` | Espera até 30 ms por uma tecla e devolve qual foi. O `& 0xFF` pega só a parte que importa do número |
| `ord("p")` | O código da tecla P. Compara a tecla apertada com ele |
| `print(f"(({h_min}, ...")` | Escreve os valores **já no formato** de copiar e colar no código (lição 5) |

## Passo 2: calibrar o amarelo na luz ruim

```bash
python3 calibrar.py imagens/iluminacao_ruim.png
```

Comece pela faixa da tabela da lição 2. Ponha as barrinhas em **H 18 a 35, S min 100, V min 60** e
aperte **P** (com a janela selecionada):

```
((18, 100, 60), (35, 255, 255))   pixels: 14813
```

O molde amarelo tem uns 7 700 pixels, mas a máscara pegou o **dobro**. Olhe a janela: a bancada
inteira está coberta de **pontinhos amarelos**. Com a luz amarelada, a bancada ficou com S perto
de 110 e H perto de 15, colada no começo do amarelo, e o ruído da câmera joga parte dela para
dentro da faixa.

Agora suba o **S min para 140** (some o chuvisco) e desça o **V min para 30** (volta a face da
frente, que é escura). Aperte **P**:

```
((18, 140, 30), (35, 255, 255))   pixels: 7817
```

Um molde, limpo, inteiro.

## Passo 3: calibrar o azul na luz ruim

Coloque **H 95 a 130, S min 100, V min 60**, aperte **P**, depois mude para **S min 120, V min 30**
e aperte **P** de novo:

```
((95, 100, 60), (130, 255, 255))   pixels: 12701
((95, 120, 30), (130, 255, 255))   pixels: 14756
```

Com V min 60, a face da frente dos dois moldes azuis tinha sumido (ela é escura, V perto de 48).
Com V min 30, ela voltou.

## Passo 4: a tabela final

Fazendo o mesmo para as quatro cores, nas duas fotos, a tabela que funcionou bem nas duas foi esta.
Anote, ela vai para o código na lição 5:

| Cor | Baixo (H, S, V) | Alto (H, S, V) |
|---|---|---|
| vermelho (ponta 1) | (0, 120, 30) | (10, 255, 255) |
| vermelho (ponta 2) | (170, 120, 30) | (179, 255, 255) |
| amarelo | (18, 140, 30) | (35, 255, 255) |
| verde | (40, 120, 30) | (85, 255, 255) |
| azul | (95, 120, 30) | (130, 255, 255) |

Pixels de cada cor com essa tabela (resultado do teste):

| Imagem | vermelho | amarelo | verde | azul |
|---|---|---|---|---|
| `moldes_1.png` | 7 720 | 7 734 | 7 378 | 15 412 |
| `iluminacao_ruim.png` | 7 948 | 7 817 | 7 700 | 14 756 |

Quase igual nas duas fotos, mesmo com a luz bem diferente.

**Pronto: lição concluída.**

---

## O limite desta lição: a faixa vale para aquela luz

A tabela funciona nessas duas fotos. Com a sua câmera, os números vão ser outros, e na prova,
outros de novo. Sempre que mudar a câmera, a luz ou o lugar: **calibre de novo**. Duas coisas
ajudam muito:

- **Luz forte e por igual**, sem sol batendo de um lado só. Luz fraca deixa tudo com V baixo e
  cores "lavadas".
- **Webcam com ajuste automático desligado**, se der. Muitas webcams mudam o brilho e o balanço de
  branco sozinhas, e a cor muda **enquanto** você calibra. A lição 10 volta nisso.

---

## Para experimentar

- **O H mínimo errado do amarelo:** na `iluminacao_ruim.png`, coloque **H min 15** (S min 100,
  V min 60). No teste, deu **202 490** pixels: a bancada **inteira** virou amarelo. Três números do H
  fazem toda a diferença quando a bancada está colada na faixa.
- **Calibre as suas fotos:** passe o nome de uma foto sua no comando e monte a **sua** tabela, cor
  por cor. Anote junto a hora e a luz (lâmpada, janela).
- **Começar nos valores da tabela:** em vez de 0 e 179, mude o terceiro número de cada
  `createTrackbar` para começar já perto da cor que você vai calibrar.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| Apertar P ou Q não faz nada | A tecla tem que ser apertada com a **janela** da imagem selecionada, não o terminal. Clique na janela primeiro |
| `NoneType` ... `cvtColor` | O nome da imagem passado no comando está errado. Confira com `ls imagens` |
| As barrinhas não aparecem | Às vezes ficam escondidas em cima da imagem: aumente a janela. Se continuar, feche e abra de novo |
| A janela fica muito grande | É normal com 6 barrinhas. Arraste para o canto da tela |
| Não acho uma faixa que pegue o molde todo sem pegar a bancada | A luz está ruim demais (V muito baixo ou cor muito "lavada"). Melhore a luz antes de insistir nos números |
