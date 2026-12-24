#ifndef PUBLICACION_H
#define PUBLICACION_H

#include <string>

using namespace std;

class NodoArtista; // Definido en ListaDeListas.h

/** Obra puesta a la venta. Es la clave del Árbol B, ordenada por precio. */
class Publicacion {
public:
    int idObra;
    string titulo;
    double precio;
    string departamento;  // Departamento de origen: desde aquí se envía la obra
    NodoArtista* artista; // Vendedor. Es un enlace: si cambia su nombre, aquí también

    Publicacion(int idObra, const string& titulo, double precio,
                const string& departamento, NodoArtista* artista)
        : idObra(idObra), titulo(titulo), precio(precio), departamento(departamento),
          artista(artista) {}
};

#endif
