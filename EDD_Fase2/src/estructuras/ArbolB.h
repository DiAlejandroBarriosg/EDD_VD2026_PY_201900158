#ifndef ARBOL_B_H
#define ARBOL_B_H

#include <string>
#include "../modelos/Publicacion.h"

using namespace std;

/** Nodo de la lista de resultados de una búsqueda. */
class NodoPublicacion {
public:
    Publicacion* publicacion; // Solo es un enlace: la dueña es el Árbol B
    NodoPublicacion* siguiente;

    explicit NodoPublicacion(Publicacion* p) : publicacion(p), siguiente(nullptr) {}
};

/** Lista enlazada simple con el resultado de una búsqueda por rango, ordenada por precio. */
class ListaPublicaciones {
public:
    NodoPublicacion* primero;
    NodoPublicacion* ultimo;
    int cantidad;

    ListaPublicaciones() : primero(nullptr), ultimo(nullptr), cantidad(0) {}
    ~ListaPublicaciones();

    ListaPublicaciones(const ListaPublicaciones&) = delete;
    ListaPublicaciones& operator=(const ListaPublicaciones&) = delete;

    void agregar(Publicacion* publicacion);
};

/** Página del Árbol B de orden 5: hasta 4 claves y 5 hijos. */
class NodoArbolB {
public:
    static const int ORDEN = 5;
    static const int MAX_CLAVES = ORDEN - 1; // 4
    static const int MIN_CLAVES = 2;         // ceil(5 / 2) - 1. La raíz puede tener menos

    int cantidad; // Claves usadas
    // Un espacio extra: el nodo se desborda a 5 claves un momento y luego se divide
    Publicacion* claves[MAX_CLAVES + 1];
    NodoArbolB* hijos[ORDEN + 1];

    NodoArbolB();
    bool esHoja() const { return hijos[0] == nullptr; }
};

/**
 * Árbol B de orden 5 con el catálogo del Marketplace.
 * Se ordena por precio; si dos obras cuestan lo mismo, desempata el ID de la obra.
 */
class ArbolB {
public:
    ArbolB();
    ~ArbolB();

    ArbolB(const ArbolB&) = delete;
    ArbolB& operator=(const ArbolB&) = delete;

    /** El árbol se vuelve dueño de la publicación. */
    void insertar(Publicacion* publicacion);

    /** Busca una publicación exacta. nullptr si no existe. */
    Publicacion* buscar(double precio, int idObra) const;

    /**
     * Quita la publicación del árbol y la devuelve SIN liberarla (quien llama la
     * usa y la libera). nullptr si no existe.
     */
    Publicacion* extraer(double precio, int idObra);

    /**
     * Agrega a "resultado" las publicaciones con minimo <= precio <= maximo.
     * No entra a los hijos que quedan fuera del rango. Devuelve los nodos visitados.
     */
    int buscarRango(double minimo, double maximo, ListaPublicaciones& resultado) const;

    // --- Auditoría ----------------------------------------------------------
    int cantidadClaves() const { return total; }
    int cantidadNodos() const { return contarNodos(raiz); }
    int altura() const;
    /** Claves de cada nivel: "Nivel 0: [25.00 | 30.00]". */
    string niveles() const;
    /** Revisa las reglas del Árbol B. Devuelve "" si todas se cumplen. */
    string validar() const;

    /** Reporte: claves K1..K4 (ID, obra y precio) y punteros P0..P4 por nodo. */
    string generarDot() const;

private:
    NodoArbolB* raiz;
    int total;

    static bool esMenor(double precioA, int idA, double precioB, int idB);
    static void insertarRec(NodoArbolB* nodo, Publicacion* nueva);
    static void dividirHijo(NodoArbolB* padre, int posicion);
    static void eliminarRec(NodoArbolB* nodo, double precio, int idObra);
    static void repararHijo(NodoArbolB* padre, int posicion);
    static void prestarDelIzquierdo(NodoArbolB* padre, int posicion);
    static void prestarDelDerecho(NodoArbolB* padre, int posicion);
    static void fusionar(NodoArbolB* padre, int posicion);

    static int rangoRec(NodoArbolB* nodo, double minimo, double maximo, ListaPublicaciones& resultado);
    static int contarNodos(NodoArbolB* nodo);
    static void nivelRec(NodoArbolB* nodo, int nivel, string& s);
    static string validarRec(NodoArbolB* nodo, bool esRaiz, int nivel, int nivelHojas, Publicacion*& anterior);
    static void dotRec(NodoArbolB* nodo, string& s);
    static void liberar(NodoArbolB* nodo);
};

#endif
