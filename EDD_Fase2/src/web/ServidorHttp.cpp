// Los encabezados de sockets van primero: en Windows, winsock2.h define un tipo
// "byte" que choca con el "byte" de C++ si antes ya se escribió "using namespace std".
#ifdef _WIN32
#include <winsock2.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <cstdlib>
#include <iostream>

#include "ServidorHttp.h"

using namespace std;

// ---------------------------------------------------------------------------
// Diferencias entre Windows y Linux/macOS
// ---------------------------------------------------------------------------

#ifdef _WIN32
typedef SOCKET Socket;
const Socket SOCKET_INVALIDO = INVALID_SOCKET;
#else
typedef int Socket;
const Socket SOCKET_INVALIDO = -1;
#endif

namespace {

void cerrarSocket(Socket s) {
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

// Los navegadores a veces abren conexiones "por si acaso" y no envían nada. Como se
// atiende una conexión a la vez, se espera poco para no dejar bloqueadas a las demás.
const int ESPERA_INICIO_MS = 300;
const int ESPERA_RESTO_MS = 10000; // Una petición que ya empezó puede traer un archivo grande

/** Espera hasta que haya datos para leer. Devuelve false si se acaba el tiempo. */
bool hayDatos(Socket s, int milisegundos) {
    fd_set lectura;
    FD_ZERO(&lectura);
    FD_SET(s, &lectura);
    timeval espera;
    espera.tv_sec = milisegundos / 1000;
    espera.tv_usec = (milisegundos % 1000) * 1000;
    return select((int)s + 1, &lectura, nullptr, nullptr, &espera) > 0;
}

/** Envía todo el texto (send puede enviar solo una parte en cada llamada). */
void enviarTodo(Socket s, const string& datos) {
    int banderas = 0;
#ifdef MSG_NOSIGNAL
    banderas = MSG_NOSIGNAL; // Linux: si el navegador cierra, no terminar el programa
#endif
    size_t enviados = 0;
    while (enviados < datos.size()) {
        int n = (int)send(s, datos.c_str() + enviados, (int)(datos.size() - enviados), banderas);
        if (n <= 0) return; // El navegador cerró la conexión
        enviados += n;
    }
}

string aMinusculas(const string& texto) {
    string r = texto;
    for (size_t i = 0; i < r.size(); i++) {
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = r[i] - 'A' + 'a';
    }
    return r;
}

string quitarEspacios(const string& texto) {
    size_t inicio = 0;
    while (inicio < texto.size() && (texto[inicio] == ' ' || texto[inicio] == '\t')) inicio++;
    size_t fin = texto.size();
    while (fin > inicio && (texto[fin - 1] == ' ' || texto[fin - 1] == '\t' || texto[fin - 1] == '\r')) fin--;
    return texto.substr(inicio, fin - inicio);
}

int valorHexadecimal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/** Decodifica la consulta de la URL: "%20" -> espacio, "+" -> espacio. */
string decodificarUrl(const string& texto) {
    string r;
    size_t i = 0;
    while (i < texto.size()) {
        char c = texto[i];
        if (c == '+') {
            r += ' ';
            i++;
        } else if (c == '%' && i + 2 < texto.size() && valorHexadecimal(texto[i + 1]) >= 0 &&
                   valorHexadecimal(texto[i + 2]) >= 0) {
            r += (char)(valorHexadecimal(texto[i + 1]) * 16 + valorHexadecimal(texto[i + 2]));
            i += 3;
        } else {
            r += c;
            i++;
        }
    }
    return r;
}

/**
 * Lee una petición completa del socket: primero los encabezados (hasta la
 * línea vacía "\r\n\r\n") y luego el cuerpo, según Content-Length.
 * Devuelve false si la conexión se cerró o la petición no es válida.
 */
bool leerPeticion(Socket s, Peticion& peticion) {
    string datos;
    char bufer[65536];

    // 1. Encabezados
    size_t finEncabezados = string::npos;
    while (finEncabezados == string::npos) {
        int espera = ESPERA_RESTO_MS;
        if (datos.empty()) espera = ESPERA_INICIO_MS;
        if (!hayDatos(s, espera)) return false;
        int n = (int)recv(s, bufer, sizeof(bufer), 0);
        if (n <= 0) return false;
        datos.append(bufer, n);
        finEncabezados = datos.find("\r\n\r\n");
        if (datos.size() > 1024 * 1024 && finEncabezados == string::npos) return false; // Encabezados absurdos
    }

    // 2. Primera línea: "METODO /ruta?consulta HTTP/1.1"
    size_t finLinea = datos.find("\r\n");
    string primeraLinea = datos.substr(0, finLinea);
    size_t espacio1 = primeraLinea.find(' ');
    size_t espacio2 = primeraLinea.find(' ', espacio1 + 1);
    if (espacio1 == string::npos || espacio2 == string::npos) return false;
    peticion.metodo = primeraLinea.substr(0, espacio1);
    string objetivo = primeraLinea.substr(espacio1 + 1, espacio2 - espacio1 - 1);
    size_t signo = objetivo.find('?');
    if (signo == string::npos) {
        peticion.ruta = objetivo;
    } else {
        peticion.ruta = objetivo.substr(0, signo);
        peticion.consulta = objetivo.substr(signo + 1);
    }

    // 3. Encabezados que interesan: Content-Length y X-Token
    size_t largoCuerpo = 0;
    size_t posicion = finLinea + 2;
    while (posicion < finEncabezados) {
        size_t fin = datos.find("\r\n", posicion);
        string linea = datos.substr(posicion, fin - posicion);
        size_t dosPuntos = linea.find(':');
        if (dosPuntos != string::npos) {
            string nombre = aMinusculas(quitarEspacios(linea.substr(0, dosPuntos)));
            string valor = quitarEspacios(linea.substr(dosPuntos + 1));
            if (nombre == "content-length") largoCuerpo = strtoul(valor.c_str(), nullptr, 10);
            if (nombre == "x-token") peticion.token = valor;
        }
        posicion = fin + 2;
    }

    // 4. Cuerpo: lo que ya llegó después de los encabezados más lo que falte
    peticion.cuerpo = datos.substr(finEncabezados + 4);
    while (peticion.cuerpo.size() < largoCuerpo) {
        if (!hayDatos(s, ESPERA_RESTO_MS)) return false;
        int n = (int)recv(s, bufer, sizeof(bufer), 0);
        if (n <= 0) return false;
        peticion.cuerpo.append(bufer, n);
    }
    if (peticion.cuerpo.size() > largoCuerpo) peticion.cuerpo.resize(largoCuerpo);
    return true;
}

string textoEstado(int estado) {
    if (estado == 200) return "OK";
    if (estado == 400) return "Bad Request";
    if (estado == 401) return "Unauthorized";
    if (estado == 403) return "Forbidden";
    if (estado == 404) return "Not Found";
    return "Internal Server Error";
}

void enviarRespuesta(Socket s, const Respuesta& respuesta) {
    string encabezados = "HTTP/1.1 " + to_string(respuesta.estado) + " " + textoEstado(respuesta.estado) + "\r\n";
    encabezados += "Content-Type: " + respuesta.tipoContenido + "\r\n";
    encabezados += "Content-Length: " + to_string(respuesta.cuerpo.size()) + "\r\n";
    if (!respuesta.nombreDescarga.empty()) {
        encabezados += "Content-Disposition: attachment; filename=\"" + respuesta.nombreDescarga + "\"\r\n";
    }
    encabezados += "Cache-Control: no-store\r\n";
    encabezados += "Connection: close\r\n\r\n"; // Una petición por conexión
    enviarTodo(s, encabezados);
    enviarTodo(s, respuesta.cuerpo);
}

} // namespace

// ---------------------------------------------------------------------------
// Parámetros de la consulta (?obra=3&arbol=avl)
// ---------------------------------------------------------------------------

string Peticion::parametro(const string& nombre) const {
    size_t inicio = 0;
    while (inicio <= consulta.size()) {
        size_t fin = consulta.find('&', inicio);
        if (fin == string::npos) fin = consulta.size();
        string par = consulta.substr(inicio, fin - inicio);
        size_t igual = par.find('=');
        if (igual != string::npos && decodificarUrl(par.substr(0, igual)) == nombre) {
            return decodificarUrl(par.substr(igual + 1));
        }
        inicio = fin + 1;
    }
    return "";
}

bool Peticion::tieneParametro(const string& nombre) const {
    return !parametro(nombre).empty();
}

// ---------------------------------------------------------------------------
// Ciclo principal
// ---------------------------------------------------------------------------

bool ServidorHttp::iniciar(int puerto, ManejadorHttp& manejador) {
#ifdef _WIN32
    WSADATA datosWinsock;
    if (WSAStartup(MAKEWORD(2, 2), &datosWinsock) != 0) return false;
#endif

    Socket servidor = socket(AF_INET, SOCK_STREAM, 0);
    if (servidor == SOCKET_INVALIDO) return false;

#ifndef _WIN32
    // Linux/macOS: permite volver a abrir el puerto justo después de cerrar el programa
    int si = 1;
    setsockopt(servidor, SOL_SOCKET, SO_REUSEADDR, (const char*)&si, sizeof(si));
#endif

    sockaddr_in direccion;
    direccion.sin_family = AF_INET;
    direccion.sin_port = htons((unsigned short)puerto);
    direccion.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 127.0.0.1: solo esta computadora
    for (int i = 0; i < 8; i++) direccion.sin_zero[i] = 0;

    if (bind(servidor, (sockaddr*)&direccion, sizeof(direccion)) != 0 || listen(servidor, 32) != 0) {
        cerrarSocket(servidor);
        return false;
    }

    cout << "PixelCanvas Pro listo en http://localhost:" << puerto << "\n"
         << "Abra esa direccion en el navegador. Ctrl+C para detener." << endl;

    while (true) {
        Socket cliente = accept(servidor, nullptr, nullptr);
        if (cliente == SOCKET_INVALIDO) continue;

        Peticion peticion;
        if (leerPeticion(cliente, peticion)) {
            Respuesta respuesta;
            manejador.atender(peticion, respuesta);
            enviarRespuesta(cliente, respuesta);
        }
        cerrarSocket(cliente);
    }
    return true;
}
