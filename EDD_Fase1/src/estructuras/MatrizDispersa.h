#ifndef MATRIZ_DISPERSA_H
#define MATRIZ_DISPERSA_H

#include <string>

/**
 * Nodo interno de la matriz: un píxel coloreado.
 * Enlazado en cuatro direcciones (ortogonal).
 */
class NodoPixel {
public:
    int fila;
    int columna;
    std::string color; // Formato "#RRGGBB"
    NodoPixel* arriba;
    NodoPixel* abajo;
    NodoPixel* izquierda;
    NodoPixel* derecha;

    NodoPixel(int fila, int columna, const std::string& color)
        : fila(fila), columna(columna), color(color), arriba(nullptr),
          abajo(nullptr), izquierda(nullptr), derecha(nullptr) {}
};

/**
 * Nodo de encabezado (fila o columna). Las cabeceras forman una lista
 * doblemente enlazada ordenada por índice; "acceso" apunta al primer
 * píxel de esa fila/columna.
 */
class NodoCabecera {
public:
    int indice;
    NodoCabecera* siguiente;
    NodoCabecera* anterior;
    NodoPixel* acceso;

    explicit NodoCabecera(int indice)
        : indice(indice), siguiente(nullptr), anterior(nullptr), acceso(nullptr) {}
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
    void insertar(int fila, int columna, const std::string& color);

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
     * Genera el DOT del reporte. Dibuja la cuadrícula completa
     * (0..maxFila x 0..maxColumna) con encabezados, celdas coloreadas y
     * celdas vacías en blanco, como pide el enunciado. Usar MOTOR_REPORTE.
     */
    std::string generarDot(const std::string& titulo = "Lienzo") const;

    /** Motor de Graphviz para generarDot(): neato con las posiciones fijas ya calculadas. */
    static constexpr const char* MOTOR_REPORTE = "neato -n2";

private:
    NodoCabecera* filas;    // Lista de cabeceras de fila, ordenada
    NodoCabecera* columnas; // Lista de cabeceras de columna, ordenada
    int totalPixeles;

    static NodoCabecera* buscarCabecera(NodoCabecera* inicio, int indice);
    static NodoCabecera* obtenerOCrearCabecera(NodoCabecera*& inicio, int indice);
    static void eliminarCabecera(NodoCabecera*& inicio, NodoCabecera* cab);
    static void liberarCabeceras(NodoCabecera*& inicio);
};

#endif
