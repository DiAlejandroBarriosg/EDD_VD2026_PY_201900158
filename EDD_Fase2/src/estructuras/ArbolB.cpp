#include "ArbolB.h"

#include "../modelos/Obra.h"
#include "../utilidades/Graphviz.h"
#include "../utilidades/Texto.h"

using namespace std;

// ---------------------------------------------------------------------------
// Lista de resultados
// ---------------------------------------------------------------------------

ListaPublicaciones::~ListaPublicaciones() {
    NodoPublicacion* actual = primero;
    while (actual != nullptr) {
        NodoPublicacion* siguiente = actual->siguiente;
        delete actual;
        actual = siguiente;
    }
}

void ListaPublicaciones::agregar(Publicacion* publicacion) {
    NodoPublicacion* nuevo = new NodoPublicacion(publicacion);
    if (primero == nullptr) {
        primero = nuevo;
    } else {
        ultimo->siguiente = nuevo;
    }
    ultimo = nuevo;
    cantidad++;
}

// ---------------------------------------------------------------------------
// Construcción y búsqueda
// ---------------------------------------------------------------------------

NodoArbolB::NodoArbolB() : cantidad(0) {
    for (int i = 0; i < MAX_CLAVES + 1; i++) claves[i] = nullptr;
    for (int i = 0; i < ORDEN + 1; i++) hijos[i] = nullptr;
}

ArbolB::ArbolB() : raiz(nullptr), total(0) {}

ArbolB::~ArbolB() { liberar(raiz); }

void ArbolB::liberar(NodoArbolB* nodo) {
    if (nodo == nullptr) return;
    for (int i = 0; i <= nodo->cantidad; i++) liberar(nodo->hijos[i]);
    for (int i = 0; i < nodo->cantidad; i++) delete nodo->claves[i];
    delete nodo;
}

/** Orden del árbol: primero el precio y, si es igual, el ID de la obra. */
bool ArbolB::esMenor(double precioA, int idA, double precioB, int idB) {
    if (precioA != precioB) return precioA < precioB;
    return idA < idB;
}

Publicacion* ArbolB::buscar(double precio, int idObra) const {
    NodoArbolB* actual = raiz;
    while (actual != nullptr) {
        // Se avanza hasta la primera clave que no sea menor que la buscada
        int i = 0;
        while (i < actual->cantidad &&
               esMenor(actual->claves[i]->precio, actual->claves[i]->idObra, precio, idObra)) {
            i++;
        }
        bool encontrada = i < actual->cantidad && actual->claves[i]->precio == precio &&
                          actual->claves[i]->idObra == idObra;
        if (encontrada) return actual->claves[i];
        actual = actual->hijos[i]; // En una hoja es nullptr y termina el ciclo
    }
    return nullptr;
}

int ArbolB::buscarRango(double minimo, double maximo, ListaPublicaciones& resultado) const {
    return rangoRec(raiz, minimo, maximo, resultado);
}

int ArbolB::rangoRec(NodoArbolB* nodo, double minimo, double maximo, ListaPublicaciones& resultado) {
    if (nodo == nullptr) return 0;
    int visitados = 1;
    for (int i = 0; i < nodo->cantidad; i++) {
        double precio = nodo->claves[i]->precio;
        // El hijo izquierdo tiene precios <= a este: solo sirve si este llega al mínimo
        if (precio >= minimo) visitados += rangoRec(nodo->hijos[i], minimo, maximo, resultado);
        if (precio >= minimo && precio <= maximo) resultado.agregar(nodo->claves[i]);
        if (precio > maximo) return visitados; // Todo lo que sigue es más caro
    }
    visitados += rangoRec(nodo->hijos[nodo->cantidad], minimo, maximo, resultado);
    return visitados;
}

// ---------------------------------------------------------------------------
// Inserción
// ---------------------------------------------------------------------------

void ArbolB::insertar(Publicacion* publicacion) {
    if (raiz == nullptr) raiz = new NodoArbolB();
    insertarRec(raiz, publicacion);
    total++;

    // Si la raíz se desbordó, se divide y el árbol crece un nivel hacia arriba
    if (raiz->cantidad > NodoArbolB::MAX_CLAVES) {
        NodoArbolB* nuevaRaiz = new NodoArbolB();
        nuevaRaiz->hijos[0] = raiz;
        dividirHijo(nuevaRaiz, 0);
        raiz = nuevaRaiz;
    }
}

void ArbolB::insertarRec(NodoArbolB* nodo, Publicacion* nueva) {
    if (nodo->esHoja()) {
        // Se corren a la derecha las claves mayores y se coloca la nueva
        int i = nodo->cantidad;
        while (i > 0 && esMenor(nueva->precio, nueva->idObra, nodo->claves[i - 1]->precio,
                                nodo->claves[i - 1]->idObra)) {
            nodo->claves[i] = nodo->claves[i - 1];
            i--;
        }
        nodo->claves[i] = nueva;
        nodo->cantidad++;
        return;
    }

    int i = 0;
    while (i < nodo->cantidad &&
           esMenor(nodo->claves[i]->precio, nodo->claves[i]->idObra, nueva->precio, nueva->idObra)) {
        i++;
    }
    insertarRec(nodo->hijos[i], nueva);
    if (nodo->hijos[i]->cantidad > NodoArbolB::MAX_CLAVES) dividirHijo(nodo, i);
}

/*
 * El hijo tiene 5 claves (una de más). La del medio sube al padre:
 *
 *        [ ... ]                     [ ... C ... ]
 *           |            --->          /       \
 *     [A B C D E]                  [A B]       [D E]
 */
void ArbolB::dividirHijo(NodoArbolB* padre, int posicion) {
    NodoArbolB* izquierdo = padre->hijos[posicion];
    NodoArbolB* derecho = new NodoArbolB();
    int medio = izquierdo->cantidad / 2;

    // Las claves que están después del medio pasan al nodo derecho
    for (int i = medio + 1; i < izquierdo->cantidad; i++) {
        derecho->claves[derecho->cantidad] = izquierdo->claves[i];
        izquierdo->claves[i] = nullptr;
        derecho->cantidad++;
    }
    // Y también sus hijos (en una hoja todos son nullptr)
    for (int i = medio + 1; i <= izquierdo->cantidad; i++) {
        derecho->hijos[i - medio - 1] = izquierdo->hijos[i];
        izquierdo->hijos[i] = nullptr;
    }

    Publicacion* claveQueSube = izquierdo->claves[medio];
    izquierdo->claves[medio] = nullptr;
    izquierdo->cantidad = medio;

    // Se abre espacio en el padre para la clave y para el nodo nuevo
    for (int i = padre->cantidad; i > posicion; i--) {
        padre->claves[i] = padre->claves[i - 1];
        padre->hijos[i + 1] = padre->hijos[i];
    }
    padre->claves[posicion] = claveQueSube;
    padre->hijos[posicion + 1] = derecho;
    padre->cantidad++;
}

// ---------------------------------------------------------------------------
// Eliminación
// ---------------------------------------------------------------------------

Publicacion* ArbolB::extraer(double precio, int idObra) {
    Publicacion* encontrada = buscar(precio, idObra);
    if (encontrada == nullptr) return nullptr;

    eliminarRec(raiz, precio, idObra);
    total--;

    // Si la raíz quedó sin claves, el árbol baja un nivel (o queda vacío)
    if (raiz->cantidad == 0) {
        NodoArbolB* raizAnterior = raiz;
        raiz = raiz->hijos[0];
        delete raizAnterior;
    }
    return encontrada;
}

void ArbolB::eliminarRec(NodoArbolB* nodo, double precio, int idObra) {
    int i = 0;
    while (i < nodo->cantidad &&
           esMenor(nodo->claves[i]->precio, nodo->claves[i]->idObra, precio, idObra)) {
        i++;
    }
    bool estaAqui = i < nodo->cantidad && nodo->claves[i]->precio == precio &&
                    nodo->claves[i]->idObra == idObra;

    // Caso 1: está en una hoja. Se quita corriendo las demás a la izquierda
    if (nodo->esHoja()) {
        if (!estaAqui) return;
        for (int j = i; j < nodo->cantidad - 1; j++) nodo->claves[j] = nodo->claves[j + 1];
        nodo->claves[nodo->cantidad - 1] = nullptr;
        nodo->cantidad--;
        return;
    }

    if (estaAqui) {
        // Caso 2: está en un nodo interno. Se reemplaza con su predecesor (la mayor
        // clave del hijo izquierdo) y se elimina el predecesor de la hoja
        NodoArbolB* actual = nodo->hijos[i];
        while (!actual->esHoja()) actual = actual->hijos[actual->cantidad];
        Publicacion* predecesor = actual->claves[actual->cantidad - 1];
        nodo->claves[i] = predecesor;
        eliminarRec(nodo->hijos[i], predecesor->precio, predecesor->idObra);
    } else {
        eliminarRec(nodo->hijos[i], precio, idObra);
    }
    repararHijo(nodo, i); // De regreso se corrige el hijo si quedó con pocas claves
}

/** Si el hijo quedó con menos de 2 claves: pide prestado a un hermano o se fusiona. */
void ArbolB::repararHijo(NodoArbolB* padre, int posicion) {
    if (padre->hijos[posicion]->cantidad >= NodoArbolB::MIN_CLAVES) return;

    bool hayIzquierdo = posicion > 0;
    bool hayDerecho = posicion < padre->cantidad;

    if (hayIzquierdo && padre->hijos[posicion - 1]->cantidad > NodoArbolB::MIN_CLAVES) {
        prestarDelIzquierdo(padre, posicion);
    } else if (hayDerecho && padre->hijos[posicion + 1]->cantidad > NodoArbolB::MIN_CLAVES) {
        prestarDelDerecho(padre, posicion);
    } else if (hayIzquierdo) {
        fusionar(padre, posicion - 1); // Se une con el hermano izquierdo
    } else {
        fusionar(padre, posicion); // Se une con el hermano derecho
    }
}

/** La última clave del hermano izquierdo sube al padre y la del padre baja al hijo. */
void ArbolB::prestarDelIzquierdo(NodoArbolB* padre, int posicion) {
    NodoArbolB* hijo = padre->hijos[posicion];
    NodoArbolB* hermano = padre->hijos[posicion - 1];

    // Se abre espacio al inicio del hijo
    hijo->hijos[hijo->cantidad + 1] = hijo->hijos[hijo->cantidad];
    for (int i = hijo->cantidad; i > 0; i--) {
        hijo->claves[i] = hijo->claves[i - 1];
        hijo->hijos[i] = hijo->hijos[i - 1];
    }
    hijo->claves[0] = padre->claves[posicion - 1];
    hijo->hijos[0] = hermano->hijos[hermano->cantidad];
    hijo->cantidad++;

    padre->claves[posicion - 1] = hermano->claves[hermano->cantidad - 1];
    hermano->claves[hermano->cantidad - 1] = nullptr;
    hermano->hijos[hermano->cantidad] = nullptr;
    hermano->cantidad--;
}

/** La primera clave del hermano derecho sube al padre y la del padre baja al hijo. */
void ArbolB::prestarDelDerecho(NodoArbolB* padre, int posicion) {
    NodoArbolB* hijo = padre->hijos[posicion];
    NodoArbolB* hermano = padre->hijos[posicion + 1];

    hijo->claves[hijo->cantidad] = padre->claves[posicion];
    hijo->hijos[hijo->cantidad + 1] = hermano->hijos[0];
    hijo->cantidad++;

    padre->claves[posicion] = hermano->claves[0];

    // Se cierra el espacio que quedó al inicio del hermano
    for (int i = 0; i < hermano->cantidad - 1; i++) hermano->claves[i] = hermano->claves[i + 1];
    for (int i = 0; i < hermano->cantidad; i++) hermano->hijos[i] = hermano->hijos[i + 1];
    hermano->claves[hermano->cantidad - 1] = nullptr;
    hermano->hijos[hermano->cantidad] = nullptr;
    hermano->cantidad--;
}

/** Une hijos[posicion] + la clave del padre + hijos[posicion + 1] en un solo nodo. */
void ArbolB::fusionar(NodoArbolB* padre, int posicion) {
    NodoArbolB* izquierdo = padre->hijos[posicion];
    NodoArbolB* derecho = padre->hijos[posicion + 1];

    izquierdo->claves[izquierdo->cantidad] = padre->claves[posicion];
    izquierdo->cantidad++;

    for (int i = 0; i <= derecho->cantidad; i++) {
        izquierdo->hijos[izquierdo->cantidad + i] = derecho->hijos[i];
    }
    for (int i = 0; i < derecho->cantidad; i++) {
        izquierdo->claves[izquierdo->cantidad + i] = derecho->claves[i];
    }
    izquierdo->cantidad += derecho->cantidad;
    delete derecho;

    // Se cierra el espacio en el padre
    for (int i = posicion; i < padre->cantidad - 1; i++) {
        padre->claves[i] = padre->claves[i + 1];
        padre->hijos[i + 1] = padre->hijos[i + 2];
    }
    padre->claves[padre->cantidad - 1] = nullptr;
    padre->hijos[padre->cantidad] = nullptr;
    padre->cantidad--;
}

// ---------------------------------------------------------------------------
// Auditoría
// ---------------------------------------------------------------------------

int ArbolB::contarNodos(NodoArbolB* nodo) {
    if (nodo == nullptr) return 0;
    int suma = 1;
    for (int i = 0; i <= nodo->cantidad; i++) suma += contarNodos(nodo->hijos[i]);
    return suma;
}

int ArbolB::altura() const {
    // Todas las hojas están al mismo nivel: basta bajar por el primer hijo
    int niveles = 0;
    NodoArbolB* actual = raiz;
    while (actual != nullptr) {
        niveles++;
        actual = actual->hijos[0];
    }
    return niveles;
}

void ArbolB::nivelRec(NodoArbolB* nodo, int nivel, string& s) {
    if (nodo == nullptr) return;
    if (nivel > 0) {
        for (int i = 0; i <= nodo->cantidad; i++) nivelRec(nodo->hijos[i], nivel - 1, s);
        return;
    }
    s += " [";
    for (int i = 0; i < nodo->cantidad; i++) {
        if (i > 0) s += " | ";
        s += Texto::dinero(nodo->claves[i]->precio);
    }
    s += "]";
}

string ArbolB::niveles() const {
    string s = "";
    int cantidadNiveles = altura();
    for (int i = 0; i < cantidadNiveles; i++) {
        s += "Nivel " + to_string(i) + ":";
        nivelRec(raiz, i, s);
        s += "\n";
    }
    return s;
}

string ArbolB::validar() const {
    Publicacion* anterior = nullptr;
    return validarRec(raiz, true, 1, altura(), anterior);
}

/** Recorrido inorden que revisa cada nodo; "anterior" es la última clave recorrida. */
string ArbolB::validarRec(NodoArbolB* nodo, bool esRaiz, int nivel, int nivelHojas, Publicacion*& anterior) {
    if (nodo == nullptr) return "";
    if (nodo->cantidad > NodoArbolB::MAX_CLAVES) return "Un nodo tiene mas de 4 claves.";
    if (esRaiz && nodo->cantidad < 1) return "La raiz no tiene claves.";
    if (!esRaiz && nodo->cantidad < NodoArbolB::MIN_CLAVES) return "Un nodo tiene menos de 2 claves.";
    if (nodo->esHoja() && nivel != nivelHojas) return "Las hojas no estan al mismo nivel.";

    for (int i = 0; i <= nodo->cantidad; i++) {
        if (!nodo->esHoja()) {
            if (nodo->hijos[i] == nullptr) return "A un nodo interno le falta un hijo.";
            string error = validarRec(nodo->hijos[i], false, nivel + 1, nivelHojas, anterior);
            if (!error.empty()) return error;
        }
        if (i < nodo->cantidad) {
            Publicacion* clave = nodo->claves[i];
            bool desordenada = anterior != nullptr &&
                               !esMenor(anterior->precio, anterior->idObra, clave->precio, clave->idObra);
            if (desordenada) return "Las claves no estan ordenadas por precio.";
            anterior = clave;
        }
    }
    return "";
}

// ---------------------------------------------------------------------------
// Graphviz
// ---------------------------------------------------------------------------

void ArbolB::dotRec(NodoArbolB* nodo, string& s) {
    if (nodo == nullptr) return;
    string id = "N" + to_string(nodo->claves[0]->idObra);
    string tabla = "<table border=\"0\" cellborder=\"0\" cellspacing=\"0\" cellpadding=\"4\"><tr>";

    // Renglón de arriba: una celda por clave
    s += "  " + id + " [label=<<table border=\"2\" color=\"#2e6b34\" style=\"rounded\" bgcolor=\"#b9e6bb\" "
         "cellborder=\"0\" cellspacing=\"0\" cellpadding=\"0\"><tr><td>" + tabla;
    for (int i = 0; i < nodo->cantidad; i++) {
        Publicacion* p = nodo->claves[i];
        if (i > 0) s += "<vr/>"; // Línea entre celdas
        s += "<td>K" + to_string(i + 1) + ": ID: " + Obra::codigoObra(p->idObra) + "<br/>Obra: '" +
             Graphviz::escaparHtml(p->titulo) + "'<br/>Precio: $" + Texto::dinero(p->precio) + " (USD)</td>";
    }

    // Renglón de abajo: los punteros P0..P4. De aquí salen las flechas
    s += "</tr></table></td></tr><hr/><tr><td>" + tabla;
    for (int i = 0; i < NodoArbolB::ORDEN; i++) {
        if (i > 0) s += "<vr/>";
        s += "<td port=\"p" + to_string(i) + "\">P" + to_string(i) + "</td>";
    }
    s += "</tr></table></td></tr></table>>];\n";

    for (int i = 0; i <= nodo->cantidad; i++) {
        NodoArbolB* hijo = nodo->hijos[i];
        if (hijo != nullptr) {
            s += "  " + id + ":p" + to_string(i) + ":s -> N" + to_string(hijo->claves[0]->idObra) + ":n;\n";
            dotRec(hijo, s);
        }
    }
}

string ArbolB::generarDot() const {
    string s = "digraph ArbolB {\n"
               "  label=\"Arbol B de orden 5 - Marketplace / Catalogo de Arte Digital\\n"
               "Obras: " + to_string(total) + "   Nodos: " + to_string(cantidadNodos()) +
               "   Altura: " + to_string(altura()) + "\";\n"
               "  labelloc=t; fontname=\"Helvetica\"; fontsize=18; nodesep=0.3; ranksep=0.6;\n"
               "  node [shape=plaintext, margin=0, fontname=\"Helvetica\", fontsize=10];\n"
               "  edge [color=\"#4a78a8\", penwidth=1.5, arrowsize=0.8];\n";
    if (raiz == nullptr) s += "  vacio [label=\"No hay obras publicadas\"];\n";
    dotRec(raiz, s);
    s += "}\n";
    return s;
}
