# Lição 5: todas as cores de uma vez e a contagem

**Objetivo:** achar os moldes de **todas as cores** de uma vez e dizer, para cada um, a **cor** e a
**posição**, e no fim **quantos** tem de cada cor e no total. Essas são três das respostas que a prova
pede.

Para isso, você vai criar o arquivo `bancada.py`, com uma tabela de cores e as funções que se repetem.
Os próximos programas do curso vão usar esse arquivo.

**Antes de começar:** as lições [3](03_calibrar_as_cores.md) (a tabela de cores) e
[4](04_achar_os_moldes.md) (contornos, área e centro) precisam estar feitas.

---

## O que você precisa saber antes

### Dicionário: valores com nome

Na lição 4 você viu o `m["m10"]`. Isso é um **dicionário**: uma coleção em que cada valor tem um
nome (a **chave**). É parecido com a `struct Teclado` da lição 7 de ROS, mas os nomes são textos:

```python
molde = {"cor": "azul", "x": 275, "y": 107}
print(molde["cor"])   # azul
print(molde["x"])     # 275
```

Vamos usar dicionários de dois jeitos:

- **um molde** é um dicionário com `"cor"`, `"x"`, `"y"`, `"area"` e `"caixa"`;
- **a tabela de cores** é um dicionário em que a chave é o nome da cor e o valor é a lista de faixas.

### Lista: vários valores em fila

Uma **lista** é uma fila de valores entre colchetes: `[1, 2, 3]`. Começa vazia com `[]`, cresce com
`.append(...)`, e o tamanho é `len(lista)`. A função `achar_moldes` vai devolver uma **lista de
moldes**.

### Um arquivo usando outro: `import`

O `bancada.py` não é um programa que você roda: é uma "caixa de ferramentas". Os programas pegam o
que precisam dele assim:

```python
from bancada import CORES, achar_moldes, desenhar_moldes
```

É como o `#include` de um `.hpp` seu no C++. Os dois arquivos precisam estar **na mesma pasta**.

A vantagem é a mesma do `robo.yaml` da lição 10 de ROS: a tabela de cores fica **num lugar só**. Se
você recalibrar o azul, muda no `bancada.py` e todos os programas passam a usar o valor novo.

---

## Passo 1: criar o `bancada.py`

Na pasta `~/studica_ws/visao`, crie `bancada.py`. As faixas são as da sua calibração (aqui, a tabela
da lição 3):

```python
import cv2

AREA_MINIMA = 1500  # pixels. Manchas menores que isso são sujeira, não molde

# Faixas HSV de cada cor: (baixo, alto). Valores achados na lição 3.
# O vermelho fica nas duas pontas do círculo de cores, por isso tem duas faixas.
CORES = {
    "vermelho": [((0, 120, 30), (10, 255, 255)), ((170, 120, 30), (179, 255, 255))],
    "amarelo": [((18, 140, 30), (35, 255, 255))],
    "verde": [((40, 120, 30), (85, 255, 255))],
    "azul": [((95, 120, 30), (130, 255, 255))],
}

# cor usada para desenhar cada molde na tela (BGR)
COR_DESENHO = {
    "vermelho": (0, 0, 255),
    "amarelo": (0, 255, 255),
    "verde": (0, 200, 0),
    "azul": (255, 0, 0),
}


# máscara de uma cor: junta todas as faixas dela (o vermelho tem duas)
def mascara_da_cor(hsv, nome):
    mascara = None
    for baixo, alto in CORES[nome]:
        parte = cv2.inRange(hsv, baixo, alto)
        if mascara is None:
            mascara = parte
        else:
            mascara = cv2.bitwise_or(mascara, parte)
    return mascara


# acha todos os moldes de todas as cores. Devolve uma lista de dicionários
def achar_moldes(imagem):
    hsv = cv2.cvtColor(imagem, cv2.COLOR_BGR2HSV)
    moldes = []
    for nome in CORES:
        mascara = mascara_da_cor(hsv, nome)
        contornos, _ = cv2.findContours(mascara, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
        for contorno in contornos:
            area = cv2.contourArea(contorno)
            if area < AREA_MINIMA:
                continue
            m = cv2.moments(contorno)
            molde = {
                "cor": nome,
                "x": int(m["m10"] / m["m00"]),
                "y": int(m["m01"] / m["m00"]),
                "area": area,
                "caixa": cv2.boundingRect(contorno),  # (x, y, largura, altura)
            }
            moldes.append(molde)
    return moldes


# desenha um retângulo e o nome da cor em cada molde
def desenhar_moldes(imagem, moldes):
    for molde in moldes:
        x, y, w, h = molde["caixa"]
        cor = COR_DESENHO[molde["cor"]]
        cv2.rectangle(imagem, (x, y), (x + w, y + h), cor, 2)
        cv2.putText(imagem, molde["cor"], (x, y - 6), cv2.FONT_HERSHEY_SIMPLEX, 0.5, cor, 2)
```

### Como o `bancada.py` funciona

| Parte | O que faz |
|---|---|
| `CORES = { ... }` | A tabela: para cada nome de cor, uma **lista de faixas**. Cada faixa é um par `(baixo, alto)`. O vermelho tem duas faixas na lista, as outras cores têm uma |
| `COR_DESENHO` | Só para desenhar: com que cor pintar o retângulo de cada molde |
| `def mascara_da_cor(hsv, nome):` | Faz a máscara de uma cor. Se a cor tem duas faixas, junta as duas com `bitwise_or`, como no "Para experimentar" da lição 2 |
| `mascara = None` | Começa "sem máscara". Na primeira faixa, a máscara é ela; nas próximas, junta |
| `for baixo, alto in CORES[nome]:` | Passa por cada faixa da cor, já separando o par em `baixo` e `alto` |
| `return mascara` | Devolve o resultado para quem chamou a função. Igual ao C++ |
| `def achar_moldes(imagem):` | É a lição 4 dentro de uma função, com um `for` a mais: **um para cada cor da tabela** |
| `for nome in CORES:` | Num dicionário, o `for` passa pelas **chaves**: "vermelho", "amarelo", "verde", "azul" |
| `molde = { ... }` e `moldes.append(molde)` | Em vez de imprimir, guarda cada molde como um dicionário e coloca na lista |
| `def desenhar_moldes(imagem, moldes):` | Desenha todos os moldes da lista, cada um na sua cor e com o nome escrito em cima |

## Passo 2: o programa `contar_moldes.py`

Agora o programa que **usa** o `bancada.py`:

```python
import sys
import cv2

from bancada import CORES, achar_moldes, desenhar_moldes

arquivo = "imagens/moldes_1.png"
if len(sys.argv) > 1:
    arquivo = sys.argv[1]
imagem = cv2.imread(arquivo)

moldes = achar_moldes(imagem)

for molde in moldes:
    print(f"{molde['cor']:9}  x={molde['x']:3}  y={molde['y']:3}")

print()
for nome in CORES:
    quantos = 0
    for molde in moldes:
        if molde["cor"] == nome:
            quantos += 1
    print(f"{nome:9}: {quantos}")
print("Total de moldes:", len(moldes))

desenhar_moldes(imagem, moldes)
cv2.imshow("Moldes", imagem)
cv2.waitKey(0)
cv2.destroyAllWindows()
```

| Linha | O que faz |
|---|---|
| `from bancada import ...` | Pega do `bancada.py` só o que este programa usa |
| `moldes = achar_moldes(imagem)` | Uma linha faz o trabalho da lição 4 inteira, para as quatro cores |
| `f"{molde['cor']:9}"` | O `:9` reserva 9 espaços para o texto, para as colunas ficarem alinhadas. O `:3` faz o mesmo com os números |
| O `for nome in CORES:` com outro `for` dentro | Para cada cor, conta quantos moldes da lista são daquela cor |
| `print()` | Linha em branco, para separar |
| `len(moldes)` | O total: quantos itens tem na lista |

## Passo 3: rodar

```bash
python3 contar_moldes.py
```

Resultado do teste:

```
vermelho   x=122  y=102
amarelo    x=277  y=253
verde      x=121  y=256
azul       x=443  y=255
azul       x=275  y=107

vermelho : 1
amarelo  : 1
verde    : 1
azul     : 2
Total de moldes: 5
```

Na janela, cada molde aparece com um retângulo da cor dele e o nome escrito em cima. Agora a outra
imagem:

```bash
python3 contar_moldes.py imagens/moldes_2.png
```

```
vermelho   x=122  y=254
vermelho   x=440  y=101
amarelo    x=298  y=401
verde      x=436  y=256
azul       x=117  y=106

vermelho : 2
amarelo  : 1
verde    : 1
azul     : 1
Total de moldes: 5
```

E a luz ruim, que agora dá o **mesmo** resultado da `moldes_1.png`, graças à calibração:

```bash
python3 contar_moldes.py imagens/iluminacao_ruim.png
```

**Pronto: lição concluída.** Cor, posição e quantidade estão respondidas.

---

## O limite desta lição: "onde" ainda é só um número

O programa diz `azul x=275 y=107`, mas a prova provavelmente quer saber **em que baia** cada molde
está, e quais baias estão vazias. Isso é a lição 6.

E ele confia que **tudo o que tem a cor de um molde é um molde**. Abra a
`objeto_novo_vermelho.png`: tem um objeto **redondo** e vermelho na baia 3, e o programa conta
`vermelho : 2` e `Total de moldes: 6`. A lição 9 trata de objetos que não são moldes.

---

## Para experimentar

- **Mais uma cor:** se a sua prova tiver moldes de outra cor (laranja, roxo, preto...), calibre ela
  com o `calibrar.py` e acrescente uma linha no `CORES` e outra no `COR_DESENHO`. **Nenhum** outro
  arquivo precisa mudar.
- **Ordenar da esquerda para a direita:** crie uma função que diz por qual valor ordenar e passe ela
  para o `sort`, antes do primeiro `for`:

  ```python
  def pegar_x(molde):
      return molde["x"]

  moldes.sort(key=pegar_x)  # ordena a lista pelo x de cada molde
  ```
- **Mostrar a área:** acrescente `área={molde['area']:.0f}` no `print`. Um molde com área muito
  diferente dos outros (metade, ou o dobro) é suspeito: pode ser um molde cortado por uma sombra, ou
  dois moldes encostados.
- **A sua bancada:** rode com as suas fotos. Se faltar ou sobrar molde, o problema quase sempre é a
  faixa de alguma cor: volte ao `calibrar.py`.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `ModuleNotFoundError: No module named 'bancada'` | O `bancada.py` não está na mesma pasta do programa, ou você não está rodando de dentro de `~/studica_ws/visao` |
| `ImportError: cannot import name 'achar_moldes'` | O nome da função no `bancada.py` está diferente (letra trocada, acento) ou o arquivo não foi salvo |
| `KeyError: 'azul'` | O nome da cor no `COR_DESENHO` não bate com o do `CORES`. Têm que ser iguais, letra por letra |
| `TypeError: cannot unpack non-iterable` no `for baixo, alto` | Faltou um par de parênteses na tabela. Cada faixa é `((h, s, v), (h, s, v))`, e cada cor tem uma **lista** `[ ... ]` de faixas, mesmo que seja uma só |
| Mudei o `bancada.py` e nada mudou | Salve o arquivo (`Ctrl+S`). Em Python não precisa compilar, mas precisa salvar |
