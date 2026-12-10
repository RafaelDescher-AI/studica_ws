import cv2

imagem = cv2.imread("imagens/1pote.jpg")


# o OpenCV chama esta função toda vez que o mouse faz algo na janela
def mouse(evento, x, y, flags, param):
    if evento == cv2.EVENT_LBUTTONDOWN:  # clique com o botão esquerdo
        b, g, r = imagem[y, x]
        print(f"x = {x}  y = {y}   B = {b}  G = {g}  R = {r}")


cv2.namedWindow("Clique na imagem")
cv2.setMouseCallback("Clique na imagem", mouse)
cv2.imshow("Clique na imagem", imagem)
cv2.waitKey(0)
cv2.destroyAllWindows()
