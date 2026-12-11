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

std::string nombreCelda(int fila, int columna) {
    return "c" + std::to_string(fila) + "_" + std::to_string(columna);
}

} // namespace

std::string MatrizDispersa::generarDot(const std::string& titulo) const {
    int mf = maxFila();
    int mc = maxColumna();

    std::ostringstream dot;
    dot << "digraph Matriz {\n"
        << "  label=\"" << Graphviz::escaparHtml(titulo) << " (" << totalPixeles
        << " pixeles)\"; labelloc=t; fontname=\"Helvetica\";\n"
        << "  node [shape=box, width=0.55, height=0.55, fixedsize=true, "
           "fontname=\"Helvetica\", fontsize=9, style=filled, label=\"\"];\n"
        << "  edge [dir=both, arrowsize=0.4, color=\"#455a64\"];\n";

    // ---- Nodos ------------------------------------------------------------
    // Esquina (raíz de la matriz)
    dot << "  raiz [label=\"M\", fillcolor=\"#9e9e9e\"];\n";

    // Encabezados de columna (X) y fila (Y), incluyendo los que no tienen datos
    for (int c = 0; c <= mc; c++) {
        std::string fondo = "#e3f2fd"; // cabecera sin píxeles (más clara)
        if (buscarCabecera(columnas, c) != nullptr) fondo = "#90caf9";
        dot << "  col" << c << " [label=\"X" << c << "\", fillcolor=\"" << fondo << "\"];\n";
    }
    for (int f = 0; f <= mf; f++) {
        std::string fondo = "#e3f2fd";
        if (buscarCabecera(filas, f) != nullptr) fondo = "#90caf9";
        dot << "  fil" << f << " [label=\"Y" << f << "\", fillcolor=\"" << fondo << "\"];\n";
    }

    // Celdas: coloreadas si existe el píxel, blancas si están vacías
    for (int f = 0; f <= mf; f++) {
        for (int c = 0; c <= mc; c++) {
            NodoPixel* p = obtener(f, c);
            std::string color = "#ffffff"; // celda vacía en blanco
            if (p != nullptr) color = p->color;
            dot << "  " << nombreCelda(f, c) << " [fillcolor=\"" << color << "\"];\n";
        }
    }

    // ---- Enlaces de la estructura (recorriendo la matriz) -------------------
    // Los enlaces entre píxeles no deben mover los nodos (constraint=false):
    // la cuadrícula la sostienen los bordes invisibles de abajo.
    std::string restriccion = " [constraint=false]";

    // Lista de cabeceras de columna y de fila
    std::string anterior = "raiz";
    for (NodoCabecera* c = columnas; c != nullptr; c = c->siguiente) {
        dot << "  " << anterior << " -> col" << c->indice << ";\n";
        anterior = "col" + std::to_string(c->indice);
    }
    anterior = "raiz";
    for (NodoCabecera* f = filas; f != nullptr; f = f->siguiente) {
        dot << "  " << anterior << " -> fil" << f->indice << ";\n";
        anterior = "fil" + std::to_string(f->indice);
    }

    // Cada fila: cabecera -> primer píxel (acceso) -> derecha -> ...
    for (NodoCabecera* f = filas; f != nullptr; f = f->siguiente) {
        anterior = "fil" + std::to_string(f->indice);
        for (NodoPixel* p = f->acceso; p != nullptr; p = p->derecha) {
            dot << "  " << anterior << " -> " << nombreCelda(p->fila, p->columna) << restriccion << ";\n";
            anterior = nombreCelda(p->fila, p->columna);
        }
    }

    // Cada columna: cabecera -> primer píxel (acceso) -> abajo -> ...
    for (NodoCabecera* c = columnas; c != nullptr; c = c->siguiente) {
        anterior = "col" + std::to_string(c->indice);
        for (NodoPixel* p = c->acceso; p != nullptr; p = p->abajo) {
            dot << "  " << anterior << " -> " << nombreCelda(p->fila, p->columna) << restriccion << ";\n";
            anterior = nombreCelda(p->fila, p->columna);
        }
    }

    // ---- Alineación de la cuadrícula ------------------------------------------
    // Como en el ejemplo del auxiliar: cada fila al mismo nivel (rank=same) y
    // bordes invisibles con peso alto para que cada columna quede alineada.
    dot << "  { rank=same; raiz;";
    for (int c = 0; c <= mc; c++) dot << " col" << c << ";";
    dot << " }\n";
    for (int f = 0; f <= mf; f++) {
        dot << "  { rank=same; fil" << f << ";";
        for (int c = 0; c <= mc; c++) dot << " " << nombreCelda(f, c) << ";";
        dot << " }\n";
    }

    std::string invisible = " [style=invis, dir=none, weight=100];\n";
    dot << "  raiz -> fil0" << invisible;
    for (int f = 0; f < mf; f++) dot << "  fil" << f << " -> fil" << (f + 1) << invisible;
    for (int c = 0; c <= mc; c++) {
        dot << "  col" << c << " -> " << nombreCelda(0, c) << invisible;
        for (int f = 0; f < mf; f++) {
            dot << "  " << nombreCelda(f, c) << " -> " << nombreCelda(f + 1, c) << invisible;
        }
    }
    for (int f = 0; f <= mf; f++) {
        dot << "  fil" << f << " -> " << nombreCelda(f, 0) << invisible;
        for (int c = 0; c < mc; c++) {
            dot << "  " << nombreCelda(f, c) << " -> " << nombreCelda(f, c + 1) << invisible;
        }
    }

    dot << "}\n";
    return dot.str();
}
