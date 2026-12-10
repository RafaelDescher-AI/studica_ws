# Lição 2: separar uma cor (HSV e máscara)

**Objetivo:** fazer o programa separar **só o azul** da imagem: ele cria uma imagem preto e branco
(a **máscara**) em que branco é "é azul" e preto é "não é azul", e conta quantos pixels são azuis.

**Antes de começar:** a [lição 1](01_abrir_uma_imagem.md) precisa estar feita.

---

## O que você precisa saber antes

### O problema do BGR

Você viu no fim da lição 1: com luz fraca, o mesmo molde vermelho foi de `R = 192` para `R = 125`.
No BGR, **a cor e a claridade estão misturadas** nos três números. Mudou a luz, mudam os três.

### HSV: separar "qual cor" de "quão clara"

O **HSV** descreve a mesma cor com outros três números:

| Letra | Nome | O que é | No OpenCV vai de |
|---|---|---|---|
| **H** | matiz (*hue*) | **qual** é a cor: vermelho, amarelo, verde, azul... | 0 a 179 |
| **S** | saturação | quão **viva** é a cor. 0 = cinza, 255 = cor pura | 0 a 255 |
| **V** | valor (brilho) | quão **clara**. 0 = preto, 255 = bem claro | 0 a 255 |

A grande vantagem: **quando a luz muda, quem mais muda é o V**. O H, que diz qual é a cor, quase
não mexe. No teste, o mesmo molde azul nas duas fotos:

| Imagem | BGR | HSV |
|---|---|---|
| `moldes_1.png` | 185, 94, 35 | H = **108**, S = 207, V = 185 |
| `iluminacao_ruim.png` | 76, 52, 21 | H = **103**, S = 185, V = 76 |

No BGR, todos os números mudaram muito. No HSV, o H foi de 108 para 103: continua "azul".

### O H é um círculo (de novo ele)

O H é um ângulo, igual ao círculo trigonométrico da lição 4 de ROS. As cores ficam em volta dele:

```
                 amarelo (~25)
                    ╱    ╲
   vermelho (0 e 179)      verde (~60)
                    ╲    ╱
                 azul (~110)
```

Num círculo de verdade o ângulo vai de 0° a 360°, mas um pixel do OpenCV só guarda números até 255.
Por isso o OpenCV usa **a metade**: H vai de 0 a 179 (ou seja, 90° vira 45).

| Cor | H no OpenCV (aproximado) |
|---|---|
| vermelho | perto de **0** e perto de **179** (as duas pontas!) |
| amarelo | 20 a 35 |
| verde | 40 a 85 |
| azul | 95 a 130 |

**O vermelho fica nas duas pontas do círculo**: ele começa no 0 e "dá a volta" até o 179, como o
ângulo que pulava de 3,14 para -3,14 no `/sim/pose`. Por isso o vermelho precisa de **duas faixas**.
Você vai ver isso no "Para experimentar".

### A máscara

O `cv2.inRange(hsv, baixo, alto)` olha cada pixel e pergunta: "o H, o S **e** o V estão todos entre o
`baixo` e o `alto`?". Se sim, o pixel vira **branco** (255). Se não, **preto** (0). O resultado é
uma imagem preto e branco do mesmo tamanho: a **máscara**.

```
 imagem              máscara do azul
 ┌──────────┐        ┌──────────┐
 │ ■  ■     │        │    █     │   █ = branco (é azul)
 │ ■  ■  ■  │   ──►  │       █  │     = preto (não é)
 └──────────┘        └──────────┘
```

Por que o S e o V também têm limite: um pixel **cinza** (S baixo) pode ter qualquer H, porque cinza
não tem cor. Exigir `S >= 100` tira a bancada e a fita. Exigir `V >= 60` tira o que é quase preto.

---

## Passo 1: escrever o `separar_cor.py`

Na pasta `~/studica_ws/visao`, crie `separar_cor.py`:

```python
import cv2

imagem = cv2.imread("imagens/moldes_1.png")

# BGR -> HSV: H = cor (matiz), S = quão "viva" é a cor, V = quão clara
hsv = cv2.cvtColor(imagem, cv2.COLOR_BGR2HSV)

# faixa do azul: H de 95 a 130, S de 100 a 255, V de 60 a 255
azul_baixo = (95, 100, 60)
azul_alto = (130, 255, 255)
mascara = cv2.inRange(hsv, azul_baixo, azul_alto)  # branco = azul, preto = resto

pixels_azuis = cv2.countNonZero(mascara)
print("Pixels azuis:", pixels_azuis)

cv2.imshow("Bancada", imagem)
cv2.imshow("Mascara do azul", mascara)
cv2.waitKey(0)
cv2.destroyAllWindows()
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `cv2.cvtColor(imagem, cv2.COLOR_BGR2HSV)` | Converte cada pixel de B, G, R para H, S, V. A imagem continua do mesmo tamanho |
| `azul_baixo = (95, 100, 60)` | Uma **tupla**: três números juntos, entre parênteses, na ordem H, S, V. É o mínimo de cada um |
| `cv2.inRange(hsv, azul_baixo, azul_alto)` | Cria a máscara: branco onde os três estão dentro da faixa |
| `cv2.countNonZero(mascara)` | Conta os pixels brancos, ou seja, quantos pixels são azuis |
| Dois `cv2.imshow` com nomes diferentes | Abre duas janelas, uma do lado da outra |

## Passo 2: rodar

```bash
python3 separar_cor.py
```

Resultado do teste:

```
Pixels azuis: 15441
```

Abrem duas janelas. Na da máscara aparecem **dois quadrados brancos**: os moldes azuis das baias 2
e 6. Todo o resto está preto: a bancada, a fita e os outros moldes.

**Confira a conta:** visto de cima, um molde ocupa uns 80 × 80 pixels de topo mais uns 80 × 14 da
face da frente, ou seja, perto de 7 500 pixels. Dois moldes: cerca de 15 000. Bate com o 15 441.

**Pronto: lição concluída.**

---

## O limite desta lição: os números da faixa foram chutados

Os valores `(95, 100, 60)` e `(130, 255, 255)` vieram de uma tabela, não da **sua** câmera. Rode o
mesmo programa com a `iluminacao_ruim.png` (troque o nome no `imread`):

| Imagem | Pixels azuis |
|---|---|
| `moldes_1.png` | 15 441 |
| `iluminacao_ruim.png` | 12 701 |

Na luz ruim, sumiram uns 2 700 pixels. Olhe a máscara: **a face da frente dos moldes sumiu**. Ela é
mais escura, e o V dela ficou abaixo de 60. Com a sua webcam e a sua luz vai acontecer algo
parecido. A lição 3 faz uma ferramenta para achar os números certos olhando a máscara ao vivo.

---

## Para experimentar

- **Outras cores:** troque a faixa e veja a máscara de cada uma. Amarelo: `(18, 100, 60)` a
  `(35, 255, 255)`. Verde: `(40, 100, 60)` a `(85, 255, 255)`.
- **O vermelho e as duas pontas:** teste o vermelho só com `(0, 100, 60)` a `(10, 255, 255)`. No
  teste deu **6 746** pixels, e a máscara ficou com **buraquinhos pretos** no molde. Agora teste só a
  outra ponta, `(170, 100, 60)` a `(179, 255, 255)`: deu **984**. Os dois juntos dão uns 7 700, o
  molde inteiro. O vermelho do molde fica bem no 0, e o ruído da câmera joga alguns pixels para o
  179. Para juntar as duas máscaras numa só:

  ```python
  parte1 = cv2.inRange(hsv, (0, 100, 60), (10, 255, 255))
  parte2 = cv2.inRange(hsv, (170, 100, 60), (179, 255, 255))
  mascara = cv2.bitwise_or(parte1, parte2)  # branco se estiver branco em qualquer uma
  ```

- **Tirar o limite do S:** troque o `100` do S por `0`. No azul quase nada muda (no teste, de 15 441
  para 16 138), porque o H da bancada é perto de 15, longe do azul. Mas no amarelo, que fica
  colado nesse 15, um pedaço enorme da bancada vira "amarelo": no teste, de 7 754 para **59 625**
  pixels. O S é o que separa **cor** de **cinza**.
- **Ver só a cor:** `so_azul = cv2.bitwise_and(imagem, imagem, mask=mascara)` mantém a imagem colorida
  onde a máscara é branca e pinta o resto de preto. Mostre com `imshow`.
- **Na sua foto:** troque a imagem por uma foto da sua bancada e veja se a faixa do azul pega o seu
  molde azul.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| A máscara está toda preta | A faixa não pega nada. Confira se o `baixo` está mesmo menor que o `alto` nos três números, e lembre que o H vai **até 179**, não 360 |
| A máscara está quase toda branca | A faixa está larga demais, ou o S mínimo está muito baixo e a bancada entrou |
| O vermelho fica cheio de buracos | Ele precisa das duas faixas (veja o "Para experimentar") |
| `cv2.error: ... inRange` | O `baixo` e o `alto` precisam ter 3 números cada, na ordem H, S, V |
| As cores da máscara parecem trocadas | Você usou `COLOR_RGB2HSV` em vez de `COLOR_BGR2HSV`. O OpenCV lê as fotos em BGR |
