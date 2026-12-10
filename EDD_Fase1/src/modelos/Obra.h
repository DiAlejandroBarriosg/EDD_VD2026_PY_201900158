#ifndef OBRA_H
#define OBRA_H

#include <string>
#include "../estructuras/MatrizDispersa.h"

/** Estado de revisión de una obra por parte del administrador. */
enum class EstadoObra { Pendiente, Aceptado, Rechazado };

inline std::string estadoATexto(EstadoObra e) {
    switch (e) {
        case EstadoObra::Aceptado:  return "Aceptado";
        case EstadoObra::Rechazado: return "Rechazado";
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
    std::string titulo;
    int idArtista;
    EstadoObra estado;
    MatrizDispersa* lienzo;

    Obra(int id, const std::string& titulo, int idArtista)
        : id(id), titulo(titulo), idArtista(idArtista),
          estado(EstadoObra::Pendiente), lienzo(new MatrizDispersa()) {}

    ~Obra() { delete lienzo; }

    Obra(const Obra&) = delete;
    Obra& operator=(const Obra&) = delete;

    /** Código visible, p. ej. 7 -> "ART-007". */
    std::string codigo() const { return codigoObra(id); }

    static std::string codigoObra(int id) {
        std::string n = std::to_string(id);
        while (n.size() < 3) n = "0" + n;
        return "ART-" + n;
    }
};

#endif
