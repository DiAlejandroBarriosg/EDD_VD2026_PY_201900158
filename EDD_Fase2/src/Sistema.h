#ifndef SISTEMA_H
#define SISTEMA_H

#include <string>
#include "estructuras/ArbolAVL.h"
#include "estructuras/ArbolB.h"
#include "estructuras/ArbolBST.h"
#include "estructuras/Grafo.h"
#include "estructuras/ListaDeListas.h"
#include "estructuras/TablaHash.h"

using namespace std;

class JsonValor;

/**
 * Fachada que conecta las siete estructuras. La GUI (cualquiera que sea)
 * solo debe llamar a esta clase; así la lógica no depende del framework.
 *
 * Los métodos que pueden fallar devuelven un mensaje de error; cadena vacía
 * significa éxito.
 */
class Sistema {
public:
    enum class Rol { Ninguno, Administrador, Artista, Cliente };

    static const string CORREO_ADMIN;
    static const string CONTRASENA_ADMIN;

    Sistema();

    // --- Sesión ---------------------------------------------------------
    /**
     * "identificador" es el correo (administrador y artistas) o el DPI (clientes).
     * Devuelve el rol; "usuario" o "cliente" queda apuntando a quien entró.
     */
    Rol iniciarSesion(const string& identificador, const string& contrasena,
                      Usuario*& usuario, Cliente*& cliente, string& error);

    // --- Usuarios (BST) -------------------------------------------------
    /** Registra un artista. Si id <= 0 se asigna el siguiente ID libre. */
    string registrarArtista(int id, const string& nombre,
                                 const string& correo, const string& contrasena);
    /** El artista cambia sus datos. Si la contraseña viene vacía se conserva la actual. */
    string editarPerfil(int id, const string& nombre, const string& correo, const string& contrasena);
    /** Solo administrador: retira sus publicaciones, su cartera y su nodo del BST. */
    string eliminarUsuario(int id);
    /** Carga masiva. Devuelve cuántos se insertaron; "errores" lista los rechazados. */
    int cargarUsuariosJson(const string& ruta, string& errores);
    /** Igual que la anterior, pero recibe el contenido JSON (subido desde el navegador). */
    int cargarUsuariosTexto(const string& json, string& errores);

    // --- Clientes (Tabla Hash) ------------------------------------------
    string registrarCliente(const string& dpi, const string& nombre, const string& contrasena);
    /** Carga masiva: arreglo de { dpi, nombre, password }. Devuelve cuántos se insertaron. */
    int cargarClientesTexto(const string& json, string& errores);
    int cargarClientesJson(const string& ruta, string& errores);
    /** Bloquea, inhabilita o activa la cuenta. */
    string cambiarEstadoCliente(const string& dpi, EstadoCuenta estado);

    // --- Red vial (Grafo) -----------------------------------------------
    /** Registro manual de una ruta. La distancia llega como texto para validarla aquí. */
    string registrarRuta(const string& origen, const string& destino, const string& distancia);
    /** Carga masiva .txt, una ruta por línea: "origen, destino, distancia". */
    int cargarRutasTexto(const string& contenido, string& errores);
    int cargarRutasArchivo(const string& ruta, string& errores);

    // --- Obras (Lista de Listas + Matriz) -------------------------------
    /** Crea una obra vacía en la cartera del artista. nullptr si falla. */
    Obra* crearObra(int idArtista, const string& titulo);
    /**
     * Crea una obra a partir del contenido de un lienzo JSON. Si el archivo
     * tiene un error no se agrega nada a la cartera y "error" dice el motivo.
     */
    Obra* importarObra(int idArtista, const string& titulo, const string& json,
                       string& error);
    /** Carga capas JSON en el lienzo; las capas con id mayor quedan encima. */
    string cargarLienzoJson(Obra* obra, const string& ruta);
    /** Igual que la anterior, pero recibe el contenido JSON. */
    string cargarLienzoTexto(Obra* obra, const string& json);
    /** Exporta el lienzo actual como una sola capa en el formato del enunciado. */
    string exportarLienzoJson(const Obra* obra, const string& ruta) const;
    /** Devuelve el lienzo como texto JSON (una sola capa). */
    string lienzoATexto(const Obra* obra) const;
    /** El artista elimina una de sus obras (solo si está pendiente). */
    string eliminarObra(int idArtista, int idObra);

    // --- Evaluación (AVL) -----------------------------------------------
    /** Acepta o rechaza una obra pendiente y la inserta en la bitácora. Es definitivo. */
    string evaluarObra(int idObra, bool aprobar);

    // --- Marketplace (Árbol B + Grafo + AVL) ----------------------------
    /** El artista pone a la venta una obra aceptada: la inserta en el Árbol B. */
    string publicarObra(int idArtista, int idObra, double precio, const string& departamento);
    /** El administrador quita una publicación del catálogo. */
    string eliminarPublicacion(int idObra);
    /** Ruta de entrega de una obra publicada (quien llama la libera). nullptr si hay error. */
    Ruta* cotizarEnvio(int idObra, const string& destino, string& error);
    /** Compra: valida cobertura, saca la obra del Árbol B y actualiza el AVL. */
    Compra* comprarObra(const string& dpi, int idObra, const string& destino, string& error);

    // --- Acceso a estructuras (para reportes y GUI) ---------------------
    ArbolBST& usuarios() { return bst; }
    ListaDeListas& carteras() { return lista; }
    ArbolAVL& bitacora() { return avl; }
    TablaHash& clientes() { return tabla; }
    ArbolB& catalogo() { return arbolB; }
    Grafo& redVial() { return grafo; }

private:
    ArbolBST bst;
    ListaDeListas lista;
    ArbolAVL avl;
    TablaHash tabla;
    ArbolB arbolB;
    Grafo grafo;
    int siguienteIdUsuario;
    int siguienteIdObra;
    int siguienteIdCompra;

    static bool correoValido(const string& correo);
    static bool colorValido(const string& color);
    int cargarUsuarios(const JsonValor& raiz, string& errores);
    int cargarClientes(const JsonValor& raiz, string& errores);
    string cargarLienzo(Obra* obra, const JsonValor& raiz);
    /** Saca la obra del Árbol B y registra su último estado en el AVL. */
    void retirarDelCatalogo(Obra* obra, EstadoObra nuevoEstado, const string& texto);
};

#endif
