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
        int idUsuario; // 0 para el administrador
    };

    Sistema& sistema;
    string carpetaWeb;
    map<string, Sesion> sesiones;

    /** Devuelve la sesión del token de la petición o nullptr (y responde 401). */
    const Sesion* sesionDe(const Peticion& req, Respuesta& res);
    const Sesion* exigirAdmin(const Peticion& req, Respuesta& res);
    const Sesion* exigirArtista(const Peticion& req, Respuesta& res);

    /** Busca una obra que la sesión pueda ver (admin: cualquiera; artista: las suyas). */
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
    void rutaRecorridos(const Peticion& req, Respuesta& res);
    void rutaReporte(const Peticion& req, Respuesta& res, const string& tipo);
    void rutaDescargarReporte(Respuesta& res, const string& archivo);
    void rutaArchivoWeb(const Peticion& req, Respuesta& res);
};

#endif
