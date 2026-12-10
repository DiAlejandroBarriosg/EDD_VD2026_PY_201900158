#include "ArbolAVL.h"
#include "../modelos/Obra.h"
#include "../utilidades/Graphviz.h"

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

NodoAVL* ArbolAVL::insertarRec(NodoAVL* n, int id, const std::string& titulo,
                               bool aprobada, bool& insertado) {
    if (!n) {
        insertado = true;
        return new NodoAVL(id, titulo, aprobada);
    }
    if (id < n->idObra) {
        n->izquierdo = insertarRec(n->izquierdo, id, titulo, aprobada, insertado);
    } else if (id > n->idObra) {
        n->derecho = insertarRec(n->derecho, id, titulo, aprobada, insertado);
    } else {
        n->aprobada = aprobada; // Re-evaluación: solo cambia el resultado
        n->titulo = titulo;
        return n;
    }
    return balancear(n);
}

bool ArbolAVL::insertar(int idObra, const std::string& titulo, bool aprobada) {
    bool insertado = false;
    raiz = insertarRec(raiz, idObra, titulo, aprobada, insertado);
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
void agregar(std::string& s, const NodoAVL* n) {
    if (!s.empty()) s += " -> ";
    s += Obra::codigoObra(n->idObra) + " - " + n->titulo;
}
} // namespace

void ArbolAVL::preordenRec(NodoAVL* n, std::string& s) {
    if (!n) return;
    agregar(s, n);
    preordenRec(n->izquierdo, s);
    preordenRec(n->derecho, s);
}
void ArbolAVL::inordenRec(NodoAVL* n, std::string& s) {
    if (!n) return;
    inordenRec(n->izquierdo, s);
    agregar(s, n);
    inordenRec(n->derecho, s);
}
void ArbolAVL::postordenRec(NodoAVL* n, std::string& s) {
    if (!n) return;
    postordenRec(n->izquierdo, s);
    postordenRec(n->derecho, s);
    agregar(s, n);
}

std::string ArbolAVL::preorden() const { std::string s; preordenRec(raiz, s); return s; }
std::string ArbolAVL::inorden() const { std::string s; inordenRec(raiz, s); return s; }
std::string ArbolAVL::postorden() const { std::string s; postordenRec(raiz, s); return s; }

// ---------------------------------------------------------------------------
// Graphviz
// ---------------------------------------------------------------------------

void ArbolAVL::dotRec(NodoAVL* n, std::string& s) {
    if (!n) return;
    std::string id = "N" + std::to_string(n->idObra);
    std::string fondo = "#ffcdd2"; // rojo: rechazada
    std::string estado = "Rechazado";
    if (n->aprobada) {
        fondo = "#c8e6c9"; // verde: aprobada
        estado = "Aceptado";
    }

    s += "  " + id + " [label=<<table border=\"0\" cellborder=\"1\" cellspacing=\"0\" "
         "cellpadding=\"4\" bgcolor=\"" + fondo + "\">"
         "<tr><td colspan=\"2\">ID: " + Obra::codigoObra(n->idObra) + "<br/>Nombre: " +
         Graphviz::escaparHtml(n->titulo) + "<br/>Estado: " + estado +
         "<br/>FE: " + std::to_string(factorEquilibrio(n)) + "</td></tr>"
         "<tr><td port=\"izq\">Izq</td><td port=\"der\">Der</td></tr></table>>];\n";

    if (n->izquierdo) {
        s += "  " + id + ":izq -> N" + std::to_string(n->izquierdo->idObra) + ";\n";
        dotRec(n->izquierdo, s);
    }
    if (n->derecho) {
        s += "  " + id + ":der -> N" + std::to_string(n->derecho->idObra) + ";\n";
        dotRec(n->derecho, s);
    }
}

std::string ArbolAVL::generarDot() const {
    std::string s =
        "digraph AVL {\n"
        "  label=\"Arbol AVL - Historial de Obras Evaluadas por Admin\\n"
        "(Guarda ID + Nombre + Estado)\";\n"
        "  labelloc=t; fontname=\"Helvetica\"; fontsize=16;\n"
        "  node [shape=plaintext, fontname=\"Helvetica\", fontsize=10];\n"
        "  edge [color=\"#3b6ea5\", arrowsize=0.7];\n";
    if (!raiz) s += "  vacio [label=\"Bitacora vacia\"];\n";
    dotRec(raiz, s);
    s += "}\n";
    return s;
}
