#include "ArbolBST.h"
#include "ListaDeListas.h"
#include "../utilidades/Graphviz.h"

int Usuario::cantidadObras() const {
    if (cartera == nullptr) return 0;
    return cartera->cantidadObras;
}

ArbolBST::ArbolBST() : raiz(nullptr), total(0) {}

ArbolBST::~ArbolBST() { liberar(raiz); }

void ArbolBST::liberar(NodoBST* nodo) {
    if (!nodo) return;
    liberar(nodo->izquierdo);
    liberar(nodo->derecho);
    delete nodo->usuario;
    delete nodo;
}

bool ArbolBST::insertar(Usuario* usuario) {
    if (!usuario) return false;

    // Árbol vacío: el nuevo nodo es la raíz
    if (raiz == nullptr) {
        raiz = new NodoBST(usuario);
        total++;
        return true;
    }

    // Se baja por el árbol hasta encontrar un hijo libre
    NodoBST* actual = raiz;
    while (true) {
        if (usuario->id == actual->usuario->id) return false; // ID repetido

        if (usuario->id < actual->usuario->id) {
            if (actual->izquierdo == nullptr) {
                actual->izquierdo = new NodoBST(usuario);
                total++;
                return true;
            }
            actual = actual->izquierdo;
        } else {
            if (actual->derecho == nullptr) {
                actual->derecho = new NodoBST(usuario);
                total++;
                return true;
            }
            actual = actual->derecho;
        }
    }
}

Usuario* ArbolBST::buscar(int id) const {
    NodoBST* actual = raiz;
    while (actual) {
        if (id == actual->usuario->id) return actual->usuario;
        if (id < actual->usuario->id) {
            actual = actual->izquierdo;
        } else {
            actual = actual->derecho;
        }
    }
    return nullptr;
}

Usuario* ArbolBST::buscarCorreoRec(NodoBST* nodo, const std::string& correo) {
    if (!nodo) return nullptr;
    if (nodo->usuario->correo == correo) return nodo->usuario;
    if (Usuario* u = buscarCorreoRec(nodo->izquierdo, correo)) return u;
    return buscarCorreoRec(nodo->derecho, correo);
}

Usuario* ArbolBST::buscarPorCorreo(const std::string& correo) const {
    return buscarCorreoRec(raiz, correo);
}

NodoBST* ArbolBST::eliminarRec(NodoBST* nodo, int id, bool& eliminado) {
    if (!nodo) return nullptr;
    if (id < nodo->usuario->id) {
        nodo->izquierdo = eliminarRec(nodo->izquierdo, id, eliminado);
    } else if (id > nodo->usuario->id) {
        nodo->derecho = eliminarRec(nodo->derecho, id, eliminado);
    } else {
        eliminado = true;
        // Caso 1 y 2: cero o un hijo
        if (!nodo->izquierdo || !nodo->derecho) {
            NodoBST* hijo = nodo->izquierdo;
            if (hijo == nullptr) {
                hijo = nodo->derecho;
            }
            delete nodo->usuario;
            delete nodo;
            return hijo;
        }
        // Caso 3: dos hijos -> se intercambia con el sucesor inorden
        NodoBST* sucesor = nodo->derecho;
        while (sucesor->izquierdo) sucesor = sucesor->izquierdo;
        Usuario* temp = nodo->usuario;
        nodo->usuario = sucesor->usuario;
        sucesor->usuario = temp; // ahora el sucesor guarda el usuario a borrar
        nodo->derecho = eliminarRec(nodo->derecho, id, eliminado);
    }
    return nodo;
}

bool ArbolBST::eliminar(int id) {
    bool eliminado = false;
    raiz = eliminarRec(raiz, id, eliminado);
    if (eliminado) total--;
    return eliminado;
}

// ---------------------------------------------------------------------------
// Recorridos
// ---------------------------------------------------------------------------

namespace {
void agregar(std::string& s, const Usuario* u) {
    if (!s.empty()) s += " -> ";
    s += std::to_string(u->id) + " - " + u->nombre;
}
} // namespace

void ArbolBST::preordenRec(NodoBST* n, std::string& s) {
    if (!n) return;
    agregar(s, n->usuario);
    preordenRec(n->izquierdo, s);
    preordenRec(n->derecho, s);
}
void ArbolBST::inordenRec(NodoBST* n, std::string& s) {
    if (!n) return;
    inordenRec(n->izquierdo, s);
    agregar(s, n->usuario);
    inordenRec(n->derecho, s);
}
void ArbolBST::postordenRec(NodoBST* n, std::string& s) {
    if (!n) return;
    postordenRec(n->izquierdo, s);
    postordenRec(n->derecho, s);
    agregar(s, n->usuario);
}

std::string ArbolBST::preorden() const { std::string s; preordenRec(raiz, s); return s; }
std::string ArbolBST::inorden() const { std::string s; inordenRec(raiz, s); return s; }
std::string ArbolBST::postorden() const { std::string s; postordenRec(raiz, s); return s; }

// ---------------------------------------------------------------------------
// Graphviz con semáforo
// ---------------------------------------------------------------------------

std::string ArbolBST::colorSemaforo(int obras) {
    if (obras <= 2) return "#f9d71c"; // amarillo
    if (obras <= 5) return "#42a5f5"; // azul
    return "#4caf50";                 // verde
}

std::string ArbolBST::nombreSemaforo(int obras) {
    if (obras <= 2) return "Amarillo";
    if (obras <= 5) return "Azul";
    return "Verde";
}

void ArbolBST::dotRec(NodoBST* n, std::string& s) {
    if (!n) return;
    const Usuario* u = n->usuario;
    std::string id = "U" + std::to_string(u->id);
    int obras = u->cantidadObras();

    // Etiqueta tipo tarjeta: datos arriba, puertos Izq | Der abajo
    s += "  " + id + " [label=<<table border=\"0\" cellborder=\"1\" cellspacing=\"0\" "
         "cellpadding=\"4\" bgcolor=\"" + colorSemaforo(obras) + "\">"
         "<tr><td colspan=\"2\">ID: " + std::to_string(u->id) + "<br/>" +
         Graphviz::escaparHtml(u->nombre) + " / Rol: Artista<br/>Obras: " +
         std::to_string(obras) + " (" + nombreSemaforo(obras) + ")</td></tr>"
         "<tr><td port=\"izq\">Izq</td><td port=\"der\">Der</td></tr></table>>];\n";

    if (n->izquierdo) {
        s += "  " + id + ":izq -> U" + std::to_string(n->izquierdo->usuario->id) + ";\n";
        dotRec(n->izquierdo, s);
    }
    if (n->derecho) {
        s += "  " + id + ":der -> U" + std::to_string(n->derecho->usuario->id) + ";\n";
        dotRec(n->derecho, s);
    }
}

std::string ArbolBST::generarDot() const {
    std::string s =
        "digraph BST {\n"
        "  label=\"Arbol Binario de Busqueda (BST) de Usuarios - Semaforo de Actividad\";\n"
        "  labelloc=t; fontname=\"Helvetica\"; fontsize=16;\n"
        "  node [shape=plaintext, fontname=\"Helvetica\", fontsize=10];\n"
        "  edge [color=\"#3b6ea5\", arrowsize=0.7];\n";
    if (!raiz) s += "  vacio [label=\"Arbol vacio\"];\n";
    dotRec(raiz, s);
    s += "}\n";
    return s;
}
