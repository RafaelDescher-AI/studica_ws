# Lições de visão (câmera + OpenCV, em Python)

Lições curtas, em ordem, para a prova de visão da bancada: a câmera fica fixa olhando a bancada
(não está no robô) e o programa precisa dizer o que tem nela.

| Lição | Assunto | O que a prova pede |
|---|---|---|
| [1](01_abrir_uma_imagem.md) | Abrir uma imagem e entender os pixels | — |
| [2](02_separar_uma_cor.md) | Separar uma cor (HSV e máscara) | cor dos moldes |
| [3](03_calibrar_as_cores.md) | Calibrar as cores com barrinhas | cor dos moldes, com a luz de verdade |
| [4](04_achar_os_moldes.md) | Achar os moldes de uma cor: contorno, centro e área | **posição** dos moldes |
| [5](05_todas_as_cores_e_a_contagem.md) | Todas as cores de uma vez e a contagem | **cor**, **posição** e **quantidade** |
| [6](06_baias_vazias_ou_ocupadas.md) | Baias: vazia ou ocupada | **baia vazia ou ocupada** |
| [7](07_ler_o_qr_code.md) | Ler o QR code | **texto do QR code** |
| [8](08_ordem_de_producao.md) | Interpretar a ordem de produção | **ordem de produção interpretada** |
| [9](09_objeto_novo.md) | Objeto novo, sozinho e junto com moldes | **objeto novo** |
| [10](10_camera_ao_vivo.md) | Câmera ao vivo | tudo isso no vídeo da webcam |
| [11](11_falar_com_o_ros2.md) | Mandar o resultado para o ROS 2 | o robô (ou outro programa) recebe as respostas |

As fotos de exemplo estão em `../imagens/`. Elas imitam a bancada: 6 baias, moldes vermelho,
azul, verde e amarelo (60 × 60 × 80 mm), um objeto novo, um cartão com QR code e uma foto com
luz ruim. Use as suas fotos de verdade sempre que puder: o objetivo é que tudo funcione com a
**sua** câmera, a **sua** bancada e a **sua** luz.

**Onde ficam os programas:** todos na pasta `~/studica_ws/visao/`, e você roda sempre de lá:

```bash
cd ~/studica_ws/visao
python3 nome_do_programa.py
```

A partir da lição 5, as funções que se repetem ficam num arquivo só, o `bancada.py`, e os outros
programas usam ele com `from bancada import ...`. É a mesma ideia do `robo.yaml` da lição 10 de ROS:
mudou uma cor ou uma baia, muda num lugar só.

---

## Regra: sempre o mais simples possível

Estas lições são para **iniciantes**. Todo código e todo texto daqui segue esta regra:
**mostrar só o que a lição ensina, do jeito mais simples que funcione.**

Na prática:

- **Uma ideia nova por lição.** O resto vem pronto das lições anteriores, sem mudar.
- **Funções soltas e variáveis globais**, sem classes, a não ser que a lição seja sobre isso.
- **Um programa = um arquivo `.py`**, que roda de cima para baixo.
- **Nada de "já que estou aqui"**: sem recurso extra que a lição não pede.
- **Nomes em português e comentários curtos**, explicando o *porquê*, não o óbvio.
- **Se der para tirar uma linha e o programa continuar ensinando a mesma coisa, tire.**

Quando o jeito simples tiver um limite importante, **o limite é explicado no texto da lição** em
vez de complicar o código. A solução fica para uma lição futura ou para o "Para experimentar".

---

## Regra: o Claude explica, eu aplico

Quem escreve o código das lições sou **eu**, não o Claude.

- O Claude **não cria nem edita** os `.py` das lições e **não roda** os programas por mim.
- O Claude escreve **só o `.md` da lição**: o que fazer, o porquê, e o código como exemplo para eu
  digitar (digitar, não colar: é assim que se aprende).
- Se eu pedir ajuda com um erro, o Claude **aponta onde está e explica**, mas quem corrige sou eu.
- Só mexer no código se eu pedir **explicitamente** ("pode aplicar", "faz para mim").

Os resultados que aparecem nas lições ("no teste, deu...") são de testes reais com as imagens de
exemplo. Com as suas fotos os números vão ser outros, e tudo bem: o que importa é você entender
de onde eles vêm.

---

## Ritmo sugerido (6 horas por dia)

| Dia | Lições |
|---|---|
| 1 | 1, 2 e 3 (e tirar as primeiras fotos da sua bancada) |
| 2 | 4 e 5 |
| 3 | 6 e 7 |
| 4 | 8 e 9 |
| 5 | 10 (câmera ao vivo) e refazer tudo com as suas fotos |
| 6 | 11 e um ensaio de prova (abaixo) |

## Ensaio de prova

Depois da lição 11, treine como se fosse a prova:

1. Monte a bancada, prenda a câmera e **não mexa mais nela**.
2. Tire a foto da bancada vazia (lição 10, tecla `V`) e meça as baias (lição 6).
3. Calibre as cores com a luz do lugar (lição 3).
4. Peça para alguém montar a bancada sem você ver (moldes, baias vazias, um objeto novo, um QR code).
5. Cronometre: quanto tempo até o seu programa dizer tudo certo?
6. Anote o que errou e por quê. Quase sempre é **luz** ou **câmera que mexeu**.
