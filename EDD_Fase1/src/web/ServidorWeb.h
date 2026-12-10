#ifndef SERVIDOR_WEB_H
#define SERVIDOR_WEB_H

#include <map>
#include <mutex>
#include <string>

#include "Sistema.h"

namespace httplib {
class Server;
struct Request;
struct Response;
}

/**
 * Servidor HTTP local que expone el Sistema como una API JSON y sirve la
 * interfaz web (carpeta web/). Toda la lógica y las estructuras siguen en
 * C++; el navegador solo dibuja la interfaz y llama a la API.
 *
 * El mapa de sesiones y el mutex son auxiliares del servidor, no forman
 * parte de las estructuras evaluadas.
 */
class ServidorWeb {
public:
    explicit ServidorWeb(Sistema& sistema);

    /** Bloquea hasta que el servidor se detenga. Devuelve false si no pudo abrir el puerto. */
    bool iniciar(const std::string& host, int puerto, const std::string& carpetaWeb);

private:
    struct Sesion {
        Sistema::Rol rol;
        int idUsuario; // 0 para el administrador
    };

    Sistema& sistema;
    std::mutex candado; // httplib atiende peticiones en varios hilos
    std::map<std::string, Sesion> sesiones;

    void registrarRutas(httplib::Server& srv);

    /** Devuelve la sesión del token de la petición o nullptr (y responde 401). */
    const Sesion* sesionDe(const httplib::Request& req, httplib::Response& res);
    const Sesion* exigirAdmin(const httplib::Request& req, httplib::Response& res);
    const Sesion* exigirArtista(const httplib::Request& req, httplib::Response& res);

    /** Busca una obra que la sesión pueda ver (admin: cualquiera; artista: las suyas). */
    Obra* obraPermitida(const Sesion& s, int idObra, httplib::Response& res);

    std::string nuevoToken();
};

#endif
