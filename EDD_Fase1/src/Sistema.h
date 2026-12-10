#ifndef SISTEMA_H
#define SISTEMA_H

#include <string>
#include "estructuras/ArbolAVL.h"
#include "estructuras/ArbolBST.h"
#include "estructuras/ListaDeListas.h"

class JsonValor;

/**
 * Fachada que conecta las cuatro estructuras. La GUI (cualquiera que sea)
 * solo debe llamar a esta clase; así la lógica no depende del framework.
 *
 * Los métodos que pueden fallar devuelven un mensaje de error; cadena vacía
 * significa éxito.
 */
class Sistema {
public:
    enum class Rol { Ninguno, Administrador, Artista };

    static const std::string CORREO_ADMIN;
    static const std::string CONTRASENA_ADMIN;
    /** Tamaño máximo del lienzo por eje (filas y columnas van de 0 a MAX_COORDENADA - 1). */
    static const int MAX_COORDENADA = 300;

    Sistema();

    // --- Sesión ---------------------------------------------------------
    /** Devuelve el rol; si es Artista, "usuario" queda apuntando a él. */
    Rol iniciarSesion(const std::string& correo, const std::string& contrasena,
                      Usuario*& usuario, std::string& error);

    // --- Usuarios (BST) -------------------------------------------------
    /** Registra un artista. Si id <= 0 se asigna el siguiente ID libre. */
    std::string registrarArtista(int id, const std::string& nombre,
                                 const std::string& correo, const std::string& contrasena);
    /** Solo administrador: elimina del BST y su cartera de la lista. */
    std::string eliminarUsuario(int id);
    /** Carga masiva. Devuelve cuántos se insertaron; "errores" lista los rechazados. */
    int cargarUsuariosJson(const std::string& ruta, std::string& errores);
    /** Igual que la anterior, pero recibe el contenido JSON (subido desde el navegador). */
    int cargarUsuariosTexto(const std::string& json, std::string& errores);

    // --- Obras (Lista de Listas + Matriz) -------------------------------
    /** Crea una obra vacía en la cartera del artista. nullptr si falla. */
    Obra* crearObra(int idArtista, const std::string& titulo);
    /**
     * Crea una obra a partir del contenido de un lienzo JSON. Si el archivo
     * tiene un error no se agrega nada a la cartera y "error" dice el motivo.
     */
    Obra* importarObra(int idArtista, const std::string& titulo, const std::string& json,
                       std::string& error);
    /** Carga capas JSON en el lienzo; las capas con id mayor quedan encima. */
    std::string cargarLienzoJson(Obra* obra, const std::string& ruta);
    /** Igual que la anterior, pero recibe el contenido JSON. */
    std::string cargarLienzoTexto(Obra* obra, const std::string& json);
    /** Exporta el lienzo actual como una sola capa en el formato del enunciado. */
    std::string exportarLienzoJson(const Obra* obra, const std::string& ruta) const;
    /** Devuelve el lienzo como texto JSON (una sola capa). */
    std::string lienzoATexto(const Obra* obra) const;
    /** El artista elimina una de sus obras (solo si está pendiente). */
    std::string eliminarObra(int idArtista, int idObra);

    // --- Evaluación (AVL) -----------------------------------------------
    /** Marca la obra como Aceptada/Rechazada e inserta en la bitácora. */
    std::string evaluarObra(int idObra, bool aprobar);

    // --- Acceso a estructuras (para reportes y GUI) ---------------------
    ArbolBST& usuarios() { return bst; }
    ListaDeListas& carteras() { return lista; }
    ArbolAVL& bitacora() { return avl; }

private:
    ArbolBST bst;
    ListaDeListas lista;
    ArbolAVL avl;
    int siguienteIdUsuario;
    int siguienteIdObra;

    static bool correoValido(const std::string& correo);
    static bool colorValido(const std::string& color);
    int cargarUsuarios(const JsonValor& raiz, std::string& errores);
    std::string cargarLienzo(Obra* obra, const JsonValor& raiz);
};

#endif
