# Lição 8: interpretar a ordem de produção

**Objetivo:** pegar o texto do QR code (lição 7), entender o que ele pede ("a ordem 0042 precisa de 3
moldes azuis, 1 vermelho e 1 amarelo") e **comparar com o que está na bancada** (lição 5): o que está
ok, o que falta e o que sobra.

**Antes de começar:** as lições [5](05_todas_as_cores_e_a_contagem.md) e
[7](07_ler_o_qr_code.md) precisam estar feitas: o `bancada.py` tem o `achar_moldes` e o `ler_qrcode`.

---

## O que você precisa saber antes

### Ler é diferente de interpretar

O QR code devolve só um texto:

```
OP=0042;AZUL=3;VERMELHO=1;AMARELO=1
```

Para o programa, isso é só uma fila de letras. **Interpretar** é transformar essa fila em algo que
dá para usar: "o número da ordem é 0042", "precisa de 3 azuis". Em programação isso se chama
*parsing*.

### O formato do texto

Não sabemos ainda o formato exato da prova. Este curso usa um formato simples e muito comum:

| Peça | Significado |
|---|---|
| `;` | separa um item do outro |
| `=` | separa o **nome** do **valor** |
| `OP=0042` | número da ordem de produção |
| `AZUL=3` | quantos moldes azuis a ordem precisa |
| cor que **não aparece** | a ordem precisa de **zero** daquela cor |

Se o da prova for diferente (outro separador, JSON, uma linha por item), muda só a função de
interpretar: o resto do programa continua igual. O "Para experimentar" mostra outros formatos.

### Ferramentas de texto do Python

| Comando | Resultado |
|---|---|
| `"OP=0042;AZUL=3".split(";")` | `["OP=0042", "AZUL=3"]`: corta o texto em pedaços, no `;` |
| `"AZUL=3".split("=", 1)` | `["AZUL", "3"]`: corta no `=`. O `1` diz "corte só no primeiro `=`" |
| `" azul ".strip()` | `"azul"`: tira os espaços das pontas |
| `"azul".upper()` | `"AZUL"`: tudo em maiúsculas |
| `"=" in "AZUL=3"` | `True`: o texto tem um `=` dentro? |
| `int("3")` | `3`: transforma o **texto** "3" no **número** 3, para poder fazer contas |
| `ordem.get("VERDE", "0")` | o valor de `"VERDE"` no dicionário, ou `"0"` se ele não existir |

O `.get` é importante: `ordem["VERDE"]` dá erro (`KeyError`) se a ordem não falar de verde. O
`.get("VERDE", "0")` devolve o `"0"` no lugar, que é justamente o que a regra do formato diz.

---

## Passo 1: a função `interpretar_ordem` no `bancada.py`

No **fim** do `bancada.py`, acrescente:

```python


# "OP=0042;AZUL=3;VERMELHO=1" -> {"OP": "0042", "AZUL": "3", "VERMELHO": "1"}
def interpretar_ordem(texto):
    ordem = {}
    for parte in texto.split(";"):
        if "=" not in parte:
            continue  # pedaço sem "=", por exemplo um ";" sobrando no fim
        chave, valor = parte.split("=", 1)
        ordem[chave.strip().upper()] = valor.strip()
    return ordem
```

| Linha | O que faz |
|---|---|
| `ordem = {}` | Começa com um dicionário vazio |
| `for parte in texto.split(";"):` | Passa por cada item: `"OP=0042"`, depois `"AZUL=3"`... |
| `if "=" not in parte: continue` | Pula pedaços estranhos, como o vazio que sobra de um `;` no fim do texto. Sem isso, o `split("=")` daria erro |
| `chave, valor = parte.split("=", 1)` | `"AZUL=3"` vira `chave = "AZUL"` e `valor = "3"` |
| `ordem[chave.strip().upper()] = valor.strip()` | Guarda no dicionário. O `strip` e o `upper` aceitam `" azul = 3 "` como se fosse `"AZUL=3"` |

**Teste rápido** no terminal, sem imagem nenhuma (dentro da pasta `visao`):

```bash
python3 -c "from bancada import interpretar_ordem; print(interpretar_ordem('OP=0042;AZUL=3;VERMELHO=1;AMARELO=1'))"
python3 -c "from bancada import interpretar_ordem; print(interpretar_ordem('op = 7 ; verde=2;'))"
```

Resultado do teste:

```
{'OP': '0042', 'AZUL': '3', 'VERMELHO': '1', 'AMARELO': '1'}
{'OP': '7', 'VERDE': '2'}
```

O segundo texto estava bagunçado (minúsculas, espaços, `;` sobrando) e mesmo assim deu certo.

## Passo 2: o programa `ordem.py`

```python
import sys
import cv2

from bancada import CORES, achar_moldes, interpretar_ordem, ler_qrcode

arquivo = "imagens/bancada_com_ordem.png"
if len(sys.argv) > 1:
    arquivo = sys.argv[1]
imagem = cv2.imread(arquivo)

texto, cantos = ler_qrcode(imagem)
if texto == "":
    print("Não li nenhuma ordem de produção nesta imagem")
    exit()

ordem = interpretar_ordem(texto)
print("Texto do QR code:", texto)
print("Ordem de produção:", ordem.get("OP", "sem número"))

moldes = achar_moldes(imagem)

faltam = 0
for nome in CORES:
    precisa = int(ordem.get(nome.upper(), "0"))  # cor que não aparece na ordem: precisa de 0
    tem = 0
    for molde in moldes:
        if molde["cor"] == nome:
            tem += 1

    if tem < precisa:
        situacao = f"falta {precisa - tem}"
        faltam += precisa - tem
    elif tem > precisa:
        situacao = f"sobra {tem - precisa}"
    else:
        situacao = "ok"
    print(f"  {nome:9} precisa {precisa}, tem {tem}  ->  {situacao}")

if faltam == 0:
    print("Ordem completa: dá para produzir")
else:
    print(f"Ordem incompleta: faltam {faltam} molde(s)")
```

| Linha | O que faz |
|---|---|
| `texto, cantos = ler_qrcode(imagem)` | A função da lição 7. Os `cantos` não são usados aqui |
| `exit()` | Sem ordem, não tem o que comparar: termina o programa |
| `nome.upper()` | No `CORES` as cores estão em minúsculas (`"azul"`); na ordem, em maiúsculas (`"AZUL"`) |
| `int(ordem.get(nome.upper(), "0"))` | Quanto a ordem pede daquela cor, já como número |
| O `for` de dentro | Conta os moldes daquela cor, igual à lição 5 |
| `if` / `elif` / `else` | Três casos: falta, sobra ou bate certinho |

## Passo 3: rodar

```bash
python3 ordem.py
```

Resultado do teste:

```
Texto do QR code: OP=0042;AZUL=3;VERMELHO=1;AMARELO=1
Ordem de produção: 0042
  vermelho  precisa 1, tem 1  ->  ok
  amarelo   precisa 1, tem 1  ->  ok
  verde     precisa 0, tem 1  ->  sobra 1
  azul      precisa 3, tem 2  ->  falta 1
Ordem incompleta: faltam 1 molde(s)
```

**Confira na imagem:** a bancada tem 2 azuis (baias 2 e 6), e a ordem pede 3. O verde não aparece
na ordem, então ela precisa de zero, e o da baia 4 sobra.

Com o cartão sozinho, sem moldes, falta tudo:

```bash
python3 ordem.py imagens/qrcode_ordem.png
```

```
  vermelho  precisa 1, tem 0  ->  falta 1
  amarelo   precisa 1, tem 0  ->  falta 1
  verde     precisa 0, tem 0  ->  ok
  azul      precisa 3, tem 0  ->  falta 3
Ordem incompleta: faltam 5 molde(s)
```

**Pronto: lição concluída.**

---

## O limite desta lição: o formato foi um palpite

Tudo aqui depende do formato `NOME=valor;NOME=valor`. Se o QR code da prova vier, por exemplo, como
`0042|AZUL,AZUL,AZUL,VERMELHO|BAIA 3`, a `interpretar_ordem` não vai entender nada, e o programa
vai dizer que a ordem precisa de zero de tudo, **sem dar erro nenhum**. Esse é o pior tipo de falha:
parece que funcionou.

Por isso:

- **Sempre imprima o texto cru** do QR code (o programa já faz isso) e confira com os olhos.
- Assim que souber o formato da prova, **ajuste a `interpretar_ordem`** e teste com um QR code
  gerado por você (lição 7, `qrencode`).
- Valores que não são número quebram o `int`: `int("três")` dá `ValueError`. Se a prova puder ter
  isso, trate antes.

---

## Para experimentar

- **Outro separador:** faça a `interpretar_ordem` aceitar `,` além de `;`. Dica: antes do `split`,
  troque um pelo outro com `texto.replace(",", ";")`.
- **Ordem em JSON:** se o QR code vier como `{"op": "0042", "azul": 3, "vermelho": 1}`, o Python lê
  direto, sem escrever o parsing:

  ```python
  import json
  ordem = json.loads(texto)  # vira um dicionário pronto
  ```

  Gere um QR code assim com o `qrencode` (lição 7) e adapte o `ordem.py`. Atenção: no JSON os valores
  já vêm como números, e as chaves estão em minúsculas.
- **Ordem com baia de destino:** imagine `OP=0042;AZUL=1;BAIA=3`. Use o `molde_na_baia` da lição 6
  para dizer se a baia 3 está livre para receber o molde.
- **Valor errado:** teste `interpretar_ordem("OP=1;AZUL=dois")` e depois o `int(...)` desse valor.
  Faça o programa avisar `valor inválido para AZUL: dois` em vez de quebrar. Dica: o texto tem um
  jeito de perguntar se é só número, `valor.isdigit()`.

---

## Se algo der errado

| Sintoma | Solução |
|---|---|
| `Não li nenhuma ordem de produção nesta imagem` | O problema é a leitura do QR code, não a interpretação. Volte à lição 7 com essa foto |
| `ValueError: invalid literal for int()` | A ordem tem um valor que não é número (ou com espaço no meio). Imprima o `ordem` e veja qual |
| A ordem pede zero de tudo | O formato do texto não é o esperado, ou os nomes das cores estão diferentes (`AZUIS`, `Blue`...). Compare o texto cru com o `CORES` |
| `ValueError: not enough values to unpack` no `split("=", 1)` | Faltou o `if "=" not in parte: continue` antes |
| `ImportError: cannot import name 'interpretar_ordem'` | A função não foi salva no `bancada.py`, ou o nome está diferente |
