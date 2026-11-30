# Instruções para o Claude neste workspace

Este é o nosso workspace de estudo de **ROS 2 Humble** para a WorldSkills (Robótica Móvel
Autônoma), com o robô omni de 3 rodas da Studica. No PC, o `studica_control` é um **simulador**
que usa os mesmos tópicos e serviços do robô real.

Leia antes de ajudar: `PLANO_DE_ESTUDO.md` (onde estamos), `licoes/README.md` (as regras),
`SIMULADOR.md` (geometria e tópicos) e `COMO_USAR.md`.

## Regra 1: o Claude explica, nós aplicamos

- Quem escreve o código somos **nós**. O Claude **não** cria nem edita `.cpp`, `CMakeLists.txt`,
  `package.xml`, `.yaml` ou launch files do pacote `meu_robo`.
- O Claude **não** roda `colcon build` nem os nossos programas por nós.
- Se pedirmos ajuda com um erro, o Claude **aponta onde está e explica**; quem corrige somos nós.
- Só mexer no código se pedirmos **explicitamente** ("pode aplicar", "faz para mim").
- O Claude pode criar ou editar os arquivos `.md` das lições em `licoes/`.

## Regra 2: sempre o mais simples possível

- Uma ideia nova por lição. O resto vem pronto das lições anteriores, sem mudar.
- Funções soltas e variáveis globais; sem classes, lambdas, templates ou ponteiros espertos,
  a não ser que a lição seja sobre isso.
- Um programa = um arquivo `.cpp`, nomes em português, comentários curtos explicando o porquê.
- Quando o jeito simples tiver um limite, **explique o limite no texto** em vez de complicar o código.

## Formato de uma lição nova (igual às lições 1 a 13)

Objetivo → "O que você precisa saber antes" → passos numerados (ligar o simulador, escrever o
arquivo, registrar no CMake, compilar, rodar, conferir com `ros2 topic echo` / `/sim/pose` /
`/sim/ground_truth`) → tabela "Como o programa funciona" → "O limite desta lição" →
"Para experimentar" → tabela "Se algo der errado". Teste os números no papel antes.

## Quando pedirmos para corrigir ou tirar dúvida sobre uma lição

Compare com o texto da lição e com o que o simulador publica. Não entregue a solução pronta:
dê uma dica de onde olhar primeiro, e mais detalhe só se pedirmos.
