#ifndef ARBOL_BST_H
#define ARBOL_BST_H

#include <string>
#include "../modelos/Usuario.h"

using namespace std;

class NodoBST {
public:
    Usuario* usuario; // El árbol es dueño del usuario
    NodoBST* izquierdo;
    NodoBST* derecho;

    explicit NodoBST(Usuario* u) : usuario(u), izquierdo(nullptr), derecho(nullptr) {}
};

/**
 * Árbol Binario de Búsqueda de usuarios ordenado por ID.
 * IDs duplicados no se permiten.
 */
class ArbolBST {
public:
    ArbolBST();
    ~ArbolBST();

    ArbolBST(const ArbolBST&) = delete;
    ArbolBST& operator=(const ArbolBST&) = delete;

    /** Inserta el usuario. Devuelve false (y NO lo libera) si el ID ya existe. */
    bool insertar(Usuario* usuario);

    Usuario* buscar(int id) const;
    /** Búsqueda por correo: recorrido completo O(n), se usa para el login. */
    Usuario* buscarPorCorreo(const string& correo) const;

    /** Elimina y libera el usuario. Usa el sucesor inorden con dos hijos. */
    bool eliminar(int id);

    int cantidad() const { return total; }
    bool estaVacio() const { return raiz == nullptr; }

    // Recorridos: devuelven "id - nombre" separados por " -> "
    string preorden() const;
    string inorden() const;
    string postorden() const;

    /** Raíz del árbol (la usa el servidor para recorrerlo en inorden y llenar la tabla). */
    NodoBST* obtenerRaiz() const { return raiz; }

    /** Reporte con semáforo: 0-2 amarillo, 3-5 azul, 6+ verde. */
    string generarDot() const;

    /** Color del semáforo según la cantidad de obras. */
    static string colorSemaforo(int obras);
    static string nombreSemaforo(int obras);

private:
    NodoBST* raiz;
    int total;

    static void liberar(NodoBST* nodo);
    static NodoBST* eliminarRec(NodoBST* nodo, int id, bool& eliminado);
    static Usuario* buscarCorreoRec(NodoBST* nodo, const string& correo);
    static void preordenRec(NodoBST* n, string& s);
    static void inordenRec(NodoBST* n, string& s);
    static void postordenRec(NodoBST* n, string& s);
    static void dotRec(NodoBST* n, string& s);
};

#endif
