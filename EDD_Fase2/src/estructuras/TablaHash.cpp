#include "TablaHash.h"

#include "../utilidades/Graphviz.h"
#include "../utilidades/Texto.h"

using namespace std;

TablaHash::TablaHash()
    : cubos(crearCubos(TAMANO_INICIAL)), tamano(TAMANO_INICIAL), total(0), totalRehash(0) {}

TablaHash::~TablaHash() {
    for (int i = 0; i < tamano; i++) {
        NodoHash* actual = cubos[i];
        while (actual != nullptr) {
            NodoHash* siguiente = actual->siguiente;
            delete actual->cliente;
            delete actual;
            actual = siguiente;
        }
    }
    delete[] cubos;
}

NodoHash** TablaHash::crearCubos(int cantidad) {
    NodoHash** nuevos = new NodoHash*[cantidad];
    for (int i = 0; i < cantidad; i++) nuevos[i] = nullptr;
    return nuevos;
}

int TablaHash::hash(const string& dpi) const {
    int h = 0;
    for (size_t i = 0; i < dpi.size(); i++) {
        unsigned char c = dpi[i];
        h = (h * 31 + c) % tamano; // El módulo en cada paso evita desbordar el int
    }
    return h;
}

void TablaHash::agregarAlFinal(int indice, NodoHash* nodo) {
    nodo->siguiente = nullptr;
    if (cubos[indice] == nullptr) {
        cubos[indice] = nodo;
        return;
    }
    NodoHash* ultimo = cubos[indice];
    while (ultimo->siguiente != nullptr) ultimo = ultimo->siguiente;
    ultimo->siguiente = nodo;
}

bool TablaHash::insertar(Cliente* cliente) {
    if (buscar(cliente->dpi) != nullptr) return false;
    agregarAlFinal(hash(cliente->dpi), new NodoHash(cliente));
    total++;
    if (total > tamano) crecer(); // Factor de carga mayor que 1
    return true;
}

Cliente* TablaHash::buscar(const string& dpi) const {
    NodoHash* actual = cubos[hash(dpi)];
    while (actual != nullptr) {
        if (actual->cliente->dpi == dpi) return actual->cliente;
        actual = actual->siguiente;
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Rehash
// ---------------------------------------------------------------------------

bool TablaHash::esPrimo(int n) {
    for (int divisor = 2; divisor * divisor <= n; divisor++) {
        if (n % divisor == 0) return false;
    }
    return n >= 2;
}

/** Pasa a una tabla con el primer primo mayor que 2M y reubica todos los nodos. */
void TablaHash::crecer() {
    NodoHash** cubosAnteriores = cubos;
    int tamanoAnterior = tamano;

    int nuevoTamano = tamano * 2 + 1;
    while (!esPrimo(nuevoTamano)) nuevoTamano++;

    cubos = crearCubos(nuevoTamano);
    tamano = nuevoTamano; // Desde aquí hash() usa el tamaño nuevo

    for (int i = 0; i < tamanoAnterior; i++) {
        NodoHash* actual = cubosAnteriores[i];
        while (actual != nullptr) {
            NodoHash* siguiente = actual->siguiente;
            agregarAlFinal(hash(actual->cliente->dpi), actual); // Se reutiliza el nodo
            actual = siguiente;
        }
    }
    delete[] cubosAnteriores;
    totalRehash++;
}

// ---------------------------------------------------------------------------
// Métricas
// ---------------------------------------------------------------------------

double TablaHash::factorCarga() const { return (double)total / tamano; }

int TablaHash::largoCubo(int indice) const {
    int largo = 0;
    NodoHash* actual = cubos[indice];
    while (actual != nullptr) {
        largo++;
        actual = actual->siguiente;
    }
    return largo;
}

int TablaHash::cubosOcupados() const {
    int ocupados = 0;
    for (int i = 0; i < tamano; i++) {
        if (cubos[i] != nullptr) ocupados++;
    }
    return ocupados;
}

int TablaHash::colisiones() const {
    // El primero de cada cubo no chocó con nadie; todos los demás sí
    return total - cubosOcupados();
}

int TablaHash::cadenaMasLarga() const {
    int mayor = 0;
    for (int i = 0; i < tamano; i++) {
        int largo = largoCubo(i);
        if (largo > mayor) mayor = largo;
    }
    return mayor;
}

// ---------------------------------------------------------------------------
// Graphviz
// ---------------------------------------------------------------------------

string TablaHash::generarDot() const {
    string s = "digraph TablaHash {\n"
               "  label=<<font point-size=\"24\">Tabla hash - Gestión de usuarios</font><br/>"
               "<font point-size=\"13\">N = " + to_string(total) + ", M = " + to_string(tamano) +
               ", α = " + Texto::dinero(factorCarga()) + ", colisiones = " + to_string(colisiones()) +
               "</font><br/> >;\n"
               "  labelloc=t; fontname=\"Helvetica\"; nodesep=0.25; ranksep=0.35;\n"
               "  node [style=filled, fillcolor=\"#a9d6a5\", color=\"#2e6b34\", penwidth=1.5, "
               "fontname=\"Helvetica\", fontsize=11];\n"
               "  edge [color=\"#2f6db5\", penwidth=1.6, arrowsize=0.8];\n";

    // Fila de cubos. Las flechas invisibles los mantienen en orden de izquierda a derecha
    string fila = "  { rank=same; ";
    for (int i = 0; i < tamano; i++) {
        string id = "h" + to_string(i);
        s += "  " + id + " [shape=none, style=\"\", margin=0, label=<<table border=\"0\" cellspacing=\"0\">"
             "<tr><td border=\"1\" style=\"rounded\" bgcolor=\"#a9d6a5\" width=\"34\" height=\"34\" "
             "fixedsize=\"true\" port=\"cubo\">H</td></tr>"
             "<tr><td><font color=\"#b71c1c\">" + to_string(i) + "</font></td></tr></table>>];\n";
        fila += id + "; ";
        if (i > 0) s += "  h" + to_string(i - 1) + " -> " + id + " [style=invis];\n";
    }
    s += fila + "}\n";

    for (int i = 0; i < tamano; i++) {
        string anterior = "h" + to_string(i);
        NodoHash* actual = cubos[i];
        while (actual != nullptr) {
            Cliente* c = actual->cliente;
            string id = "c" + c->dpi;
            string relleno = "#a9d6a5";
            string estado = "";
            if (c->estado != EstadoCuenta::Activa) {
                relleno = "#ffcdd2"; // Bloqueada o inhabilitada
                estado = "\\n(" + estadoCuentaATexto(c->estado) + ")";
            }
            s += "  " + id + " [shape=box, style=\"filled,rounded\", fillcolor=\"" + relleno +
                 "\", label=\"" + c->dpi + "\\n" + Graphviz::escaparTexto(c->nombre) + estado + "\"];\n";
            s += "  " + anterior + " -> " + id + " [weight=10];\n";
            anterior = id;
            actual = actual->siguiente;
        }
    }
    s += "}\n";
    return s;
}
