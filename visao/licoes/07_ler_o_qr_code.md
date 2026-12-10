# Lição 7: ler o QR code

**Objetivo:** achar o QR code na imagem, ler o **texto** que está guardado nele e desenhar um
contorno verde em volta. Depois, transformar isso numa função do `bancada.py`, para a lição 8 usar.

**Antes de começar:** a [lição 5](05_todas_as_cores_e_a_contagem.md) precisa estar feita (o
`bancada.py` existe). Nesta lição você não usa as cores.

---

## O que você precisa saber antes

### O que é um QR code

Um QR code é um **texto desenhado em quadradinhos** pretos e brancos. Os três quadrados grandes nos
cantos servem para o programa achar o código e saber para que lado ele está virado. O resto guarda o
texto, com uma "sobra" que permite ler mesmo com um pedaço sujo ou amassado.

O QR code **não entende** o que está escrito nele: ele só guarda o texto. No da prova, o texto deve
ser uma ordem de produção, algo como:

```
OP=0042;AZUL=3;VERMELHO=1;AMARELO=1
```

Nesta lição você só **lê** esse texto. Entender o que ele quer dizer é a lição 8.

### O leitor do OpenCV

O OpenCV já tem um leitor pronto, o `cv2.QRCodeDetector`. Ele faz duas coisas de uma vez:
**acha** o QR code na imagem e **lê** o texto.

```python
detector = cv2.QRCodeDetector()
texto, pontos, _ = detector.detectAndDecode(imagem)
```

| Resultado | O que é |
|---|---|
| `texto` | O texto lido. Se não conseguiu ler, vem **vazio**: `""` |
| `pontos` | Os **4 cantos** do QR code na imagem, se achou. Se não achou nenhum, vem `None` |
| `_` | Uma imagem "endireitada" do QR code. Não usamos |

Pode acontecer de ele **achar** o QR code (os `pontos` vêm preenchidos) mas **não conseguir ler** o
texto (o `texto` vem vazio). Isso acontece quando o código está pequeno, borrado ou muito inclinado.

---

## Passo 1: escrever o `ler_qrcode.py`

```python
import sys
import cv2

arquivo = "imagens/qrcode_ordem.png"
if len(sys.argv) > 1:
    arquivo = sys.argv[1]
imagem = cv2.imread(arquivo)

detector = cv2.QRCodeDetector()
texto, pontos, _ = detector.detectAndDecode(imagem)

if texto != "":
    print("QR code:", texto)
    cantos = pontos.astype("int32").reshape(-1, 2)  # os 4 cantos do QR code
    cv2.polylines(imagem, [cantos], True, (0, 255, 0), 3)
elif pontos is not None:
    print("Achei um QR code, mas não consegui ler o texto")
else:
    print("Nenhum QR code na imagem")

cv2.imshow("QR code", imagem)
cv2.waitKey(0)
cv2.destroyAllWindows()
```

### Como o programa funciona

| Linha | O que faz |
|---|---|
| `cv2.QRCodeDetector()` | Cria o leitor. Ele pode ser usado várias vezes, em várias imagens |
| `detector.detectAndDecode(imagem)` | Acha e lê. Devolve três coisas (veja a tabela acima) |
| `if texto != "":` | Se o texto não está vazio, leu |
| `elif pontos is not None:` | `elif` é o `else if` do Python. Achou os cantos, mas não leu o texto |
| `pontos.astype("int32")` | Os cantos vêm com casas decimais. O `polylines` precisa de inteiros de 32 bits (`int32`), que é o tipo que o OpenCV usa para pontos |
| `.reshape(-1, 2)` | Os cantos vêm "embrulhados" num formato `(1, 4, 2)`. O `reshape` arruma para uma lista simples de 4 pontos `(x, y)`. O `-1` quer dizer "calcule você quantos" |
| `cv2.polylines(imagem, [cantos], True, (0, 255, 0), 3)` | Desenha linhas ligando os cantos. O `True` fecha a figura (liga o último canto no primeiro) |

## Passo 2: rodar

```bash
python3 ler_qrcode.py
```

Resultado do teste:

```
QR code: OP=0042;AZUL=3;VERMELHO=1;AMARELO=1
```

Na janela, o QR code aparece contornado de verde. No teste, os cantos ficaram em
`(233, 152)`, `(407, 152)`, `(407, 328)` e `(233, 328)`. Agora com o cartão pequeno no canto da
bancada:

```bash
python3 ler_qrcode.py imagens/bancada_com_ordem.png
```

```
QR code: OP=0042;AZUL=3;VERMELHO=1;AMARELO=1
```

E numa imagem sem QR code:

```bash
python3 ler_qrcode.py imagens/moldes_1.png
```

```
Nenhum QR code na imagem
```

## Passo 3: colocar a leitura no `bancada.py`

A lição 8 vai ler o QR code e os moldes **da mesma foto**. Para não repetir código, acrescente no
**fim** do `bancada.py`:

```python


detector_qr = cv2.QRCodeDetector()


# lê o QR code da imagem. Devolve (texto, cantos), ou ("", None) se não leu nada
def ler_qrcode(imagem):
    texto, pontos, _ = detector_qr.detectAndDecode(imagem)
    if texto == "":
        return "", None
    return texto, pontos.astype("int32").reshape(-1, 2)
```

A função devolve **duas coisas** de uma vez: o texto e os cantos. Quem usa escreve
`texto, cantos = ler_qrcode(imagem)`. O leitor é criado uma vez só, fora da função, porque criar um
leitor novo a cada foto seria desperdício (na câmera ao vivo, seriam 30 por segundo).

**Pronto: lição concluída.**

---

## O limite desta lição: o QR code precisa estar "bom" na foto

O leitor do OpenCV é simples. Ele erra quando o QR code:

| Problema | O que fazer |
|---|---|
| está **pequeno** na imagem (cada quadradinho com 2 ou 3 pixels) | aproxime a câmera ou o cartão. Um QR code com uns **100 pixels** de lado ou mais costuma funcionar |
| está **borrado** (câmera fora de foco, mão mexendo) | foque a câmera e deixe o cartão parado |
| tem **reflexo** de luz em cima (papel brilhante, celular) | mude o ângulo da luz ou do cartão |
| está muito **inclinado** | deixe o cartão de frente para a câmera |

Se na prova o QR code estiver pequeno no canto da bancada, uma saída é **recortar** só o pedaço da
imagem onde ele fica (lição 1) e **aumentar** o recorte antes de ler (veja o "Para experimentar").

---

## Para experimentar

- **Gerar os seus QR codes:** instale o gerador e crie ordens diferentes para treinar:

  ```bash
  sudo apt install -y qrencode
  qrencode -o imagens/minha_ordem.png -s 8 "OP=0007;VERDE=2;AZUL=1"
  python3 ler_qrcode.py imagens/minha_ordem.png
  ```

  O `-s 8` faz cada quadradinho ter 8 pixels. Abra o PNG no celular e mostre para a sua webcam
  (lição 10), ou imprima.
- **Até que tamanho ele lê:** gere com `-s 1`, `-s 2`, `-s 3`... e descubra a partir de qual tamanho
  o leitor passa a falhar.
- **Recortar e aumentar:** se o cartão fica sempre no mesmo canto, recorte só ele e aumente 2 vezes
  antes de ler:

  ```python
  pedaco = imagem[320:480, 480:640]  # y primeiro!
  pedaco = cv2.resize(pedaco, None, fx=2, fy=2)
  texto, pontos, _ = detector.detectAndDecode(pedaco)
  ```

  Os cantos que voltam são do **pedaço aumentado**, não da imagem inteira: para desenhar na imagem
  original, divida por 2 e some 480 no x e 320 no y.
- **Texto com acento:** gere um QR code com `"OP=1;PRODUÇÃO=sim"` e veja o que o leitor devolve. Na
  dúvida, combine com quem faz a prova se o texto vem sem acentos.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `Nenhum QR code na imagem`, mas ele aparece na foto | Pequeno, borrado ou com reflexo demais. Veja a tabela do limite |
| `Achei um QR code, mas não consegui ler o texto` | Ele achou os cantos, mas não conseguiu decifrar. Quase sempre é tamanho ou foco |
| `AttributeError: 'NoneType' object has no attribute 'astype'` | Você usou os `pontos` sem conferir se o texto foi lido. O `if texto != ""` tem que vir antes |
| `cv2.error` no `polylines` falando de `CV_32S` | Os cantos não estão em `int32`. Confira o `astype("int32")`: com `astype(int)`, o Python usa inteiros de 64 bits, que o OpenCV 4 não aceita |
| O texto vem com letras estranhas | O QR code tem acento ou outra codificação. Veja o "Para experimentar" |
| `NameError: name 'detector_qr' is not defined` | No `bancada.py`, a linha `detector_qr = cv2.QRCodeDetector()` tem que ficar **fora** e **antes** da função |
