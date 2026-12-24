#include "ListaDeListas.h"
#include "../utilidades/Graphviz.h"

#include <sstream>

using namespace std;

// ---------------------------------------------------------------------------
// NodoArtista (lista interna)
// ---------------------------------------------------------------------------

NodoArtista::~NodoArtista() {
    NodoObra* actual = primeraObra;
    while (actual) {
        NodoObra* sig = actual->siguiente;
        delete actual;
        actual = sig;
    }
}

void NodoArtista::agregarObra(Obra* obra) {
    NodoObra* nuevo = new NodoObra(obra);
    if (!primeraObra) {
        primeraObra = nuevo; // Lista vacía: la obra es la primera y la última
        ultimaObra = nuevo;
    } else {
        ultimaObra->siguiente = nuevo;
        nuevo->anterior = ultimaObra;
        ultimaObra = nuevo;
    }
    cantidadObras++;
}

Obra* NodoArtista::buscarObra(int idObra) const {
    for (NodoObra* n = primeraObra; n; n = n->siguiente)
        if (n->obra->id == idObra) return n->obra;
    return nullptr;
}

bool NodoArtista::eliminarObra(int idObra) {
    for (NodoObra* n = primeraObra; n; n = n->siguiente) {
        if (n->obra->id != idObra) continue;
        if (n->anterior) n->anterior->siguiente = n->siguiente;
        else primeraObra = n->siguiente;
        if (n->siguiente) n->siguiente->anterior = n->anterior;
        else ultimaObra = n->anterior;
        delete n;
        cantidadObras--;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// ListaDeListas (cabecera circular doble)
// ---------------------------------------------------------------------------

ListaDeListas::ListaDeListas() : cabeza(nullptr), totalArtistas(0) {}

ListaDeListas::~ListaDeListas() {
    if (!cabeza) return;
    cabeza->anterior->siguiente = nullptr; // Romper el círculo para recorrer
    NodoArtista* actual = cabeza;
    while (actual) {
        NodoArtista* sig = actual->siguiente;
        delete actual;
        actual = sig;
    }
}

NodoArtista* ListaDeListas::agregarArtista(int idArtista, const string& nombre) {
    NodoArtista* existente = buscarArtista(idArtista);
    if (existente != nullptr) return existente;

    NodoArtista* nuevo = new NodoArtista(idArtista, nombre);
    if (!cabeza) {
        cabeza = nuevo; // Se apunta a sí mismo en ambos sentidos
    } else {
        NodoArtista* ultimo = cabeza->anterior;
        ultimo->siguiente = nuevo;
        nuevo->anterior = ultimo;
        nuevo->siguiente = cabeza;
        cabeza->anterior = nuevo;
    }
    totalArtistas++;
    return nuevo;
}

NodoArtista* ListaDeListas::buscarArtista(int idArtista) const {
    if (!cabeza) return nullptr;
    NodoArtista* actual = cabeza;
    do {
        if (actual->idArtista == idArtista) return actual;
        actual = actual->siguiente;
    } while (actual != cabeza);
    return nullptr;
}

bool ListaDeListas::eliminarArtista(int idArtista) {
    NodoArtista* nodo = buscarArtista(idArtista);
    if (!nodo) return false;

    if (nodo->siguiente == nodo) {
        cabeza = nullptr; // Era el único
    } else {
        nodo->anterior->siguiente = nodo->siguiente;
        nodo->siguiente->anterior = nodo->anterior;
        if (nodo == cabeza) cabeza = nodo->siguiente;
    }
    delete nodo;
    totalArtistas--;
    return true;
}

Obra* ListaDeListas::buscarObra(int idObra) const {
    if (!cabeza) return nullptr;
    NodoArtista* actual = cabeza;
    do {
        Obra* encontrada = actual->buscarObra(idObra);
        if (encontrada != nullptr) return encontrada;
        actual = actual->siguiente;
    } while (actual != cabeza);
    return nullptr;
}

// ---------------------------------------------------------------------------
// Reportes Graphviz
// ---------------------------------------------------------------------------

namespace {
const char* ENCABEZADO =
    "  rankdir=TB; nodesep=0.6; ranksep=0.6;\n"
    "  labelloc=t; fontname=\"Helvetica\"; fontsize=18;\n"
    "  node [shape=box, style=\"rounded,filled\", fontname=\"Helvetica\"];\n"
    "  edge [color=\"#3b6ea5\", dir=both, arrowsize=0.7, fontname=\"Helvetica\"];\n";

string colorEstado(EstadoObra e) {
    switch (e) {
        case EstadoObra::Aceptado:  return "#c8e6c9";
        case EstadoObra::Rechazado: return "#ffcdd2";
        case EstadoObra::Publicado: return "#fff3c4";
        case EstadoObra::Vendido:   return "#bbdefb";
        case EstadoObra::Eliminado: return "#e0e0e0";
        default:                    return "#d6e9f5";
    }
}
} // namespace

/** Nodo del artista + su columna de obras (enlaces dobles). */
string ListaDeListas::dotArtistaYObras(const NodoArtista* a) {
    ostringstream dot;
    string idA = "A" + to_string(a->idArtista);
    dot << "  " << idA << " [label=\"Artista:\\n" << Graphviz::escaparTexto(a->nombre)
        << "\\n(ID " << a->idArtista << ")\", fillcolor=\"#ffd27f\"];\n";

    string anterior = idA;
    for (NodoObra* n = a->primeraObra; n; n = n->siguiente) {
        string idO = "O" + to_string(n->obra->id);
        dot << "  " << idO << " [label=\"Obra: " << Graphviz::escaparTexto(n->obra->titulo)
            << "\\n" << n->obra->codigo() << " - " << estadoATexto(n->obra->estado)
            << "\", fillcolor=\"" << colorEstado(n->obra->estado) << "\"];\n";
        // El artista solo apunta a la primera obra (flecha simple); entre obras es doble
        if (anterior == idA) dot << "  " << anterior << " -> " << idO << " [dir=forward];\n";
        else dot << "  " << anterior << " -> " << idO << ";\n";
        anterior = idO;
    }
    return dot.str();
}

string ListaDeListas::generarDot() const {
    ostringstream dot;
    dot << "digraph ListaDeListas {\n"
        << "  label=\"Lista de Listas (Cabecera Circular Doblemente Enlazada e\\n"
           "Interna Doblemente Enlazada)\";\n"
        << ENCABEZADO;

    if (!cabeza) {
        dot << "  vacia [label=\"Lista vacía\", fillcolor=\"#eeeeee\"];\n}\n";
        return dot.str();
    }

    NodoArtista* actual = cabeza;
    ostringstream fila;
    fila << "  { rank=same; ";
    do {
        dot << dotArtistaYObras(actual);
        fila << "A" << actual->idArtista << "; ";
        // Enlace doble con el siguiente artista (no se repite el cierre)
        if (actual->siguiente != cabeza)
            dot << "  A" << actual->idArtista << " -> A" << actual->siguiente->idArtista << ";\n";
        actual = actual->siguiente;
    } while (actual != cabeza);
    fila << "}\n";
    dot << fila.str();

    // Enlace circular: último <-> primero. Se usa xlabel (etiqueta externa)
    // porque con label Graphviz muestra una advertencia al trazar esta flecha.
    if (totalArtistas > 1) {
        dot << "  A" << cabeza->anterior->idArtista << " -> A" << cabeza->idArtista
            << " [constraint=false, xlabel=\" circular\", fontsize=9];\n";
    } else {
        dot << "  A" << cabeza->idArtista << " -> A" << cabeza->idArtista
            << " [xlabel=\" circular\", fontsize=9];\n";
    }

    dot << "}\n";
    return dot.str();
}

string ListaDeListas::generarDotArtista(int idArtista) const {
    ostringstream dot;
    NodoArtista* a = buscarArtista(idArtista);
    dot << "digraph Cartera {\n"
        << "  label=\"Cartera de obras\";\n" << ENCABEZADO;
    if (!a) dot << "  vacia [label=\"Artista no encontrado\", fillcolor=\"#eeeeee\"];\n";
    else dot << dotArtistaYObras(a);
    dot << "}\n";
    return dot.str();
}
