# Lição 9: objeto novo, sozinho e junto com moldes

**Objetivo:** achar na bancada um **objeto que não é molde** (uma peça, uma ferramenta, qualquer
coisa) e dizer onde ele está, tanto **sozinho** quanto **junto com moldes**, inclusive encostado em
um deles.

**Antes de começar:** a [lição 5](05_todas_as_cores_e_a_contagem.md) precisa estar feita (o
`achar_moldes`). A [lição 6](06_baias_vazias_ou_ocupadas.md) ajuda no "Para experimentar".

---

## O que você precisa saber antes

### O problema: o objeto novo não tem cor conhecida

Até agora, o programa procurava **cores** que ele conhecia. Mas o objeto novo pode ser de qualquer
cor: preto, cinza, branco, transparente. Não dá para calibrar uma cor para "qualquer coisa".

### A ideia: comparar com a bancada vazia

A câmera é fixa. Então, se você tiver uma foto da bancada **vazia**, tudo o que estiver **diferente**
dela é coisa que alguém colocou ali: moldes **ou** objetos novos.

```
  foto de agora      -    bancada vazia     =    o que mudou
 ┌─────────────┐        ┌─────────────┐        ┌─────────────┐
 │ ■   ■   ●   │        │             │        │ █   █   █   │
 │ ■   ■       │   -    │             │   =    │ █   █       │
 └─────────────┘        └─────────────┘        └─────────────┘
```

Depois, basta **apagar o que já sabemos que é molde** (o `achar_moldes` encontra). O que sobrar é
objeto novo:

```
   o que mudou     -     os moldes      =     objeto novo
 ┌─────────────┐        ┌─────────────┐        ┌─────────────┐
 │ █   █   █   │        │ █   █       │        │         █   │
 │ █   █       │   -    │ █   █       │   =    │             │
 └─────────────┘        └─────────────┘        └─────────────┘
```

### As ferramentas

| Ferramenta | O que faz |
|---|---|
| `cv2.absdiff(a, b)` | Diferença entre duas imagens, pixel a pixel, sempre positiva. Pixel igual nas duas: 0. Muito diferente: perto de 255 |
| `diferenca.max(axis=2)` | De cada pixel, pega o **maior** dos três (B, G ou R). Assim, um pixel que mudou muito em uma cor só já conta |
| `cv2.threshold(img, 50, 255, cv2.THRESH_BINARY)` | Vira máscara: acima de 50 fica branco, o resto preto. É o `inRange` de um número só |
| `cv2.drawContours(mascara, [contorno], -1, 0, -1)` | Pinta o contorno de um molde **de preto** (cor 0) e **cheio** (o último `-1`) na máscara: apaga o molde |
| `cv2.morphologyEx(..., cv2.MORPH_OPEN, quadrado)` | "Abrir": apaga tudo o que é **mais fino** que o quadrado. Some com bordinhas e pontinhos |
| `cv2.morphologyEx(..., cv2.MORPH_CLOSE, quadrado)` | "Fechar": tapa buracos e frestas **menores** que o quadrado. Junta pedaços que estão quase encostando |

Por que o `max` em vez de transformar em cinza: um molde **amarelo** em cima da bancada bege muda
muito no azul (B), mas quase nada no verde e no vermelho. Transformando em cinza, a média fica baixa e
ele quase some. Pegando o maior dos três, ele aparece.

---

## Passo 1: guardar o contorno de cada molde

Para apagar os moldes da máscara, a lista de moldes precisa ter o **contorno** de cada um. No
`bancada.py`, dentro do `achar_moldes`, acrescente **uma linha** no dicionário do molde:

```python
            molde = {
                "cor": nome,
                "x": int(m["m10"] / m["m00"]),
                "y": int(m["m01"] / m["m00"]),
                "area": area,
                "caixa": cv2.boundingRect(contorno),  # (x, y, largura, altura)
                "contorno": contorno,                 # NOVO: a borda do molde (lição 9)
            }
```

Um dicionário guarda qualquer coisa, até uma lista de pontos como o contorno.

## Passo 2: a função `achar_objetos_novos` no `bancada.py`

No **fim** do `bancada.py`, acrescente:

```python


LIMITE_DIFERENCA = 50     # quanto um pixel tem que mudar (0 a 255) para contar como "mudou"
AREA_MINIMA_OBJETO = 800  # pixels. Menor que isso é sujeira


# acha o que mudou em relação à bancada vazia e não é um dos moldes já encontrados
def achar_objetos_novos(imagem, vazia, moldes):
    # 1. o que mudou: a maior diferença entre B, G e R de cada pixel
    diferenca = cv2.absdiff(imagem, vazia)
    mudou = diferenca.max(axis=2)
    _, mascara = cv2.threshold(mudou, LIMITE_DIFERENCA, 255, cv2.THRESH_BINARY)

    # 2. pinta de preto o lugar de cada molde: o que sobrar não é molde
    for molde in moldes:
        cv2.drawContours(mascara, [molde["contorno"]], -1, 0, -1)

    # 3. apaga as sobras finas (a borda dos moldes, pontinhos)
    quadrado = cv2.getStructuringElement(cv2.MORPH_RECT, (7, 7))
    mascara = cv2.morphologyEx(mascara, cv2.MORPH_OPEN, quadrado)

    # 4. o que sobrou e é grande o bastante é objeto novo
    objetos = []
    contornos, _ = cv2.findContours(mascara, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    for contorno in contornos:
        area = cv2.contourArea(contorno)
        if area < AREA_MINIMA_OBJETO:
            continue
        m = cv2.moments(contorno)
        objetos.append({
            "x": int(m["m10"] / m["m00"]),
            "y": int(m["m01"] / m["m00"]),
            "area": area,
            "caixa": cv2.boundingRect(contorno),
        })
    return objetos
```

### Como a função funciona

| Parte | O que faz |
|---|---|
| `LIMITE_DIFERENCA = 50` | O ruído da câmera muda os pixels uns 10 ou 20 pontos de uma foto para outra, mesmo sem nada mudar. Acima de 50 é mudança de verdade |
| `cv2.absdiff(imagem, vazia)` | As duas imagens precisam ter **o mesmo tamanho**: mesma câmera, mesma resolução |
| `_, mascara = cv2.threshold(...)` | O `threshold` devolve duas coisas; a primeira não usamos |
| O `for molde in moldes:` | Apaga cada molde da máscara. O `[ ]` em volta do contorno é porque o `drawContours` espera uma **lista** de contornos |
| `MORPH_OPEN` com quadrado de 7 × 7 | A borda de cada molde é meio borrada: não entra na cor do molde (fica fora do contorno), mas mudou em relação à bancada. Sobra um "anel" fino em volta de cada molde. O `OPEN` apaga tudo o que tem menos de 7 pixels de largura, e o anel some |
| O resto | É a lição 4 de novo: contornos, área mínima, centro |

## Passo 3: o programa `objeto_novo.py`

```python
import sys
import cv2

from bancada import achar_moldes, achar_objetos_novos, desenhar_moldes

arquivo = "imagens/objeto_novo_com_moldes.png"
if len(sys.argv) > 1:
    arquivo = sys.argv[1]
imagem = cv2.imread(arquivo)
vazia = cv2.imread("imagens/bancada_vazia.png")  # foto da bancada sem nada, mesma câmera e mesma luz

moldes = achar_moldes(imagem)
objetos = achar_objetos_novos(imagem, vazia, moldes)

print("Moldes:", len(moldes))
print("Objetos novos:", len(objetos))
for objeto in objetos:
    print(f"  objeto novo em x={objeto['x']}, y={objeto['y']}  área={objeto['area']:.0f}")

desenhar_moldes(imagem, moldes)
for objeto in objetos:
    x, y, w, h = objeto["caixa"]
    cv2.rectangle(imagem, (x, y), (x + w, y + h), (255, 0, 255), 2)
    cv2.putText(imagem, "objeto novo", (x, y - 6), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 0, 255), 2)

cv2.imshow("Objeto novo", imagem)
cv2.waitKey(0)
cv2.destroyAllWindows()
```

O objeto novo aparece num retângulo **roxo** (255, 0, 255 em BGR), para não confundir com nenhum
molde.

## Passo 4: rodar sozinho e junto com moldes

```bash
python3 objeto_novo.py imagens/objeto_novo_sozinho.png
```

```
Moldes: 0
Objetos novos: 1
  objeto novo em x=279, y=254  área=4406
```

```bash
python3 objeto_novo.py
```

```
Moldes: 5
Objetos novos: 1
  objeto novo em x=429, y=115  área=4486
```

Os dois casos da prova: **sozinho** (na baia 5) e **junto com moldes** (na baia 3, com os 5 moldes
em volta). E nas fotos só com moldes (`moldes_1.png` e `moldes_2.png`), o resultado é
`Objetos novos: 0`: o `OPEN` apagou os anéis em volta dos moldes.

## Passo 5: o objeto encostado num molde

```bash
python3 objeto_novo.py imagens/objeto_novo_encostado.png
```

```
Moldes: 5
Objetos novos: 2
  objeto novo em x=411, y=306  área=1249
  objeto novo em x=361, y=323  área=2353
```

Só tem **um** objeto, mas o programa achou **dois**. Olhe a janela: o objeto foi cortado em dois
pedaços, a parte redonda e o cabo. O cabo passa **por cima da fita preta** da baia 6. A fita é
escura, o cabo também, e ali a diferença para a bancada vazia (que também tinha a fita) é quase
zero. A máscara fica com uma **fresta** bem no meio do objeto.

A solução é o `CLOSE`, que **tapa frestas** menores que o quadrado. No `achar_objetos_novos`, logo
depois do `OPEN`, acrescente:

```python
    # ...e junta os pedaços de um mesmo objeto que ficaram separados
    quadrado_grande = cv2.getStructuringElement(cv2.MORPH_RECT, (15, 15))
    mascara = cv2.morphologyEx(mascara, cv2.MORPH_CLOSE, quadrado_grande)
```

Rode de novo:

```
Moldes: 5
Objetos novos: 1
  objeto novo em x=374, y=316  área=4347
```

Um objeto só, inteiro, mesmo encostado no molde azul. E as outras fotos continuam certas (no teste:
sozinho em `x=280, y=254`, com moldes em `x=429, y=116`, e zero objetos nas fotos só com moldes).

**Pronto: lição concluída.**

---

## O limite desta lição: a foto da bancada vazia precisa ser "igual"

Este método compara pixel com pixel. Tudo o que mudar na foto, mesmo sem ninguém colocar nada,
vira "objeto novo":

| O que mudou | O que acontece |
|---|---|
| **A luz** | Rode com a `iluminacao_ruim.png`: no teste, `objeto novo em x=319, y=239 área=306081`. A imagem **inteira** virou um objeto, porque a luz mudou tudo |
| **A câmera mexeu** um pouco | A fita das baias não bate mais com a da foto vazia, e cada fita vira um "objeto" fino |
| **Sombra** de uma pessoa ou do braço | A sombra vira objeto |
| **O cartão do QR code** | Rode com a `bancada_com_ordem.png`: o cartão aparece como objeto novo (no teste, área 21 528). Para o programa ele é mesmo uma coisa nova na bancada |

Por isso, na prova: **tire a foto da bancada vazia na hora, com a luz do lugar, e depois não mexa
na câmera**. A lição 10 tem uma tecla para isso.

Outro limite: um objeto novo **da mesma cor de um molde** é confundido com molde. Rode a
`objeto_novo_vermelho.png` (um cilindro vermelho na baia 3): o programa diz `Moldes: 6` e
`Objetos novos: 0`. O "Para experimentar" resolve isso olhando o **formato**.

---

## Para experimentar

- **Molde tem que ser um bloco:** visto de cima, o molde é quase um retângulo cheio; o cilindro é
  redondo. O `cv2.minAreaRect` dá o menor retângulo (até girado) em volta do contorno. Num retângulo
  cheio, a área do contorno é quase igual à do retângulo; num círculo, é bem menor. No `achar_moldes`,
  acrescente as três linhas marcadas com `NOVO`, entre o `if` da área mínima e o `moments` (com a
  mesma indentação deles):

  ```python
            if area < AREA_MINIMA:
                continue
            _, (lado1, lado2), _ = cv2.minAreaRect(contorno)  # NOVO
            if area / (lado1 * lado2) < 0.9:                   # NOVO
                continue  # NOVO: não é um bloco, deixa para o achar_objetos_novos
            m = cv2.moments(contorno)
  ```

  No teste, os moldes deram entre **0,95 e 0,98** e o cilindro vermelho deu **0,81**. Com essa linha,
  a `objeto_novo_vermelho.png` passa a dar `Moldes: 5` e `objeto novo em x=440, y=103`. Como o
  `achar_objetos_novos` só apaga os moldes **aceitos**, o cilindro sobra na máscara e vira objeto novo.
- **Baia ocupada por objeto novo:** o `molde_na_baia` da lição 6 só olha `"x"` e `"y"`, e os objetos
  também têm `"x"` e `"y"`. Então `molde_na_baia(objetos, baia)` funciona com objetos! No `baias.py`,
  se a baia não tiver molde, teste se tem objeto novo, e escreva `ocupada (objeto novo)`. No teste,
  a `objeto_novo_com_moldes.png` dá `Baia 3: ocupada (objeto novo)`.
- **Ignorar o cartão do QR code:** use o `ler_qrcode` e descarte o objeto novo cujo centro estiver
  dentro dos cantos do QR code (dica: o `cv2.boundingRect(cantos)` dá o retângulo do QR code).
- **Ver as máscaras:** mostre a `mascara` com `cv2.imshow` depois de cada passo (antes de apagar os
  moldes, depois do `OPEN`, depois do `CLOSE`) para entender o que cada um faz. Para isso, coloque os
  `imshow` dentro da função, só enquanto estiver estudando.
- **Mexer nos números:** teste o `LIMITE_DIFERENCA` em 20 e em 100, e o quadrado do `CLOSE` em 5 e em
  41. O que dá errado em cada caso?

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `KeyError: 'contorno'` | Faltou o Passo 1: a linha `"contorno": contorno` no `achar_moldes` |
| `cv2.error: ... absdiff` (tamanhos diferentes) | A foto da bancada vazia não tem o mesmo tamanho da foto de agora. As duas têm que ser da **mesma câmera, na mesma resolução** |
| A imagem inteira vira um objeto novo | A luz mudou ou a câmera mexeu desde a foto da bancada vazia. Tire a foto vazia de novo |
| Cada molde tem um "objeto novo" fino em volta | O `OPEN` não deu conta do anel. Aumente o quadrado do `OPEN` (9 × 9) ou calibre melhor as cores para o molde inteiro entrar na máscara |
| Um objeto vira dois ou três | Frestas na máscara (fita, reflexo, partes da mesma cor da bancada). Aumente o quadrado do `CLOSE` |
| Dois objetos perto um do outro viram um só | O `CLOSE` grande demais juntou os dois. Diminua o quadrado |
| Um objeto branco ou bege não aparece | Ele é parecido demais com a bancada: a diferença fica abaixo do `LIMITE_DIFERENCA`. Baixe o limite com cuidado, ou use um fundo de outra cor |
