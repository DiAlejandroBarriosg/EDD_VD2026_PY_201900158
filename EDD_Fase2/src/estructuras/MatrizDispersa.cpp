#include "MatrizDispersa.h"
#include "../utilidades/Graphviz.h"

#include <sstream>

using namespace std;

MatrizDispersa::MatrizDispersa() : filas(nullptr), columnas(nullptr), totalPixeles(0) {}

MatrizDispersa::~MatrizDispersa() { limpiar(); }

// ---------------------------------------------------------------------------
// Cabeceras
// ---------------------------------------------------------------------------

NodoCabecera* MatrizDispersa::buscarCabecera(NodoCabecera* inicio, int indice) {
    for (NodoCabecera* c = inicio; c != nullptr && c->indice <= indice; c = c->siguiente)
        if (c->indice == indice) return c;
    return nullptr;
}

/** Busca la cabecera; si no existe la crea en su posición ordenada. */
NodoCabecera* MatrizDispersa::obtenerOCrearCabecera(NodoCabecera*& inicio, int indice) {
    if (inicio == nullptr || indice < inicio->indice) {
        NodoCabecera* nueva = new NodoCabecera(indice);
        nueva->siguiente = inicio;
        if (inicio) inicio->anterior = nueva;
        inicio = nueva;
        return nueva;
    }
    NodoCabecera* actual = inicio;
    while (actual->siguiente != nullptr && actual->siguiente->indice <= indice)
        actual = actual->siguiente;
    if (actual->indice == indice) return actual;

    NodoCabecera* nueva = new NodoCabecera(indice);
    nueva->siguiente = actual->siguiente;
    nueva->anterior = actual;
    if (actual->siguiente) actual->siguiente->anterior = nueva;
    actual->siguiente = nueva;
    return nueva;
}

void MatrizDispersa::eliminarCabecera(NodoCabecera*& inicio, NodoCabecera* cab) {
    if (cab->anterior) cab->anterior->siguiente = cab->siguiente;
    else inicio = cab->siguiente;
    if (cab->siguiente) cab->siguiente->anterior = cab->anterior;
    delete cab;
}

void MatrizDispersa::liberarCabeceras(NodoCabecera*& inicio) {
    while (inicio) {
        NodoCabecera* sig = inicio->siguiente;
        delete inicio;
        inicio = sig;
    }
}

// ---------------------------------------------------------------------------
// Operaciones principales
// ---------------------------------------------------------------------------

NodoPixel* MatrizDispersa::obtener(int fila, int columna) const {
    NodoCabecera* f = buscarCabecera(filas, fila);
    if (!f) return nullptr;
    // Si la columna va después del último píxel de la fila, no existe
    if (columna > f->ultimo->columna) {
        return nullptr;
    }
    for (NodoPixel* p = f->acceso; p != nullptr && p->columna <= columna; p = p->derecha)
        if (p->columna == columna) return p;
    return nullptr;
}

void MatrizDispersa::insertar(int fila, int columna, const string& color) {
    if (fila < 0 || columna < 0) return;

    NodoPixel* existente = obtener(fila, columna);
    if (existente) { // Una capa posterior sobrescribe el color
        existente->color = color;
        return;
    }

    NodoPixel* nuevo = new NodoPixel(fila, columna, color);
    NodoCabecera* cabFila = obtenerOCrearCabecera(filas, fila);
    NodoCabecera* cabCol = obtenerOCrearCabecera(columnas, columna);

    // Enlace horizontal (dentro de la fila, ordenado por columna)
    if (cabFila->acceso == nullptr) {
        // Fila vacía: el nuevo es el primero y el último
        cabFila->acceso = nuevo;
        cabFila->ultimo = nuevo;
    } else if (columna < cabFila->acceso->columna) {
        // Va al inicio de la fila
        nuevo->derecha = cabFila->acceso;
        cabFila->acceso->izquierda = nuevo;
        cabFila->acceso = nuevo;
    } else if (columna > cabFila->ultimo->columna) {
        // Va al final de la fila: se enlaza después del último sin recorrer
        nuevo->izquierda = cabFila->ultimo;
        cabFila->ultimo->derecha = nuevo;
        cabFila->ultimo = nuevo;
    } else {
        // Va en medio: se recorre la fila hasta su posición
        NodoPixel* act = cabFila->acceso;
        while (act->derecha && act->derecha->columna < columna) act = act->derecha;
        nuevo->derecha = act->derecha;
        nuevo->izquierda = act;
        if (act->derecha) act->derecha->izquierda = nuevo;
        act->derecha = nuevo;
    }

    // Enlace vertical (dentro de la columna, ordenado por fila)
    if (cabCol->acceso == nullptr) {
        // Columna vacía: el nuevo es el primero y el último
        cabCol->acceso = nuevo;
        cabCol->ultimo = nuevo;
    } else if (fila < cabCol->acceso->fila) {
        // Va al inicio de la columna
        nuevo->abajo = cabCol->acceso;
        cabCol->acceso->arriba = nuevo;
        cabCol->acceso = nuevo;
    } else if (fila > cabCol->ultimo->fila) {
        // Va al final de la columna: se enlaza debajo del último sin recorrer
        nuevo->arriba = cabCol->ultimo;
        cabCol->ultimo->abajo = nuevo;
        cabCol->ultimo = nuevo;
    } else {
        // Va en medio: se recorre la columna hasta su posición
        NodoPixel* act = cabCol->acceso;
        while (act->abajo && act->abajo->fila < fila) act = act->abajo;
        nuevo->abajo = act->abajo;
        nuevo->arriba = act;
        if (act->abajo) act->abajo->arriba = nuevo;
        act->abajo = nuevo;
    }
    totalPixeles++;
}

bool MatrizDispersa::eliminar(int fila, int columna) {
    NodoPixel* p = obtener(fila, columna);
    if (!p) return false;

    NodoCabecera* cabFila = buscarCabecera(filas, fila);
    NodoCabecera* cabCol = buscarCabecera(columnas, columna);

    // Si era el último de su fila o columna, el anterior pasa a ser el último
    if (cabFila->ultimo == p) {
        cabFila->ultimo = p->izquierda;
    }
    if (cabCol->ultimo == p) {
        cabCol->ultimo = p->arriba;
    }

    // Desenlazar horizontalmente
    if (p->izquierda) p->izquierda->derecha = p->derecha;
    else cabFila->acceso = p->derecha;
    if (p->derecha) p->derecha->izquierda = p->izquierda;

    // Desenlazar verticalmente
    if (p->arriba) p->arriba->abajo = p->abajo;
    else cabCol->acceso = p->abajo;
    if (p->abajo) p->abajo->arriba = p->arriba;

    delete p;
    totalPixeles--;

    // Las cabeceras vacías se eliminan para no desperdiciar memoria
    if (cabFila->acceso == nullptr) eliminarCabecera(filas, cabFila);
    if (cabCol->acceso == nullptr) eliminarCabecera(columnas, cabCol);
    return true;
}

void MatrizDispersa::limpiar() {
    // Se recorren las filas para liberar cada píxel una sola vez
    for (NodoCabecera* f = filas; f != nullptr; f = f->siguiente) {
        NodoPixel* p = f->acceso;
        while (p) {
            NodoPixel* sig = p->derecha;
            delete p;
            p = sig;
        }
    }
    liberarCabeceras(filas);
    liberarCabeceras(columnas);
    totalPixeles = 0;
}

int MatrizDispersa::maxFila() const {
    if (!filas) return -1;
    NodoCabecera* c = filas;
    while (c->siguiente) c = c->siguiente;
    return c->indice;
}

int MatrizDispersa::maxColumna() const {
    if (!columnas) return -1;
    NodoCabecera* c = columnas;
    while (c->siguiente) c = c->siguiente;
    return c->indice;
}

// ---------------------------------------------------------------------------
// Reportes Graphviz
// ---------------------------------------------------------------------------

namespace {

string nombreCelda(int fila, int columna) {
    return "c" + to_string(fila) + "_" + to_string(columna);
}

} // namespace

/**
 * Reporte de la matriz como cuadrícula, dibujado con dot.
 * - Cada fila queda al mismo nivel con rank=same (como el ejemplo del laboratorio).
 * - Cada columna tiene su "group" y bordes invisibles de arriba hacia abajo,
 *   así dot la mantiene recta y en orden.
 * - Las celdas vacías se dibujan en blanco, como pide el enunciado.
 * - Si el lienzo cabe en LIMITE_CUADRICULA celdas se dibujan todas las filas y
 *   columnas desde 0. Si es más grande, solo se dibujan las filas y columnas que
 *   tienen cabecera (las que tienen píxeles), para que Graphviz no se congele.
 */
string MatrizDispersa::generarDot(const string& titulo) const {
    int mf = maxFila();
    int mc = maxColumna();

    // ---- Qué filas y columnas se dibujan -------------------------------------
    long long celdasCompletas = (long long)(mf + 1) * (long long)(mc + 1);
    bool completa = celdasCompletas <= LIMITE_CUADRICULA;
    int totalFilas = 0;
    int totalColumnas = 0;
    int* filasDibujo = indicesADibujar(filas, mf, completa, totalFilas);
    int* columnasDibujo = indicesADibujar(columnas, mc, completa, totalColumnas);

    // Lienzo grande y lleno: miles de nodos congelarían dot, se usa una sola tabla
    string resultado;
    long long celdasDibujo = (long long)totalFilas * (long long)totalColumnas;
    if (celdasDibujo > LIMITE_CUADRICULA) {
        resultado = generarDotTabla(titulo, filasDibujo, totalFilas, columnasDibujo, totalColumnas);
    } else {
        resultado = generarDotCuadricula(titulo, filasDibujo, totalFilas, columnasDibujo, totalColumnas);
    }
    delete[] filasDibujo;
    delete[] columnasDibujo;
    return resultado;
}

/**
 * Arreglo con los índices de las filas (o columnas) que se dibujan. Si "completa",
 * son todos desde 0 hasta "maximo"; si no, solo los que tienen cabecera.
 * Quien llama libera el arreglo.
 */
int* MatrizDispersa::indicesADibujar(NodoCabecera* inicio, int maximo, bool completa, int& cantidad) {
    cantidad = 0;
    if (completa) {
        cantidad = maximo + 1;
    } else {
        for (NodoCabecera* n = inicio; n != nullptr; n = n->siguiente) cantidad++;
    }

    int* indices = new int[cantidad];
    if (completa) {
        for (int i = 0; i < cantidad; i++) indices[i] = i;
    } else {
        int i = 0;
        for (NodoCabecera* n = inicio; n != nullptr; n = n->siguiente) {
            indices[i] = n->indice;
            i++;
        }
    }
    return indices;
}

/** Cuadrícula con un nodo de Graphviz por celda. */
string MatrizDispersa::generarDotCuadricula(const string& titulo, const int* filasDibujo, int totalFilas,
                                            const int* columnasDibujo, int totalColumnas) const {
    ostringstream dot;
    dot << "digraph Matriz {\n"
        << "  label=\"" << Graphviz::escaparTexto(titulo) << " (" << totalPixeles
        << " pixeles)\"; labelloc=t; fontname=\"Helvetica\";\n"
        << "  nodesep=0.05; ranksep=0.05;\n" // Celdas casi pegadas
        << "  node [shape=box, width=0.5, height=0.5, fixedsize=true, "
           "fontname=\"Helvetica\", fontsize=9, style=filled, label=\"\"];\n"
        << "  edge [style=invis];\n"; // Los bordes solo sirven para alinear

    // ---- Nodos ------------------------------------------------------------
    // Esquina (raíz de la matriz)
    dot << "  raiz [label=\"M\", fillcolor=\"#9e9e9e\", group=0];\n";

    // Encabezados de columna (X) y fila (Y); los que no tienen datos van más claros
    for (int j = 0; j < totalColumnas; j++) {
        int c = columnasDibujo[j];
        string fondo = "#e3f2fd"; // cabecera sin píxeles (más clara)
        if (buscarCabecera(columnas, c) != nullptr) fondo = "#90caf9";
        dot << "  col" << c << " [label=\"X" << c << "\", fillcolor=\"" << fondo
            << "\", group=" << (j + 1) << "];\n";
    }
    for (int i = 0; i < totalFilas; i++) {
        int f = filasDibujo[i];
        string fondo = "#e3f2fd";
        if (buscarCabecera(filas, f) != nullptr) fondo = "#90caf9";
        dot << "  fil" << f << " [label=\"Y" << f << "\", fillcolor=\"" << fondo << "\", group=0];\n";
    }

    // Celdas: coloreadas si existe el píxel, blancas si están vacías
    for (int i = 0; i < totalFilas; i++) {
        for (int j = 0; j < totalColumnas; j++) {
            int f = filasDibujo[i];
            int c = columnasDibujo[j];
            NodoPixel* p = obtener(f, c);
            string color = "#ffffff"; // celda vacía en blanco
            if (p != nullptr) color = p->color;
            dot << "  " << nombreCelda(f, c) << " [fillcolor=\"" << color << "\", group=" << (j + 1) << "];\n";
        }
    }

    // ---- Filas: cada una al mismo nivel -------------------------------------
    dot << "  { rank=same; raiz;";
    for (int j = 0; j < totalColumnas; j++) dot << " col" << columnasDibujo[j] << ";";
    dot << " }\n";
    for (int i = 0; i < totalFilas; i++) {
        int f = filasDibujo[i];
        dot << "  { rank=same; fil" << f << ";";
        for (int j = 0; j < totalColumnas; j++) dot << " " << nombreCelda(f, columnasDibujo[j]) << ";";
        dot << " }\n";
    }

    // ---- Columnas: bordes invisibles de arriba hacia abajo -------------------
    if (totalFilas == 0) { // Matriz vacía: solo la raíz
        dot << "}\n";
        return dot.str();
    }
    dot << "  raiz -> fil" << filasDibujo[0] << ";\n";
    for (int i = 0; i + 1 < totalFilas; i++) {
        dot << "  fil" << filasDibujo[i] << " -> fil" << filasDibujo[i + 1] << ";\n";
    }
    for (int j = 0; j < totalColumnas; j++) {
        int c = columnasDibujo[j];
        dot << "  col" << c << " -> " << nombreCelda(filasDibujo[0], c) << ";\n";
        for (int i = 0; i + 1 < totalFilas; i++) {
            dot << "  " << nombreCelda(filasDibujo[i], c) << " -> " << nombreCelda(filasDibujo[i + 1], c) << ";\n";
        }
    }

    dot << "}\n";
    return dot.str();
}

/**
 * Reporte de un lienzo grande. Toda la cuadrícula va en un solo nodo con una
 * tabla HTML: cada <TD> es una celda de 2x2 puntos con el color del píxel, o
 * blanca si está vacía. dot solo tiene que acomodar un nodo, por eso tarda
 * segundos aunque el lienzo tenga cientos de miles de píxeles.
 * Cada fila se recorre por su lista de píxeles (ordenada por columna), así cada
 * píxel se visita una sola vez.
 */
string MatrizDispersa::generarDotTabla(const string& titulo, const int* filasDibujo, int totalFilas,
                                       const int* columnasDibujo, int totalColumnas) const {
    ostringstream dot;
    dot << "digraph Matriz {\n"
        << "  label=\"" << Graphviz::escaparTexto(titulo) << " (" << totalPixeles << " pixeles, "
        << totalColumnas << " x " << totalFilas << ")\"; labelloc=t; fontname=\"Helvetica\";\n"
        << "  node [shape=plaintext];\n"
        << "  lienzo [label=<<TABLE BORDER=\"1\" CELLBORDER=\"0\" CELLSPACING=\"0\" CELLPADDING=\"0\">\n";

    for (int i = 0; i < totalFilas; i++) {
        int f = filasDibujo[i];
        NodoCabecera* cabecera = buscarCabecera(filas, f);
        NodoPixel* p = nullptr;
        if (cabecera != nullptr) p = cabecera->acceso;

        dot << "<TR>";
        for (int j = 0; j < totalColumnas; j++) {
            int c = columnasDibujo[j];
            // Saltar píxeles de columnas que no se dibujan
            while (p != nullptr && p->columna < c) {
                p = p->derecha;
            }
            string color = "#ffffff"; // celda vacía en blanco
            if (p != nullptr && p->columna == c) {
                color = p->color;
            }
            dot << "<TD WIDTH=\"2\" HEIGHT=\"2\" FIXEDSIZE=\"TRUE\" BGCOLOR=\"" << color << "\"></TD>";
        }
        dot << "</TR>\n";
    }

    dot << "</TABLE>>];\n}\n";
    return dot.str();
}
