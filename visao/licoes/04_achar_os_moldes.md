# Lição 4: achar os moldes de uma cor (contorno, centro e área)

**Objetivo:** transformar a máscara do azul em **moldes**: para cada mancha branca, achar onde ela
está (o centro, em x e y), o tamanho dela (a área) e desenhar um retângulo em volta. No fim, o
programa diz quantos moldes azuis tem na imagem.

**Antes de começar:** as lições [2](02_separar_uma_cor.md) e [3](03_calibrar_as_cores.md) precisam
estar feitas. Você vai usar a faixa do azul que achou na calibração.

---

## O que você precisa saber antes

### Da máscara para os moldes

A máscara da lição 2 sabe **quais pixels** são azuis, mas não sabe que eles formam **dois moldes**.
Para isso, o OpenCV procura as **manchas** brancas e devolve a **borda** de cada uma: o **contorno**.

```
 máscara                 contornos
 ┌──────────────┐        ┌──────────────┐
 │   ████       │        │   ┌──┐       │   2 manchas = 2 contornos
 │   ████  ████ │   ──►  │   └──┘  ┌──┐ │
 │         ████ │        │         └──┘ │
 └──────────────┘        └──────────────┘
```

Com o contorno de uma mancha, o OpenCV calcula:

| O quê | Função | Para que serve |
|---|---|---|
| Área | `cv2.contourArea(contorno)` | Quantos pixels a mancha tem. Separa molde (grande) de sujeira (pequena) |
| Retângulo em volta | `cv2.boundingRect(contorno)` | Devolve `x, y, largura, altura` do retângulo. Bom para desenhar |
| Centro | `cv2.moments(contorno)` | Os "momentos" são somas que dão o centro da mancha (veja abaixo) |

### O centro de uma mancha

O centro é a **média** da posição de todos os pixels da mancha: some o x de todos e divida pela
quantidade; faça o mesmo com o y. O `cv2.moments` já faz essas somas:

| Momento | O que é |
|---|---|
| `m00` | quantidade de pixels (a área) |
| `m10` | soma do x de todos os pixels |
| `m01` | soma do y de todos os pixels |

```
centro x = m10 / m00        centro y = m01 / m00
```

É a mesma ideia do "centro de massa" da física.

### Sujeira: a área mínima

Numa foto de verdade, a máscara quase sempre tem **pontinhos** brancos soltos: um reflexo, um fiapo
colorido, ruído da câmera. Cada pontinho vira um contorno. Um molde tem milhares de pixels; um
pontinho tem poucos. Então: **contorno com área menor que um limite é ignorado**.

---

## Passo 1: escrever o `achar_moldes.py`

Na pasta `~/studica_ws/visao`, crie `achar_moldes.py`. A faixa do azul é a da sua calibração (aqui,
a da tabela da lição 3):

```python
import cv2

AREA_MINIMA = 1500  # pixels. Manchas menores que isso são sujeira, não molde

imagem = cv2.imread("imagens/moldes_1.png")
hsv = cv2.cvtColor(imagem, cv2.COLOR_BGR2HSV)
mascara = cv2.inRange(hsv, (95, 120, 30), (130, 255, 255))  # azul (valores da lição 3)

# cada mancha branca da máscara vira um contorno (a borda dela)
contornos, _ = cv2.findContours(mascara, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
print("Manchas encontradas:", len(contornos))

quantidade = 0
for contorno in contornos:
    area = cv2.contourArea(contorno)
    if area < AREA_MINIMA:
        continue  # pula para a próxima mancha

    quantidade += 1
    x, y, w, h = cv2.boundingRect(contorno)  # retângulo em volta da mancha

    m = cv2.moments(contorno)  # "médias" da mancha, para achar o centro
    cx = int(m["m10"] / m["m00"])
    cy = int(m["m01"] / m["m00"])
    print(f"Molde azul {quantidade}: centro em x={cx}, y={cy}  área={area:.0f}")

    cv2.rectangle(imagem, (x, y), (x + w, y + h), (0, 255, 0), 2)
    cv2.circle(imagem, (cx, cy), 5, (0, 0, 255), -1)

print("Moldes azuis:", quantidade)
cv2.imshow("Moldes azuis", imagem)
cv2.waitKey(0)
cv2.destroyAllWindows()
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `AREA_MINIMA = 1500` | Em maiúsculas porque é uma constante: um número que não muda enquanto o programa roda. É o `const double` do C++ |
| `cv2.findContours(mascara, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)` | Acha as manchas. `RETR_EXTERNAL` = só a borda de fora (ignora buracos dentro da mancha). `CHAIN_APPROX_SIMPLE` = guarda só os cantos da borda, que é mais leve |
| `contornos, _ = ...` | O `findContours` devolve duas coisas. A segunda (a "hierarquia") não usamos: o `_` é o jeito de dizer "joga fora" |
| `for contorno in contornos:` | Passa por cada mancha, uma de cada vez |
| `continue` | Pula o resto do `for` e vai para a próxima mancha. Igual no C++ |
| `quantidade += 1` | Soma 1. Python não tem `quantidade++` |
| `m["m10"]` | O `moments` devolve um **dicionário**: os valores têm nomes em vez de posições. Lê-se "o valor chamado m10" |
| `int(...)` | O centro vem com casas decimais. O `int` corta, porque pixel é número inteiro |
| `cv2.rectangle(imagem, (x, y), (x + w, y + h), (0, 255, 0), 2)` | Desenha na imagem um retângulo do canto (x, y) até o canto oposto, em verde (BGR), com 2 pixels de espessura |
| `cv2.circle(imagem, (cx, cy), 5, (0, 0, 255), -1)` | Bolinha vermelha de raio 5 no centro. O `-1` quer dizer "pintada por dentro" |

## Passo 2: rodar

```bash
python3 achar_moldes.py
```

Resultado do teste:

```
Manchas encontradas: 2
Molde azul 1: centro em x=443, y=255  área=7534
Molde azul 2: centro em x=275, y=107  área=7532
Moldes azuis: 2
```

Na janela, os dois moldes azuis (baias 6 e 2) aparecem com um retângulo verde e uma bolinha
vermelha no centro.

**Três coisas para reparar:**

- **A ordem não é a das baias.** O `findContours` encontrou primeiro o molde de **baixo** (baia 6).
  Nunca conte com a ordem: se precisar de ordem, você mesmo ordena (lição 6).
- **A área bate com a conta da lição 2:** uns 7 500 pixels por molde.
- **O centro fica um pouco abaixo do meio do topo.** A mancha inclui a face da frente do molde, que
  aparece embaixo, e isso puxa a média uns 7 pixels para baixo. Para saber em que baia o molde está,
  não faz diferença.

**Pronto: lição concluída.**

---

## O limite desta lição: uma cor de cada vez

O programa só procura o azul. Para os outros moldes, você teria que copiar tudo e trocar a faixa,
quatro vezes (e o vermelho com duas faixas). A lição 5 resolve isso com uma **tabela de cores** e
uma função que procura todas de uma vez.

E a posição está em **pixels**, não em milímetros. Para dizer em que baia o molde está, pixel basta
(lição 6). Se a prova pedir milímetros, veja o "Para experimentar".

---

## Para experimentar

- **Outra imagem:** troque para `imagens/moldes_2.png`. No teste: só 1 molde azul, em `x=117, y=106`
  (baia 1), área 7 516.
- **Por que a área mínima existe:** use a faixa do amarelo **sem calibrar**, `(18, 100, 60)` a
  `(35, 255, 255)`, na `iluminacao_ruim.png`. No teste: `Manchas encontradas: 2994`, mas só
  **1** molde no fim (o texto ainda diz "azuis", mas é o amarelo). Os 2 993 pontinhos da bancada
  foram jogados fora pela área mínima.
- **Área mínima zero:** no mesmo teste, mude para `AREA_MINIMA = 0`. O programa **quebra** com
  `ZeroDivisionError: float division by zero`. Um pontinho de 1 pixel tem área 0, então `m00` é 0, e
  dividir por zero dá erro. Mais um motivo para a área mínima.
- **Escrever o número na imagem:**
  `cv2.putText(imagem, str(quantidade), (cx - 8, cy - 15), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (255, 255, 255), 2)`.
- **Posição em milímetros (aproximada):** com a câmera olhando de cima, o topo do molde (60 mm) mede
  uns 80 pixels nas imagens de exemplo. Então 1 mm ≈ 80 / 60 = 1,33 pixel, e
  `x_mm = cx / 1.33`. Meça o seu molde com o `clicar.py` para achar o seu número. Isso só vale se a
  câmera estiver bem de cima: inclinada, as coisas longe da câmera ficam menores.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `ZeroDivisionError: float division by zero` | Algum contorno tem área 0. A `AREA_MINIMA` tem que ser maior que zero, e o `if` com `continue` tem que vir **antes** do `moments` |
| `ValueError: not enough values to unpack` no `findContours` | Você está com o OpenCV 3, que devolve 3 coisas. Confira a versão (lição 1); no Ubuntu 22.04 é o 4.5.4 |
| `Moldes azuis: 0`, mas o molde aparece na foto | A faixa não pega o seu azul, ou a área mínima está alta demais. Olhe a máscara (lição 2) e calibre (lição 3) |
| Conta 2 moldes onde só tem 1 | A máscara "quebrou" o molde em dois pedaços, geralmente por um reflexo de luz no meio. Calibre o V mínimo e o S mínimo com essa foto |
| O retângulo aparece em outra cor | Lembre que a cor do `rectangle` é em **BGR**: `(0, 255, 0)` é verde, `(0, 0, 255)` é vermelho |
