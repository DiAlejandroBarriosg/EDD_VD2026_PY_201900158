#ifndef OBRA_H
#define OBRA_H

#include <string>
#include "../estructuras/MatrizDispersa.h"
#include "Publicacion.h"

using namespace std;

/**
 * Estado de una obra:
 *   Pendiente -> Rechazado (definitivo)
 *   Pendiente -> Aceptado -> Publicado -> Vendido
 *                                      -> Eliminado (la quitó el administrador)
 */
enum class EstadoObra { Pendiente, Aceptado, Rechazado, Publicado, Vendido, Eliminado };

inline string estadoATexto(EstadoObra e) {
    switch (e) {
        case EstadoObra::Aceptado:  return "Aceptado";
        case EstadoObra::Rechazado: return "Rechazado";
        case EstadoObra::Publicado: return "Publicado";
        case EstadoObra::Vendido:   return "Vendido";
        case EstadoObra::Eliminado: return "Eliminado";
        default:                    return "Pendiente";
    }
}

/**
 * Obra de Pixel Art. Vive dentro de la lista interna de su artista y es
 * dueña de su lienzo (MatrizDispersa). Al evaluarse no se elimina: solo
 * cambia su estado.
 */
class Obra {
public:
    int id;                 // Identificador único global (se muestra como ART-001)
    string titulo;
    int idArtista;
    EstadoObra estado;
    MatrizDispersa* lienzo;
    Publicacion* publicacion; // Enlace al Árbol B mientras está a la venta (si no, nullptr)

    Obra(int id, const string& titulo, int idArtista)
        : id(id), titulo(titulo), idArtista(idArtista),
          estado(EstadoObra::Pendiente), lienzo(new MatrizDispersa()), publicacion(nullptr) {}

    ~Obra() { delete lienzo; }

    Obra(const Obra&) = delete;
    Obra& operator=(const Obra&) = delete;

    /** Código visible, p. ej. 7 -> "ART-007". */
    string codigo() const { return codigoObra(id); }

    static string codigoObra(int id) {
        string n = to_string(id);
        while (n.size() < 3) n = "0" + n;
        return "ART-" + n;
    }
};

#endif
