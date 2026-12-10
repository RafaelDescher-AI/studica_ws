# Lição 6: baias, vazia ou ocupada

**Objetivo:** dizer, para cada baia da bancada, se ela está **vazia** ou **ocupada**, e por qual cor
de molde. Na imagem, cada baia aparece com um retângulo verde (vazia) ou vermelho (ocupada).

**Antes de começar:** a [lição 5](05_todas_as_cores_e_a_contagem.md) precisa estar feita (o
`bancada.py` e o `achar_moldes`). Você também vai usar o `clicar.py` da [lição 1](01_abrir_uma_imagem.md).

---

## O que você precisa saber antes

### A câmera é fixa, então as baias não mudam de lugar

Este é o ponto que deixa tudo simples: **a câmera não se mexe e a bancada não se mexe**. Então a
baia 1 aparece **sempre nos mesmos pixels** da imagem. Você mede uma vez onde fica cada baia, escreve
no código, e pronto.

Cada baia vira um retângulo: `(x, y, largura, altura)`, em pixels, igual ao que o `boundingRect`
devolve.

### Como medir as baias com o `clicar.py`

Abra a foto da bancada **vazia** no `clicar.py` e clique em dois cantos **de dentro** da fita de cada
baia: o de cima à esquerda e o de baixo à direita.

```
  (x1, y1) ●──────────┐
           │          │
           │  baia 1  │      largura = x2 - x1
           │          │      altura  = y2 - y1
           └──────────● (x2, y2)
```

Nas imagens de exemplo, os cliques na baia 1 deram `(55, 40)` e `(185, 170)`. Então a baia 1 é
`(55, 40, 130, 130)`. As seis baias têm o mesmo tamanho e estão a 160 pixels umas das outras.

### Quando uma baia está ocupada

Regra simples: **a baia está ocupada se o centro de algum molde estiver dentro do retângulo dela**.

```
 ┌──────────┐
 │  ┌────┐  │
 │  │ •  │  │   • = centro do molde (dentro da baia: ocupada)
 │  └────┘  │
 └──────────┘
```

Usar o **centro**, e não o retângulo inteiro do molde, tem uma vantagem: um molde meio torto ou um
pouco para fora da baia ainda conta como "naquela baia", e um molde **entre** duas baias conta só
para a baia onde está a maior parte dele.

---

## Passo 1: medir as suas baias

Para as imagens de exemplo, as medidas já estão no Passo 2. Para a **sua** bancada, abra a foto da
bancada vazia no `clicar.py` (troque o nome no `imread`) e anote os dois cantos de cada baia, nesta
ordem: 1, 2, 3, 4, 5, 6 (ou a numeração que a prova usar).

## Passo 2: acrescentar as baias no `bancada.py`

No **fim** do `bancada.py`, acrescente:

```python


# Cada baia: (x, y, largura, altura) em pixels, medidos com o clicar.py (lição 1).
# A câmera não pode sair do lugar: se ela mexer, tem que medir de novo.
BAIAS = [
    (55, 40, 130, 130),    # baia 1
    (215, 40, 130, 130),   # baia 2
    (375, 40, 130, 130),   # baia 3
    (55, 190, 130, 130),   # baia 4
    (215, 190, 130, 130),  # baia 5
    (375, 190, 130, 130),  # baia 6
]


# devolve o molde cujo centro está dentro da baia, ou None se a baia está vazia
def molde_na_baia(moldes, baia):
    bx, by, bw, bh = baia
    for molde in moldes:
        if bx <= molde["x"] <= bx + bw and by <= molde["y"] <= by + bh:
            return molde
    return None
```

| Linha | O que faz |
|---|---|
| `BAIAS = [ ... ]` | Uma lista com 6 retângulos, na ordem das baias. A baia 1 é `BAIAS[0]` (a lista começa no 0) |
| `bx, by, bw, bh = baia` | Separa o retângulo nos 4 números |
| `bx <= molde["x"] <= bx + bw` | "O x do centro está entre a borda esquerda e a direita?" Em Python dá para escrever a comparação dupla direto, como na matemática |
| `and` | "E" lógico. É o `&&` do C++ |
| `return molde` | Achou um molde dentro: devolve ele na hora (e o `for` para) |
| `return None` | Passou por todos e nenhum estava dentro: a baia está vazia |

## Passo 3: o programa `baias.py`

```python
import sys
import cv2

from bancada import BAIAS, achar_moldes, desenhar_moldes, molde_na_baia

arquivo = "imagens/moldes_1.png"
if len(sys.argv) > 1:
    arquivo = sys.argv[1]
imagem = cv2.imread(arquivo)

moldes = achar_moldes(imagem)
desenhar_moldes(imagem, moldes)

ocupadas = 0
for numero, baia in enumerate(BAIAS, start=1):
    molde = molde_na_baia(moldes, baia)
    if molde is None:
        texto = "vazia"
        cor = (0, 200, 0)  # verde
    else:
        texto = "ocupada (" + molde["cor"] + ")"
        cor = (0, 0, 255)  # vermelho
        ocupadas += 1
    print(f"Baia {numero}: {texto}")

    x, y, w, h = baia
    cv2.rectangle(imagem, (x, y), (x + w, y + h), cor, 2)
    cv2.putText(imagem, str(numero), (x + 5, y + h - 8), cv2.FONT_HERSHEY_SIMPLEX, 0.7, cor, 2)

print(f"Ocupadas: {ocupadas} de {len(BAIAS)}")
cv2.imshow("Baias", imagem)
cv2.waitKey(0)
cv2.destroyAllWindows()
```

| Linha | O que faz |
|---|---|
| `for numero, baia in enumerate(BAIAS, start=1):` | O `enumerate` dá, a cada volta, o **número** (começando em 1) e o **item** da lista. Assim você sabe que está na baia 1, 2, 3... sem contar na mão |
| `if molde is None:` | Em Python, para comparar com `None` usa-se `is`, e não `==` |
| `"ocupada (" + molde["cor"] + ")"` | Juntar textos com `+`, igual ao `std::string` |
| `str(numero)` | Transforma o número em texto, para o `putText` escrever |

## Passo 4: rodar

```bash
python3 baias.py
```

Resultado do teste:

```
Baia 1: ocupada (vermelho)
Baia 2: ocupada (azul)
Baia 3: vazia
Baia 4: ocupada (verde)
Baia 5: ocupada (amarelo)
Baia 6: ocupada (azul)
Ocupadas: 5 de 6
```

E a outra imagem:

```bash
python3 baias.py imagens/moldes_2.png
```

```
Baia 1: ocupada (azul)
Baia 2: vazia
Baia 3: ocupada (vermelho)
Baia 4: ocupada (vermelho)
Baia 5: vazia
Baia 6: ocupada (verde)
Ocupadas: 4 de 6
```

O molde amarelo da `moldes_2.png` está **fora** das baias: ele aparece desenhado na janela, mas não
ocupa nenhuma. Com a `bancada_vazia.png`, as 6 aparecem vazias.

**Pronto: lição concluída.**

---

## O limite desta lição: só enxerga moldes

Rode com a `objeto_novo_com_moldes.png`: tem um objeto escuro **dentro da baia 3**, e mesmo assim o
programa diz `Baia 3: vazia`. A regra só olha os **moldes**, e um objeto que não tem a cor de nenhum
molde é invisível para ela. A lição 9 resolve isso.

Outro limite: se a câmera mexer **um pouco** (alguém esbarrou), as medidas das baias ficam erradas,
e um molde na beirada pode "cair" na baia do lado. Prenda bem a câmera, e confira as baias desenhadas
na janela antes de confiar nos resultados.

---

## Para experimentar

- **Moldes fora de baia:** depois do `for` das baias, passe por cada molde e veja se ele está em
  alguma baia. Se não estiver em nenhuma, escreva `Fora das baias: amarelo em x=298, y=401`.
  Dica: um `for` dentro do outro, e uma variável `achou = False` que vira `True` quando encontra.
- **Duas coisas na mesma baia:** a `molde_na_baia` devolve só o **primeiro** molde que achar. Faça
  uma versão que conte quantos moldes estão na baia e avise se for mais de um.
- **Medir pelo programa:** em vez de digitar os números, faça um `clicar.py` que vai guardando os
  cliques numa lista e, a cada dois cliques, escreve a baia já no formato `(x, y, largura, altura)`.
- **Margem:** se os seus moldes ficam sempre perto da beirada da fita, aumente cada baia uns 10
  pixels para cada lado.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| Uma baia ocupada aparece "vazia" | O centro do molde está fora do retângulo dela. Olhe a janela: o retângulo da baia está no lugar certo? Se não, meça de novo |
| As baias aparecem deslocadas na janela | A câmera mexeu depois que você mediu, ou as medidas são de outra foto. Meça de novo com uma foto **desta** posição da câmera |
| `NameError: name 'BAIAS' is not defined` | Faltou colocar `BAIAS` no `from bancada import ...` |
| `TypeError` no `x, y, w, h = baia` | Algum item da lista `BAIAS` não tem 4 números. Confira as vírgulas e os parênteses |
| Os números das baias saem trocados | A ordem da lista `BAIAS` é a ordem dos números. Confira se a primeira linha é mesmo a baia 1 |
