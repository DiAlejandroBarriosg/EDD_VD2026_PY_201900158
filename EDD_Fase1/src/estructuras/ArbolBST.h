#ifndef ARBOL_BST_H
#define ARBOL_BST_H

#include <functional>
#include <string>
#include "../modelos/Usuario.h"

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
    Usuario* buscarPorCorreo(const std::string& correo) const;

    /** Elimina y libera el usuario. Usa el sucesor inorden con dos hijos. */
    bool eliminar(int id);

    int cantidad() const { return total; }
    bool estaVacio() const { return raiz == nullptr; }

    // Recorridos: devuelven "id - nombre" separados por " -> "
    std::string preorden() const;
    std::string inorden() const;
    std::string postorden() const;

    /** Visita cada usuario en inorden (usado por la GUI para llenar tablas). */
    void paraCadaInorden(const std::function<void(Usuario*)>& visitar) const;

    /** Reporte con semáforo: 0-2 amarillo, 3-5 azul, 6+ verde. */
    std::string generarDot() const;

    /** Color del semáforo según la cantidad de obras. */
    static std::string colorSemaforo(int obras);
    static std::string nombreSemaforo(int obras);

private:
    NodoBST* raiz;
    int total;

    static void liberar(NodoBST* nodo);
    static NodoBST* eliminarRec(NodoBST* nodo, int id, bool& eliminado);
    static Usuario* buscarCorreoRec(NodoBST* nodo, const std::string& correo);
    static void preordenRec(NodoBST* n, std::string& s);
    static void inordenRec(NodoBST* n, std::string& s);
    static void postordenRec(NodoBST* n, std::string& s);
    static void visitarRec(NodoBST* n, const std::function<void(Usuario*)>& visitar);
    static void dotRec(NodoBST* n, std::string& s);
};

#endif
