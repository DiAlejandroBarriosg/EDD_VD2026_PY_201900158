#ifndef CLIENTE_H
#define CLIENTE_H

#include <string>
#include "../estructuras/Grafo.h"

using namespace std;

/** Estado de la cuenta. Solo una cuenta Activa puede iniciar sesión. */
enum class EstadoCuenta { Activa, Bloqueada, Inhabilitada };

inline string estadoCuentaATexto(EstadoCuenta e) {
    switch (e) {
        case EstadoCuenta::Bloqueada:    return "Bloqueada";
        case EstadoCuenta::Inhabilitada: return "Inhabilitada";
        default:                         return "Activa";
    }
}

/** Compra de una obra. Guarda copia de los datos y la ruta de entrega calculada. */
class Compra {
public:
    int id;
    int idObra;
    string titulo;
    string artista;
    double precio;
    string origen;
    string destino;
    Ruta* ruta; // La compra es dueña de la ruta
    Compra* siguiente;

    Compra(int id, int idObra, const string& titulo, const string& artista, double precio,
           const string& origen, const string& destino, Ruta* ruta)
        : id(id), idObra(idObra), titulo(titulo), artista(artista), precio(precio),
          origen(origen), destino(destino), ruta(ruta), siguiente(nullptr) {}
    ~Compra() { delete ruta; }

    Compra(const Compra&) = delete;
    Compra& operator=(const Compra&) = delete;
};

/** Usuario con rol Cliente. Vive en la Tabla Hash; su clave es el DPI. */
class Cliente {
public:
    string dpi;
    string nombre;
    string contrasena;
    EstadoCuenta estado;
    Compra* primeraCompra; // Lista enlazada de compras
    Compra* ultimaCompra;
    int cantidadCompras;

    Cliente(const string& dpi, const string& nombre, const string& contrasena)
        : dpi(dpi), nombre(nombre), contrasena(contrasena), estado(EstadoCuenta::Activa),
          primeraCompra(nullptr), ultimaCompra(nullptr), cantidadCompras(0) {}

    ~Cliente() {
        Compra* actual = primeraCompra;
        while (actual != nullptr) {
            Compra* siguiente = actual->siguiente;
            delete actual;
            actual = siguiente;
        }
    }

    Cliente(const Cliente&) = delete;
    Cliente& operator=(const Cliente&) = delete;

    void agregarCompra(Compra* compra) {
        if (primeraCompra == nullptr) {
            primeraCompra = compra;
        } else {
            ultimaCompra->siguiente = compra;
        }
        ultimaCompra = compra;
        cantidadCompras++;
    }

    Compra* buscarCompra(int id) const {
        Compra* actual = primeraCompra;
        while (actual != nullptr) {
            if (actual->id == id) return actual;
            actual = actual->siguiente;
        }
        return nullptr;
    }

    /** true si este cliente compró la obra. */
    bool comproObra(int idObra) const {
        Compra* actual = primeraCompra;
        while (actual != nullptr) {
            if (actual->idObra == idObra) return true;
            actual = actual->siguiente;
        }
        return false;
    }
};

#endif
