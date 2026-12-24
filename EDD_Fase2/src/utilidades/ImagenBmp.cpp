#include "ImagenBmp.h"

using namespace std;

namespace ImagenBmp {

static const int LADO_MAXIMO = 600;

/** Agrega un número en bytes, del menos al más significativo, como lo pide el formato BMP. */
static void agregarNumero(string& datos, int numero, int bytes) {
    for (int i = 0; i < bytes; i++) {
        datos += (char)(numero % 256);
        numero = numero / 256;
    }
}

static int digitoHexadecimal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return c - 'A' + 10;
}

/** Lee dos dígitos de "#RRGGBB" a partir de "posicion". */
static char componente(const string& color, int posicion) {
    return (char)(digitoHexadecimal(color[posicion]) * 16 + digitoHexadecimal(color[posicion + 1]));
}

string desdeLienzo(const MatrizDispersa& lienzo) {
    int filas = lienzo.maxFila() + 1;
    int columnas = lienzo.maxColumna() + 1;
    if (filas < 1) filas = 1;
    if (columnas < 1) columnas = 1;

    // "paso" es cuántos píxeles del lienzo se juntan en un punto de la imagen
    int mayor = filas;
    if (columnas > mayor) mayor = columnas;
    int paso = (mayor - 1) / LADO_MAXIMO + 1;
    int alto = (filas - 1) / paso + 1;
    int ancho = (columnas - 1) / paso + 1;

    // Cada renglón del BMP ocupa un múltiplo de 4 bytes (3 bytes por punto)
    int bytesPorRenglon = ancho * 3;
    while (bytesPorRenglon % 4 != 0) bytesPorRenglon++;
    int tamanoImagen = bytesPorRenglon * alto;

    // Encabezado de 54 bytes
    string bmp = "BM";
    agregarNumero(bmp, 54 + tamanoImagen, 4);
    agregarNumero(bmp, 0, 4);
    agregarNumero(bmp, 54, 4); // Dónde empieza la imagen
    agregarNumero(bmp, 40, 4);
    agregarNumero(bmp, ancho, 4);
    agregarNumero(bmp, alto, 4);
    agregarNumero(bmp, 1, 2);
    agregarNumero(bmp, 24, 2); // Bits por punto
    agregarNumero(bmp, 0, 4);
    agregarNumero(bmp, tamanoImagen, 4);
    for (int i = 0; i < 4; i++) agregarNumero(bmp, 0, 4);

    // Fondo blanco y encima solo los píxeles que existen en la matriz
    string puntos(tamanoImagen, (char)255);
    const NodoCabecera* fila = lienzo.primeraFila();
    while (fila != nullptr) {
        const NodoPixel* p = fila->acceso;
        while (p != nullptr) {
            // En BMP el primer renglón es el de abajo y el orden es azul, verde, rojo
            int renglon = alto - 1 - p->fila / paso;
            int inicio = renglon * bytesPorRenglon + (p->columna / paso) * 3;
            puntos[inicio] = componente(p->color, 5);
            puntos[inicio + 1] = componente(p->color, 3);
            puntos[inicio + 2] = componente(p->color, 1);
            p = p->derecha;
        }
        fila = fila->siguiente;
    }
    return bmp + puntos;
}

} // namespace ImagenBmp
