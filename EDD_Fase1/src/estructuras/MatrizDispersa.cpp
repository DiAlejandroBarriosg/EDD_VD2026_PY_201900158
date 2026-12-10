#include "MatrizDispersa.h"
#include "../utilidades/Graphviz.h"

#include <sstream>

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
    for (NodoPixel* p = f->acceso; p != nullptr && p->columna <= columna; p = p->derecha)
        if (p->columna == columna) return p;
    return nullptr;
}

void MatrizDispersa::insertar(int fila, int columna, const std::string& color) {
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
    if (cabFila->acceso == nullptr || columna < cabFila->acceso->columna) {
        nuevo->derecha = cabFila->acceso;
        if (cabFila->acceso) cabFila->acceso->izquierda = nuevo;
        cabFila->acceso = nuevo;
    } else {
        NodoPixel* act = cabFila->acceso;
        while (act->derecha && act->derecha->columna < columna) act = act->derecha;
        nuevo->derecha = act->derecha;
        nuevo->izquierda = act;
        if (act->derecha) act->derecha->izquierda = nuevo;
        act->derecha = nuevo;
    }

    // Enlace vertical (dentro de la columna, ordenado por fila)
    if (cabCol->acceso == nullptr || fila < cabCol->acceso->fila) {
        nuevo->abajo = cabCol->acceso;
        if (cabCol->acceso) cabCol->acceso->arriba = nuevo;
        cabCol->acceso = nuevo;
    } else {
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
const int ESPACIO = 40; // Separación entre celdas, en puntos (1 pulgada = 72 puntos)

/**
 * Posición fija de la celda. Se renderiza con "neato -n2", que usa estas
 * posiciones tal cual y no calcula ningún acomodo: así un lienzo de 160x160
 * (25 600 celdas) se dibuja en segundos en lugar de casi un minuto.
 */
std::string posicion(int x, int y) {
    return "\"" + std::to_string(x * ESPACIO) + "," + std::to_string(-y * ESPACIO) + "\"";
}

} // namespace

std::string MatrizDispersa::generarDot(const std::string& titulo) const {
    std::ostringstream dot;
    dot << "digraph Matriz {\n"
        << "  label=\"" << Graphviz::escaparHtml(titulo) << " (" << totalPixeles
        << " pixeles)\"; labelloc=t; fontname=\"Helvetica\";\n"
        << "  node [shape=box, width=0.5, height=0.5, fixedsize=true, "
           "fontname=\"Helvetica\", fontsize=9, style=filled];\n";

    int mf = maxFila(), mc = maxColumna();

    // Esquina (raíz de la matriz)
    dot << "  raiz [label=\"M\", fillcolor=\"#9e9e9e\", pos=" << posicion(0, 0) << "];\n";

    // Encabezados de columna (X) y fila (Y), incluyendo los que no tienen datos
    for (int c = 0; c <= mc; c++) {
        bool existe = buscarCabecera(columnas, c) != nullptr;
        dot << "  col" << c << " [label=\"X" << c << "\", fillcolor=\""
            << (existe ? "#90caf9" : "#e3f2fd") << "\", pos=" << posicion(c + 1, 0) << "];\n";
    }
    for (int f = 0; f <= mf; f++) {
        bool existe = buscarCabecera(filas, f) != nullptr;
        dot << "  fil" << f << " [label=\"Y" << f << "\", fillcolor=\""
            << (existe ? "#90caf9" : "#e3f2fd") << "\", pos=" << posicion(0, f + 1) << "];\n";
    }

    // Celdas: coloreadas si existe el píxel, blancas si están vacías
    for (int f = 0; f <= mf; f++) {
        for (int c = 0; c <= mc; c++) {
            NodoPixel* p = obtener(f, c);
            dot << "  c" << f << "_" << c << " [label=\"\", fillcolor=\""
                << (p ? p->color : "#ffffff") << "\", pos=" << posicion(c + 1, f + 1) << "];\n";
        }
    }
    dot << "}\n";
    return dot.str();
}
