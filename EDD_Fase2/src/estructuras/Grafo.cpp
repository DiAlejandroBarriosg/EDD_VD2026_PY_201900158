#include "Grafo.h"

#include "../utilidades/Graphviz.h"
#include "../utilidades/Texto.h"

using namespace std;

// Distancia "infinita": todavía no se conoce un camino hasta ese departamento
static const double INFINITO = 1e300;

// ---------------------------------------------------------------------------
// Ruta
// ---------------------------------------------------------------------------

Ruta::~Ruta() {
    NodoParada* actual = primera;
    while (actual != nullptr) {
        NodoParada* siguiente = actual->siguiente;
        delete actual;
        actual = siguiente;
    }
}

void Ruta::agregarAlInicio(const string& departamento, double acumulado) {
    NodoParada* nueva = new NodoParada(departamento, acumulado);
    nueva->siguiente = primera;
    primera = nueva;
}

string Ruta::texto() const {
    string s = "";
    NodoParada* actual = primera;
    while (actual != nullptr) {
        if (!s.empty()) s += " -> ";
        s += actual->departamento;
        actual = actual->siguiente;
    }
    return s;
}

bool Ruta::contieneTramo(const string& origen, const string& destino) const {
    NodoParada* actual = primera;
    while (actual != nullptr && actual->siguiente != nullptr) {
        if (actual->departamento == origen && actual->siguiente->departamento == destino) return true;
        actual = actual->siguiente;
    }
    return false;
}

bool Ruta::contieneParada(const string& departamento) const {
    NodoParada* actual = primera;
    while (actual != nullptr) {
        if (actual->departamento == departamento) return true;
        actual = actual->siguiente;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Grafo: vértices y aristas
// ---------------------------------------------------------------------------

Grafo::Grafo()
    : primerDepartamento(nullptr), ultimoDepartamento(nullptr), totalDepartamentos(0), totalAristas(0) {}

Grafo::~Grafo() {
    NodoDepartamento* departamento = primerDepartamento;
    while (departamento != nullptr) {
        NodoArista* arista = departamento->primeraArista;
        while (arista != nullptr) {
            NodoArista* siguienteArista = arista->siguiente;
            delete arista;
            arista = siguienteArista;
        }
        NodoDepartamento* siguiente = departamento->siguiente;
        delete departamento;
        departamento = siguiente;
    }
}

NodoDepartamento* Grafo::buscar(const string& nombre) const {
    string clave = Texto::aClave(nombre);
    NodoDepartamento* actual = primerDepartamento;
    while (actual != nullptr) {
        if (actual->clave == clave) return actual;
        actual = actual->siguiente;
    }
    return nullptr;
}

NodoDepartamento* Grafo::buscarOCrear(const string& nombre) {
    NodoDepartamento* existente = buscar(nombre);
    if (existente != nullptr) return existente;

    NodoDepartamento* nuevo = new NodoDepartamento(Texto::recortar(nombre), Texto::aClave(nombre));
    if (primerDepartamento == nullptr) {
        primerDepartamento = nuevo;
    } else {
        ultimoDepartamento->siguiente = nuevo;
    }
    ultimoDepartamento = nuevo;
    totalDepartamentos++;
    return nuevo;
}

bool Grafo::agregarRuta(const string& origen, const string& destino, double distancia) {
    NodoDepartamento* desde = buscarOCrear(origen);
    NodoDepartamento* hacia = buscarOCrear(destino);

    // Se recorre la lista de adyacencia: si la arista existe solo cambia la distancia
    NodoArista* ultima = nullptr;
    NodoArista* actual = desde->primeraArista;
    while (actual != nullptr) {
        if (actual->destino == hacia) {
            actual->distancia = distancia;
            return false;
        }
        ultima = actual;
        actual = actual->siguiente;
    }

    NodoArista* nueva = new NodoArista(hacia, distancia);
    if (ultima == nullptr) {
        desde->primeraArista = nueva;
    } else {
        ultima->siguiente = nueva;
    }
    totalAristas++;
    return true;
}

// ---------------------------------------------------------------------------
// Dijkstra
// ---------------------------------------------------------------------------

NodoDepartamento* Grafo::masCercanoSinVisitar() const {
    NodoDepartamento* mejor = nullptr;
    NodoDepartamento* actual = primerDepartamento;
    while (actual != nullptr) {
        if (!actual->visitado && actual->distanciaMinima < INFINITO) {
            if (mejor == nullptr || actual->distanciaMinima < mejor->distanciaMinima) {
                mejor = actual;
            }
        }
        actual = actual->siguiente;
    }
    return mejor;
}

Ruta* Grafo::calcularRuta(const string& origen, const string& destino) {
    NodoDepartamento* inicio = buscar(origen);
    NodoDepartamento* fin = buscar(destino);
    if (inicio == nullptr || fin == nullptr) return nullptr;

    // 1. Todos los departamentos empiezan a distancia infinita, menos el origen
    NodoDepartamento* d = primerDepartamento;
    while (d != nullptr) {
        d->distanciaMinima = INFINITO;
        d->visitado = false;
        d->previo = nullptr;
        d = d->siguiente;
    }
    inicio->distanciaMinima = 0;

    // 2. Se visita siempre el departamento más cercano que falte
    NodoDepartamento* actual = masCercanoSinVisitar();
    while (actual != nullptr && actual != fin) {
        actual->visitado = true;

        // 3. Relajación: ¿conviene llegar a los vecinos pasando por "actual"?
        NodoArista* arista = actual->primeraArista;
        while (arista != nullptr) {
            NodoDepartamento* vecino = arista->destino;
            double nuevaDistancia = actual->distanciaMinima + arista->distancia;
            if (!vecino->visitado && nuevaDistancia < vecino->distanciaMinima) {
                vecino->distanciaMinima = nuevaDistancia;
                vecino->previo = actual;
            }
            arista = arista->siguiente;
        }
        actual = masCercanoSinVisitar();
    }

    if (fin->distanciaMinima == INFINITO) return nullptr; // Fuera de cobertura

    // 4. Se arma el camino siguiendo "previo" desde el destino hasta el origen
    Ruta* ruta = new Ruta();
    ruta->distanciaTotal = fin->distanciaMinima;
    NodoDepartamento* paso = fin;
    while (paso != nullptr) {
        ruta->agregarAlInicio(paso->nombre, paso->distanciaMinima);
        paso = paso->previo;
    }
    return ruta;
}

// ---------------------------------------------------------------------------
// Reportes Graphviz
// ---------------------------------------------------------------------------

string Grafo::generarDot(const Ruta* ruta) const {
    string titulo = "Grafo Dirigido - Distancias entre Departamentos de Guatemala";
    if (ruta != nullptr) {
        titulo = "Ruta optima de entrega (Dijkstra): " + Graphviz::escaparTexto(ruta->texto()) +
                 "\\nDistancia total: " + Texto::distancia(ruta->distanciaTotal) + " km";
    }

    string s = "digraph Grafo {\n  label=\"" + titulo + "\";\n"
               "  labelloc=t; fontname=\"Helvetica\"; fontsize=18;\n"
               "  rankdir=LR; nodesep=0.5; ranksep=0.9;\n"
               "  node [shape=circle, style=filled, fillcolor=\"#b5e3b8\", color=\"#2e6b34\", penwidth=1.5,\n"
               "        fontname=\"Helvetica-Bold\", fontsize=12];\n"
               "  edge [color=\"#5b84a8\", fontname=\"Helvetica\", fontsize=11, penwidth=1.3];\n";
    if (primerDepartamento == nullptr) {
        s += "  vacio [shape=box, label=\"No hay rutas cargadas\"];\n";
    }

    NodoDepartamento* d = primerDepartamento;
    while (d != nullptr) {
        string nombre = "\"" + Graphviz::escaparTexto(d->nombre) + "\"";
        s += "  " + nombre;
        if (ruta != nullptr && ruta->contieneParada(d->nombre)) {
            s += " [fillcolor=\"#ffcc80\", color=\"#d84315\", penwidth=3]";
        }
        s += ";\n";

        NodoArista* a = d->primeraArista;
        while (a != nullptr) {
            s += "  " + nombre + " -> \"" + Graphviz::escaparTexto(a->destino->nombre) + "\" [label=\" " +
                 Texto::distancia(a->distancia) + " km \"";
            if (ruta != nullptr && ruta->contieneTramo(d->nombre, a->destino->nombre)) {
                s += ", color=\"#d84315\", fontcolor=\"#d84315\", fontname=\"Helvetica-Bold\", penwidth=4";
            }
            s += "];\n";
            a = a->siguiente;
        }
        d = d->siguiente;
    }
    s += "}\n";
    return s;
}

string Grafo::generarDotAdyacencia() const {
    string s = "digraph ListaAdyacencia {\n"
               "  label=\"Lista de Adyacencia - Red vial\\nDepartamentos: " + to_string(totalDepartamentos) +
               "   Rutas dirigidas: " + to_string(totalAristas) + "\";\n"
               "  labelloc=t; fontname=\"Helvetica\"; fontsize=18;\n"
               "  rankdir=LR; nodesep=0.15; ranksep=0.4;\n"
               "  node [shape=box, style=\"filled,rounded\", fontname=\"Helvetica\", fontsize=11];\n"
               "  edge [color=\"#5b84a8\", arrowsize=0.7];\n";
    if (primerDepartamento == nullptr) {
        s += "  vacio [label=\"No hay rutas cargadas\"];\n";
    }

    // Los vértices van en una columna (rank=same) enlazados hacia abajo
    string columna = "  { rank=same; ";
    int v = 0;
    NodoDepartamento* d = primerDepartamento;
    while (d != nullptr) {
        string idVertice = "v" + to_string(v);
        s += "  " + idVertice + " [label=\"" + Graphviz::escaparTexto(d->nombre) +
             "\", fillcolor=\"#b5e3b8\", color=\"#2e6b34\", fontname=\"Helvetica-Bold\"];\n";
        columna += idVertice + "; ";
        if (d->siguiente != nullptr) {
            s += "  " + idVertice + " -> v" + to_string(v + 1) + ";\n";
        }

        string anterior = idVertice;
        int e = 0;
        NodoArista* a = d->primeraArista;
        while (a != nullptr) {
            string idArista = "a" + to_string(v) + "_" + to_string(e);
            s += "  " + idArista + " [label=\"" + Graphviz::escaparTexto(a->destino->nombre) + "\\n" +
                 Texto::distancia(a->distancia) + " km\", fillcolor=\"#e3eef7\", color=\"#5b84a8\"];\n";
            s += "  " + anterior + " -> " + idArista + ";\n";
            anterior = idArista;
            e++;
            a = a->siguiente;
        }
        v++;
        d = d->siguiente;
    }
    s += columna + "}\n}\n";
    return s;
}
