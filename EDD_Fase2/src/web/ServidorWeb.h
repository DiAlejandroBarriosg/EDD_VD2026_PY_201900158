#ifndef SERVIDOR_WEB_H
#define SERVIDOR_WEB_H

#include <map>
#include <string>

#include "Sistema.h"
#include "ServidorHttp.h"

using namespace std;

/**
 * Aplicación web: recibe las peticiones del navegador (por medio de
 * ServidorHttp), las atiende con el Sistema y sirve la interfaz (carpeta web/).
 * Toda la lógica y las estructuras siguen en C++; el navegador solo dibuja
 * la interfaz y llama a la API.
 *
 * El mapa de sesiones es un auxiliar del servidor, no forma parte de las
 * estructuras evaluadas.
 */
class ServidorWeb : public ManejadorHttp {
public:
    explicit ServidorWeb(Sistema& sistema);

    /** Bloquea hasta que se cierre el programa. Devuelve false si no pudo abrir el puerto. */
    bool iniciar(int puerto, const string& carpetaWeb);

    /** Decide qué función atiende la petición según el método y la ruta. */
    void atender(const Peticion& peticion, Respuesta& respuesta) override;

private:
    struct Sesion {
        Sistema::Rol rol;
        int idUsuario; // Artista: su ID. 0 para el administrador y los clientes
        string dpi;    // Cliente: su DPI. Vacío para los demás
    };

    Sistema& sistema;
    string carpetaWeb;
    map<string, Sesion> sesiones;

    /** Devuelve la sesión del token de la petición o nullptr (y responde 401). */
    const Sesion* sesionDe(const Peticion& req, Respuesta& res);
    const Sesion* exigirAdmin(const Peticion& req, Respuesta& res);
    const Sesion* exigirArtista(const Peticion& req, Respuesta& res);
    const Sesion* exigirCliente(const Peticion& req, Respuesta& res);

    /**
     * Busca una obra que la sesión pueda ver. Admin: cualquiera. Artista: las suyas y
     * las publicadas. Cliente: las publicadas y las que compró.
     */
    Obra* obraPermitida(const Sesion& s, int idObra, Respuesta& res);

    string nuevoToken();

    // --- Rutas (una función por cada dirección de la API) ----------------
    void rutaLogin(const Peticion& req, Respuesta& res);
    void rutaLogout(const Peticion& req, Respuesta& res);
    void rutaRegistro(const Peticion& req, Respuesta& res);
    void rutaListarUsuarios(const Peticion& req, Respuesta& res);
    void rutaBuscarUsuario(const Peticion& req, Respuesta& res, const string& idTexto);
    void rutaEliminarUsuario(const Peticion& req, Respuesta& res, const string& idTexto);
    void rutaCargaMasiva(const Peticion& req, Respuesta& res);
    void rutaListarObras(const Peticion& req, Respuesta& res);
    void rutaImportarObra(const Peticion& req, Respuesta& res);
    void rutaEliminarObra(const Peticion& req, Respuesta& res, const string& idTexto);
    void rutaExportarObra(const Peticion& req, Respuesta& res, const string& idTexto);
    void rutaEvaluarObra(const Peticion& req, Respuesta& res, const string& idTexto);
    void rutaMiniatura(const Peticion& req, Respuesta& res, const string& idTexto);
    void rutaPerfil(const Peticion& req, Respuesta& res);
    void rutaListarClientes(const Peticion& req, Respuesta& res);
    void rutaRegistrarCliente(const Peticion& req, Respuesta& res);
    void rutaCargaClientes(const Peticion& req, Respuesta& res);
    void rutaEstadoCliente(const Peticion& req, Respuesta& res, const string& dpi);
    void rutaListarRutas(const Peticion& req, Respuesta& res);
    void rutaRegistrarRuta(const Peticion& req, Respuesta& res);
    void rutaCargaRutas(const Peticion& req, Respuesta& res);
    void rutaPublicarObra(const Peticion& req, Respuesta& res, const string& idTexto);
    void rutaMarketplace(const Peticion& req, Respuesta& res);
    void rutaEliminarPublicacion(const Peticion& req, Respuesta& res, const string& idTexto);
    void rutaCotizarEnvio(const Peticion& req, Respuesta& res, const string& idTexto);
    void rutaAuditoria(const Peticion& req, Respuesta& res);
    void rutaListarCompras(const Peticion& req, Respuesta& res);
    void rutaComprar(const Peticion& req, Respuesta& res);
    void rutaRecorridos(const Peticion& req, Respuesta& res);
    void rutaReporte(const Peticion& req, Respuesta& res, const string& tipo);
    void rutaDescargarReporte(Respuesta& res, const string& archivo);
    void rutaArchivoWeb(const Peticion& req, Respuesta& res);
};

#endif
