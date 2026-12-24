#ifndef TABLA_HASH_H
#define TABLA_HASH_H

#include <string>
#include "../modelos/Cliente.h"

using namespace std;

/** Nodo de la lista enlazada de un cubo. */
class NodoHash {
public:
    Cliente* cliente; // La tabla es dueña del cliente
    NodoHash* siguiente;

    explicit NodoHash(Cliente* cliente) : cliente(cliente), siguiente(nullptr) {}
};

/**
 * Tabla Hash de clientes con encadenamiento separado: un arreglo de cubos y,
 * en cada cubo, una lista enlazada con los clientes que cayeron ahí.
 *
 * Función hash: polinómica (regla de Horner, base 31) sobre el DPI, módulo M.
 * Cuando el factor de carga pasa de 1, la tabla crece (rehash) para que las
 * listas sigan siendo cortas y la búsqueda siga siendo O(1) en promedio.
 */
class TablaHash {
public:
    TablaHash();
    ~TablaHash();

    TablaHash(const TablaHash&) = delete;
    TablaHash& operator=(const TablaHash&) = delete;

    /** Índice del cubo de un DPI: un número entre 0 y M - 1. */
    int hash(const string& dpi) const;

    /** Inserta al final de su cubo. Devuelve false (y NO lo libera) si el DPI ya existe. */
    bool insertar(Cliente* cliente);

    /** Búsqueda O(1) en promedio: solo recorre la lista de un cubo. */
    Cliente* buscar(const string& dpi) const;

    // --- Métricas ---------------------------------------------------------
    int cantidad() const { return total; }        // N
    int cantidadCubos() const { return tamano; }  // M
    double factorCarga() const;                   // N / M
    /** Clientes que comparten cubo con uno anterior (los que están encadenados). */
    int colisiones() const;
    int cubosOcupados() const;
    int cadenaMasLarga() const;
    int cantidadRehash() const { return totalRehash; }
    int largoCubo(int indice) const;

    /** Primer nodo de un cubo (para recorrer la tabla). */
    NodoHash* cubo(int indice) const { return cubos[indice]; }

    /** Reporte: cubos en fila y las cadenas hacia abajo. */
    string generarDot() const;

private:
    NodoHash** cubos; // Arreglo dinámico de listas
    int tamano;
    int total;
    int totalRehash;

    static const int TAMANO_INICIAL = 13; // Primo: reparte mejor las claves

    void agregarAlFinal(int indice, NodoHash* nodo);
    void crecer();
    static bool esPrimo(int n);
    static NodoHash** crearCubos(int cantidad);
};

#endif
