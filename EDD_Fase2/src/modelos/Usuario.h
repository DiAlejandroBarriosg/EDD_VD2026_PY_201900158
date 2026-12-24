#ifndef USUARIO_H
#define USUARIO_H

#include <string>

using namespace std;

class NodoArtista; // Definido en ListaDeListas.h

/**
 * Datos de un usuario con rol Artista.
 *
 * El administrador NO es un Usuario del BST: sus credenciales son fijas
 * (ver Sesion / enunciado). Cada usuario apunta a su nodo de cabecera en la
 * Lista de Listas, de modo que desde el BST se llega a su cartera en O(1).
 */
class Usuario {
public:
    int id;
    string nombre;
    string correo;
    string contrasena;
    NodoArtista* cartera; // Enlace BST -> Lista de Listas (puede ser nullptr)

    Usuario(int id, const string& nombre, const string& correo,
            const string& contrasena)
        : id(id), nombre(nombre), correo(correo), contrasena(contrasena),
          cartera(nullptr) {}

    /** Cantidad de obras producidas (se lee de su cartera). */
    int cantidadObras() const;
};

#endif
