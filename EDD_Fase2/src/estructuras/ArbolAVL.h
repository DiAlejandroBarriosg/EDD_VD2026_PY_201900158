#ifndef ARBOL_AVL_H
#define ARBOL_AVL_H

#include <string>
#include "../modelos/Obra.h"

using namespace std;

/** Un estado del historial de una obra: "Aceptado", "vendida: de Jens a Alejandra"... */
class NodoEstado {
public:
    string texto;
    NodoEstado* siguiente;

    explicit NodoEstado(const string& texto) : texto(texto), siguiente(nullptr) {}
};

/** Nodo de la bitácora: ID y título de la obra, y la lista de estados por los que pasó. */
class NodoAVL {
public:
    int idObra;
    string titulo;
    EstadoObra estado; // Último estado: define el color del nodo en el reporte
    NodoEstado* primerEstado; // Lista enlazada, del más antiguo al más reciente
    NodoEstado* ultimoEstado;
    int altura;
    NodoAVL* izquierdo;
    NodoAVL* derecho;

    NodoAVL(int idObra, const string& titulo)
        : idObra(idObra), titulo(titulo), estado(EstadoObra::Pendiente), primerEstado(nullptr),
          ultimoEstado(nullptr), altura(1), izquierdo(nullptr), derecho(nullptr) {}
    ~NodoAVL();

    NodoAVL(const NodoAVL&) = delete;
    NodoAVL& operator=(const NodoAVL&) = delete;

    /** Agrega un estado al final del historial y lo deja como estado actual. */
    void agregarEstado(EstadoObra nuevo, const string& texto);
};

/**
 * Árbol AVL de bitácora/historial de obras evaluadas, ordenado por ID de obra.
 * Cuando una obra se vende o el administrador la elimina del Marketplace, se
 * inserta un nuevo estado en su nodo.
 * Factor de equilibrio (FE) = altura(derecho) - altura(izquierdo).
 */
class ArbolAVL {
public:
    ArbolAVL();
    ~ArbolAVL();

    ArbolAVL(const ArbolAVL&) = delete;
    ArbolAVL& operator=(const ArbolAVL&) = delete;

    /**
     * Inserta el estado de una obra. Si la obra no está en el árbol crea su
     * nodo, rebalancea y devuelve true. Si ya está, agrega el estado a su
     * historial y devuelve false.
     */
    bool insertar(int idObra, const string& titulo, EstadoObra estado, const string& texto);

    NodoAVL* buscar(int idObra) const;
    int cantidad() const { return total; }
    int alturaArbol() const { return altura(raiz); }
    bool estaVacio() const { return raiz == nullptr; }

    string preorden() const;
    string inorden() const;
    string postorden() const;

    /** Reporte: ID, nombre, historial de estados y FE, con color según el último estado. */
    string generarDot() const;

    static int factorEquilibrio(const NodoAVL* n);

private:
    NodoAVL* raiz;
    int total;

    static int altura(const NodoAVL* n) {
        if (n == nullptr) return 0;
        return n->altura;
    }
    static void actualizarAltura(NodoAVL* n);
    static NodoAVL* rotarDerecha(NodoAVL* y);
    static NodoAVL* rotarIzquierda(NodoAVL* x);
    static NodoAVL* balancear(NodoAVL* n);
    static NodoAVL* insertarRec(NodoAVL* n, int id, const string& titulo, EstadoObra estado,
                                const string& texto, bool& insertado);
    static string colorEstado(EstadoObra estado);
    static void liberar(NodoAVL* n);
    static void preordenRec(NodoAVL* n, string& s);
    static void inordenRec(NodoAVL* n, string& s);
    static void postordenRec(NodoAVL* n, string& s);
    static void dotRec(NodoAVL* n, string& s);
};

#endif
