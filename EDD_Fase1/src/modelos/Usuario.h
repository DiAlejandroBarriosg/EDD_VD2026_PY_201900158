#ifndef USUARIO_H
#define USUARIO_H

#include <string>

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
    std::string nombre;
    std::string correo;
    std::string contrasena;
    NodoArtista* cartera; // Enlace BST -> Lista de Listas (puede ser nullptr)

    Usuario(int id, const std::string& nombre, const std::string& correo,
            const std::string& contrasena)
        : id(id), nombre(nombre), correo(correo), contrasena(contrasena),
          cartera(nullptr) {}

    /** Cantidad de obras producidas (se lee de su cartera). */
    int cantidadObras() const;
};

#endif
