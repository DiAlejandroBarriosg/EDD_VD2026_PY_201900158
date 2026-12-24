#include "ArbolAVL.h"
#include "../modelos/Obra.h"
#include "../utilidades/Graphviz.h"

using namespace std;

NodoAVL::~NodoAVL() {
    NodoEstado* actual = primerEstado;
    while (actual != nullptr) {
        NodoEstado* siguiente = actual->siguiente;
        delete actual;
        actual = siguiente;
    }
}

void NodoAVL::agregarEstado(EstadoObra nuevo, const string& texto) {
    NodoEstado* nodo = new NodoEstado(texto);
    if (primerEstado == nullptr) {
        primerEstado = nodo;
    } else {
        ultimoEstado->siguiente = nodo;
    }
    ultimoEstado = nodo;
    estado = nuevo;
}

ArbolAVL::ArbolAVL() : raiz(nullptr), total(0) {}

ArbolAVL::~ArbolAVL() { liberar(raiz); }

void ArbolAVL::liberar(NodoAVL* n) {
    if (!n) return;
    liberar(n->izquierdo);
    liberar(n->derecho);
    delete n;
}

int ArbolAVL::factorEquilibrio(const NodoAVL* n) {
    if (n == nullptr) return 0;
    return altura(n->derecho) - altura(n->izquierdo);
}

void ArbolAVL::actualizarAltura(NodoAVL* n) {
    int alturaIzquierda = altura(n->izquierdo);
    int alturaDerecha = altura(n->derecho);
    if (alturaIzquierda > alturaDerecha) {
        n->altura = 1 + alturaIzquierda;
    } else {
        n->altura = 1 + alturaDerecha;
    }
}

/*
 *        y                x
 *       / \              / \
 *      x   C    --->    A   y
 *     / \                  / \
 *    A   B                B   C
 */
NodoAVL* ArbolAVL::rotarDerecha(NodoAVL* y) {
    NodoAVL* x = y->izquierdo;
    y->izquierdo = x->derecho;
    x->derecho = y;
    actualizarAltura(y);
    actualizarAltura(x);
    return x;
}

NodoAVL* ArbolAVL::rotarIzquierda(NodoAVL* x) {
    NodoAVL* y = x->derecho;
    x->derecho = y->izquierdo;
    y->izquierdo = x;
    actualizarAltura(x);
    actualizarAltura(y);
    return y;
}

NodoAVL* ArbolAVL::balancear(NodoAVL* n) {
    actualizarAltura(n);
    int fe = factorEquilibrio(n);

    if (fe < -1) {                                   // Cargado a la izquierda
        if (factorEquilibrio(n->izquierdo) > 0)      // Caso izquierda-derecha
            n->izquierdo = rotarIzquierda(n->izquierdo);
        return rotarDerecha(n);                      // Caso izquierda-izquierda
    }
    if (fe > 1) {                                    // Cargado a la derecha
        if (factorEquilibrio(n->derecho) < 0)        // Caso derecha-izquierda
            n->derecho = rotarDerecha(n->derecho);
        return rotarIzquierda(n);                    // Caso derecha-derecha
    }
    return n;
}

NodoAVL* ArbolAVL::insertarRec(NodoAVL* n, int id, const string& titulo, EstadoObra estado,
                               const string& texto, bool& insertado) {
    if (!n) {
        insertado = true;
        NodoAVL* nuevo = new NodoAVL(id, titulo);
        nuevo->agregarEstado(estado, texto);
        return nuevo;
    }
    if (id < n->idObra) {
        n->izquierdo = insertarRec(n->izquierdo, id, titulo, estado, texto, insertado);
    } else if (id > n->idObra) {
        n->derecho = insertarRec(n->derecho, id, titulo, estado, texto, insertado);
    } else {
        n->agregarEstado(estado, texto); // La obra ya está: solo crece su historial
        return n;
    }
    return balancear(n);
}

bool ArbolAVL::insertar(int idObra, const string& titulo, EstadoObra estado, const string& texto) {
    bool insertado = false;
    raiz = insertarRec(raiz, idObra, titulo, estado, texto, insertado);
    if (insertado) total++;
    return insertado;
}

NodoAVL* ArbolAVL::buscar(int idObra) const {
    NodoAVL* n = raiz;
    while (n) {
        if (idObra == n->idObra) return n;
        if (idObra < n->idObra) {
            n = n->izquierdo;
        } else {
            n = n->derecho;
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Recorridos
// ---------------------------------------------------------------------------

namespace {
void agregar(string& s, const NodoAVL* n) {
    if (!s.empty()) s += " -> ";
    s += Obra::codigoObra(n->idObra) + " - " + n->titulo;
}
} // namespace

void ArbolAVL::preordenRec(NodoAVL* n, string& s) {
    if (!n) return;
    agregar(s, n);
    preordenRec(n->izquierdo, s);
    preordenRec(n->derecho, s);
}
void ArbolAVL::inordenRec(NodoAVL* n, string& s) {
    if (!n) return;
    inordenRec(n->izquierdo, s);
    agregar(s, n);
    inordenRec(n->derecho, s);
}
void ArbolAVL::postordenRec(NodoAVL* n, string& s) {
    if (!n) return;
    postordenRec(n->izquierdo, s);
    postordenRec(n->derecho, s);
    agregar(s, n);
}

string ArbolAVL::preorden() const { string s; preordenRec(raiz, s); return s; }
string ArbolAVL::inorden() const { string s; inordenRec(raiz, s); return s; }
string ArbolAVL::postorden() const { string s; postordenRec(raiz, s); return s; }

// ---------------------------------------------------------------------------
// Graphviz
// ---------------------------------------------------------------------------

string ArbolAVL::colorEstado(EstadoObra estado) {
    if (estado == EstadoObra::Rechazado) return "#ffcdd2"; // Rojo
    if (estado == EstadoObra::Vendido) return "#bbdefb";   // Azul
    if (estado == EstadoObra::Eliminado) return "#e0e0e0"; // Gris
    return "#c8e6c9";                                      // Verde: aceptada
}

void ArbolAVL::dotRec(NodoAVL* n, string& s) {
    if (!n) return;
    string id = "N" + to_string(n->idObra);
    string fondo = colorEstado(n->estado);

    // Un renglón por cada estado del historial
    string historial = "";
    NodoEstado* e = n->primerEstado;
    while (e != nullptr) {
        historial += "<br/>Estado: " + Graphviz::escaparHtml(e->texto);
        e = e->siguiente;
    }

    s += "  " + id + " [label=<<table border=\"0\" cellborder=\"1\" cellspacing=\"0\" "
         "cellpadding=\"4\" bgcolor=\"" + fondo + "\">"
         "<tr><td colspan=\"2\">ID: " + Obra::codigoObra(n->idObra) + "<br/>Nombre: " +
         Graphviz::escaparHtml(n->titulo) + historial +
         "<br/>FE: " + to_string(factorEquilibrio(n)) + "</td></tr>"
         "<tr><td port=\"izq\">Izq</td><td port=\"der\">Der</td></tr></table>>];\n";

    if (n->izquierdo) {
        s += "  " + id + ":izq -> N" + to_string(n->izquierdo->idObra) + ";\n";
        dotRec(n->izquierdo, s);
    }
    if (n->derecho) {
        s += "  " + id + ":der -> N" + to_string(n->derecho->idObra) + ";\n";
        dotRec(n->derecho, s);
    }
}

string ArbolAVL::generarDot() const {
    string s =
        "digraph AVL {\n"
        "  label=\"Arbol AVL - Historial de Obras Evaluadas por Admin\\n"
        "(Guarda ID + Nombre + Historial de estados)\";\n"
        "  labelloc=t; fontname=\"Helvetica\"; fontsize=16;\n"
        "  node [shape=plaintext, fontname=\"Helvetica\", fontsize=10];\n"
        "  edge [color=\"#3b6ea5\", arrowsize=0.7];\n";
    if (!raiz) s += "  vacio [label=\"Bitacora vacia\"];\n";
    dotRec(raiz, s);
    s += "}\n";
    return s;
}
