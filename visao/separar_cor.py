import cv2

imagem = cv2.imread("imagens/moldes_1.png")

# BGR -> HSV: H = cor (matiz), S = quão "viva" é a cor, V = quão clara
hsv = cv2.cvtColor(imagem, cv2.COLOR_BGR2HSV)


parte1 = cv2.inRange(hsv, (0, 100, 60), (10, 255, 255))
parte2 = cv2.inRange(hsv, (170, 100, 60), (179, 255, 255))
mascara = cv2.bitwise_or(parte1, parte2)
so_azul = cv2.bitwise_and(imagem, imagem, mask=mascara)

pixels_azuis = cv2.countNonZero(mascara)
print("Pixels azuis:", pixels_azuis)

cv2.imshow("Bancada", imagem)
cv2.imshow("Mascara do azul", mascara)
cv2.imshow("So a cor", so_azul)
cv2.waitKey(0)
cv2.destroyAllWindows()
