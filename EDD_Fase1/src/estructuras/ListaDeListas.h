#ifndef LISTA_DE_LISTAS_H
#define LISTA_DE_LISTAS_H

#include <string>
#include "../modelos/Obra.h"

/** Nodo de la lista interna (doblemente enlazada, NO circular): una obra. */
class NodoObra {
public:
    Obra* obra; // La lista es dueña de la obra
    NodoObra* siguiente;
    NodoObra* anterior;

    explicit NodoObra(Obra* obra) : obra(obra), siguiente(nullptr), anterior(nullptr) {}
    ~NodoObra() { delete obra; }
};

/**
 * Nodo de la cabecera (lista circular doblemente enlazada): un artista.
 * Contiene la lista interna de sus obras.
 */
class NodoArtista {
public:
    int idArtista;
    std::string nombre;
    NodoArtista* siguiente;
    NodoArtista* anterior;
    NodoObra* primeraObra;
    NodoObra* ultimaObra;
    int cantidadObras;

    NodoArtista(int idArtista, const std::string& nombre)
        : idArtista(idArtista), nombre(nombre), siguiente(this), anterior(this),
          primeraObra(nullptr), ultimaObra(nullptr), cantidadObras(0) {}
    ~NodoArtista();

    /** Agrega la obra al final de la lista interna. */
    void agregarObra(Obra* obra);
    /** Busca una obra por su id dentro de esta cartera. */
    Obra* buscarObra(int idObra) const;
    /** Elimina (y libera) una obra de esta cartera. */
    bool eliminarObra(int idObra);
};

/**
 * Lista de Listas: cabecera circular doblemente enlazada de artistas, cada
 * uno con una lista interna doblemente enlazada de obras.
 */
class ListaDeListas {
public:
    ListaDeListas();
    ~ListaDeListas();

    ListaDeListas(const ListaDeListas&) = delete;
    ListaDeListas& operator=(const ListaDeListas&) = delete;

    /** Agrega un artista al final de la cabecera. Si ya existe, lo devuelve. */
    NodoArtista* agregarArtista(int idArtista, const std::string& nombre);
    NodoArtista* buscarArtista(int idArtista) const;
    /** Elimina al artista y libera todas sus obras. */
    bool eliminarArtista(int idArtista);

    /** Busca una obra en todas las carteras. */
    Obra* buscarObra(int idObra) const;

    NodoArtista* primero() const { return cabeza; }
    int cantidadArtistas() const { return totalArtistas; }
    bool estaVacia() const { return cabeza == nullptr; }

    /** DOT con todas las carteras (vista del administrador). */
    std::string generarDot() const;
    /** DOT solo con la cartera de un artista (vista del artista). */
    std::string generarDotArtista(int idArtista) const;

private:
    NodoArtista* cabeza; // nullptr si está vacía; cabeza->anterior es el último
    int totalArtistas;

    static std::string dotArtistaYObras(const NodoArtista* a);
};

#endif
