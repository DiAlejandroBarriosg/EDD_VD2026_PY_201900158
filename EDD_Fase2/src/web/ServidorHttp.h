#ifndef SERVIDOR_HTTP_H
#define SERVIDOR_HTTP_H

#include <string>

using namespace std;

/**
 * Petición HTTP ya leída del socket.
 * Ejemplo: "POST /api/obras/5/evaluar?x=1" -> metodo "POST",
 * ruta "/api/obras/5/evaluar", consulta "x=1".
 */
class Peticion {
public:
    string metodo;  // GET, POST, DELETE
    string ruta;    // Sin la parte "?..."
    string consulta; // Lo que va después de "?" (puede estar vacío)
    string token;   // Encabezado X-Token (sesión)
    string cuerpo;  // Contenido enviado (JSON)

    /** Valor de un parámetro de la consulta (?obra=3 -> "3"), o "" si no viene. */
    string parametro(const string& nombre) const;
    bool tieneParametro(const string& nombre) const;
};

/** Respuesta que se envía al navegador. */
class Respuesta {
public:
    int estado;
    string tipoContenido;
    string cuerpo;
    string nombreDescarga; // Si no está vacío, el navegador lo descarga con ese nombre

    Respuesta() : estado(200), tipoContenido("text/plain; charset=utf-8") {}
};

/**
 * Quien atiende las peticiones. ServidorWeb hereda de esta clase y decide
 * qué responder según la ruta.
 */
class ManejadorHttp {
public:
    virtual ~ManejadorHttp() {}
    virtual void atender(const Peticion& peticion, Respuesta& respuesta) = 0;
};

/**
 * Servidor HTTP mínimo hecho con sockets del sistema operativo
 * (winsock2 en Windows, sockets POSIX en Linux/macOS), sin bibliotecas externas.
 *
 * Atiende una petición a la vez: acepta la conexión, lee la petición,
 * llama al manejador, envía la respuesta y cierra la conexión.
 */
class ServidorHttp {
public:
    /** Escucha en 127.0.0.1:puerto. Bloquea hasta que se cierre el programa. Devuelve false si falla. */
    static bool iniciar(int puerto, ManejadorHttp& manejador);
};

#endif
