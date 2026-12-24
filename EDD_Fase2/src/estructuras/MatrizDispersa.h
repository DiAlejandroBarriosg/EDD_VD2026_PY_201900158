#ifndef MATRIZ_DISPERSA_H
#define MATRIZ_DISPERSA_H

#include <string>

using namespace std;

/**
 * Nodo interno de la matriz: un píxel coloreado.
 * Enlazado en cuatro direcciones (ortogonal).
 */
class NodoPixel {
public:
    int fila;
    int columna;
    string color; // Formato "#RRGGBB"
    NodoPixel* arriba;
    NodoPixel* abajo;
    NodoPixel* izquierda;
    NodoPixel* derecha;

    NodoPixel(int fila, int columna, const string& color)
        : fila(fila), columna(columna), color(color), arriba(nullptr),
          abajo(nullptr), izquierda(nullptr), derecha(nullptr) {}
};

/**
 * Nodo de encabezado (fila o columna). Las cabeceras forman una lista
 * doblemente enlazada ordenada por índice; "acceso" apunta al primer
 * píxel de esa fila/columna y "ultimo" al último. Con "ultimo" un píxel que
 * va al final (lo normal al importar un archivo) se enlaza sin recorrer la fila.
 */
class NodoCabecera {
public:
    int indice;
    NodoCabecera* siguiente;
    NodoCabecera* anterior;
    NodoPixel* acceso;
    NodoPixel* ultimo;

    explicit NodoCabecera(int indice)
        : indice(indice), siguiente(nullptr), anterior(nullptr), acceso(nullptr), ultimo(nullptr) {}
};

/**
 * Matriz Dispersa Ortogonal que representa un lienzo de Pixel Art.
 * Solo almacena las celdas coloreadas. Fila = Y, Columna = X.
 */
class MatrizDispersa {
public:
    MatrizDispersa();
    ~MatrizDispersa();

    MatrizDispersa(const MatrizDispersa&) = delete;
    MatrizDispersa& operator=(const MatrizDispersa&) = delete;

    /** Inserta un píxel; si ya existe en (fila, columna) reemplaza el color. */
    void insertar(int fila, int columna, const string& color);

    /** Elimina el píxel en (fila, columna). Devuelve false si no existía. */
    bool eliminar(int fila, int columna);

    /** Devuelve el píxel o nullptr si la celda está vacía. */
    NodoPixel* obtener(int fila, int columna) const;

    /** Borra todos los píxeles y cabeceras. */
    void limpiar();

    int cantidadPixeles() const { return totalPixeles; }
    int maxFila() const;    // -1 si está vacía
    int maxColumna() const; // -1 si está vacía
    bool estaVacia() const { return totalPixeles == 0; }

    /** Primera cabecera de fila (para recorrer solo los píxeles existentes). */
    const NodoCabecera* primeraFila() const { return filas; }

    /**
     * Genera el DOT del reporte: cuadrícula con encabezados, celdas coloreadas y
     * celdas vacías en blanco, como pide el enunciado. Usar motor "dot".
     * Hasta LIMITE_CUADRICULA celdas dibuja todo (0..maxFila x 0..maxColumna);
     * con más, solo las filas y columnas que tienen píxeles. Si aun así pasa del
     * límite (lienzo grande y lleno), dibuja la cuadrícula como una tabla HTML
     * dentro de un solo nodo, que dot procesa en segundos.
     */
    string generarDot(const string& titulo = "Lienzo") const;

    /** Celdas máximas (300 x 300) para dibujar la cuadrícula completa desde 0. */
    static const long long LIMITE_CUADRICULA = 90000;

private:
    NodoCabecera* filas;    // Lista de cabeceras de fila, ordenada
    NodoCabecera* columnas; // Lista de cabeceras de columna, ordenada
    int totalPixeles;

    static NodoCabecera* buscarCabecera(NodoCabecera* inicio, int indice);
    static NodoCabecera* obtenerOCrearCabecera(NodoCabecera*& inicio, int indice);
    static void eliminarCabecera(NodoCabecera*& inicio, NodoCabecera* cab);
    static void liberarCabeceras(NodoCabecera*& inicio);

    /** Reporte de un lienzo grande: una tabla HTML con una celda de color por píxel. */
    string generarDotTabla(const string& titulo, const int* filasDibujo, int totalFilas,
                           const int* columnasDibujo, int totalColumnas) const;
    /** Reporte normal: un nodo por celda, acomodados en cuadrícula. */
    string generarDotCuadricula(const string& titulo, const int* filasDibujo, int totalFilas,
                                const int* columnasDibujo, int totalColumnas) const;
    static int* indicesADibujar(NodoCabecera* inicio, int maximo, bool completa, int& cantidad);
};

#endif
