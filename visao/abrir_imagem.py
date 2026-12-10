import cv2

imagem = cv2.imread("imagens/iluminacao_ruim.png")
if imagem is None:
    print("Não achei a imagem. Rode o programa de dentro da pasta visao/")
    exit()

altura, largura, canais = imagem.shape
print("Tamanho:", largura, "x", altura, "pixels,", canais, "canais")

pedaco = imagem[40:170, 55:185]

# um pixel: imagem[y, x]. A cor vem na ordem B, G, R (azul, verde, vermelho)
b, g, r = imagem[105, 600]
print("Pixel em x=120, y=105:  B =", b, " G =", g, " R =", r)

cv2.imshow("Baia 1", pedaco)
cv2.imwrite("imagens/baia_1.png", pedaco)
cv2.waitKey(0)  # espera você apertar uma tecla com a janela selecionada
cv2.destroyAllWindows()
