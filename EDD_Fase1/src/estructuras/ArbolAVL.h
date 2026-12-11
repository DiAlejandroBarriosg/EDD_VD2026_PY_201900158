#ifndef ARBOL_AVL_H
#define ARBOL_AVL_H

#include <string>

using namespace std;

/** Nodo de la bitácora: solo ID y título de la obra (más su resultado). */
class NodoAVL {
public:
    int idObra;
    string titulo;
    bool aprobada; // true = Aceptado (verde), false = Rechazado (rojo)
    int altura;
    NodoAVL* izquierdo;
    NodoAVL* derecho;

    NodoAVL(int idObra, const string& titulo, bool aprobada)
        : idObra(idObra), titulo(titulo), aprobada(aprobada), altura(1),
          izquierdo(nullptr), derecho(nullptr) {}
};

/**
 * Árbol AVL de bitácora/historial de obras evaluadas, ordenado por ID de obra.
 * Factor de equilibrio (FE) = altura(derecho) - altura(izquierdo).
 */
class ArbolAVL {
public:
    ArbolAVL();
    ~ArbolAVL();

    ArbolAVL(const ArbolAVL&) = delete;
    ArbolAVL& operator=(const ArbolAVL&) = delete;

    /**
     * Inserta la obra evaluada y rebalancea. Si el ID ya existe solo
     * actualiza su resultado (re-evaluación) y devuelve false.
     */
    bool insertar(int idObra, const string& titulo, bool aprobada);

    NodoAVL* buscar(int idObra) const;
    int cantidad() const { return total; }
    int alturaArbol() const { return altura(raiz); }
    bool estaVacio() const { return raiz == nullptr; }

    string preorden() const;
    string inorden() const;
    string postorden() const;

    /** Reporte: ID, nombre, estado y FE; verde aprobadas, rojo rechazadas. */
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
    static NodoAVL* insertarRec(NodoAVL* n, int id, const string& titulo,
                                bool aprobada, bool& insertado);
    static void liberar(NodoAVL* n);
    static void preordenRec(NodoAVL* n, string& s);
    static void inordenRec(NodoAVL* n, string& s);
    static void postordenRec(NodoAVL* n, string& s);
    static void dotRec(NodoAVL* n, string& s);
};

#endif
