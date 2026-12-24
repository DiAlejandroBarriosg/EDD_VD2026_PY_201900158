#include "ServidorWeb.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>

#include "utilidades/Graphviz.h"
#include "utilidades/ImagenBmp.h"
#include "utilidades/Json.h"
#include "utilidades/Texto.h"

using namespace std;

// ---------------------------------------------------------------------------
// Ayudas para escribir respuestas JSON y leer la ruta
// ---------------------------------------------------------------------------

namespace {

/** Texto como cadena JSON (con comillas y caracteres escapados). */
string js(const string& texto) {
    string r = "\"";
    for (unsigned char c : texto) {
        switch (c) {
            case '"':  r += "\\\""; break;
            case '\\': r += "\\\\"; break;
            case '\n': r += "\\n"; break;
            case '\r': r += "\\r"; break;
            case '\t': r += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof buf, "\\u%04x", c);
                    r += buf;
                } else {
                    r += static_cast<char>(c);
                }
        }
    }
    return r + "\"";
}

void responderJson(Respuesta& res, const string& cuerpo, int estado = 200) {
    res.estado = estado;
    res.tipoContenido = "application/json; charset=utf-8";
    res.cuerpo = cuerpo;
}

void responderError(Respuesta& res, const string& mensaje, int estado = 400) {
    responderJson(res, "{\"ok\":false,\"error\":" + js(mensaje) + "}", estado);
}

void responderOk(Respuesta& res, const string& extra = "") {
    string cuerpo = "{\"ok\":true";
    if (!extra.empty()) cuerpo += "," + extra;
    cuerpo += "}";
    responderJson(res, cuerpo);
}

/** Parsea el cuerpo como objeto JSON; responde 400 si no lo es. */
bool leerCuerpo(const Peticion& req, Respuesta& res, JsonValor& cuerpo) {
    try {
        string texto = req.cuerpo;
        if (texto.empty()) texto = "{}";
        cuerpo = Json::parsear(texto);
        if (!cuerpo.esObjeto()) throw runtime_error("Se esperaba un objeto JSON");
        return true;
    } catch (const exception& e) {
        responderError(res, e.what());
        return false;
    }
}

/** Devuelve el texto de un campo del cuerpo, o "" si no viene. */
string textoDe(const JsonValor& cuerpo, const string& nombre) {
    const JsonValor* valor = cuerpo.campo(nombre);
    if (valor == nullptr) return "";
    return valor->cadena;
}

/** Lee un campo entero del cuerpo; responde 400 si falta, no es entero o no cabe en un int. */
bool enteroDelCuerpo(Respuesta& res, const JsonValor& cuerpo, const string& nombre, int& valor) {
    try {
        valor = cuerpo.enteroDe(nombre);
        return true;
    } catch (const exception& e) {
        responderError(res, e.what());
        return false;
    }
}

int parametroEntero(const Peticion& req, const string& nombre, int porDefecto = 0) {
    if (!req.tieneParametro(nombre)) return porDefecto;
    try {
        return stoi(req.parametro(nombre));
    } catch (...) {
        return porDefecto;
    }
}

/** Precio de un parámetro (?min=10). Si viene vacío usa el valor por defecto. */
bool parametroPrecio(const Peticion& req, const string& nombre, double porDefecto, double& precio) {
    precio = porDefecto;
    if (!req.tieneParametro(nombre)) return true;
    return Texto::aNumero(req.parametro(nombre), precio) && precio >= 0;
}

string publicacionJson(const Publicacion* p) {
    return "{\"id\":" + to_string(p->idObra) + ",\"codigo\":" + js(Obra::codigoObra(p->idObra)) +
           ",\"titulo\":" + js(p->titulo) + ",\"artista\":" + js(p->artista->nombre) +
           ",\"departamento\":" + js(p->departamento) + ",\"precio\":" + Texto::dinero(p->precio) + "}";
}

string clienteJson(const Cliente* c, int cubo) {
    return "{\"id\":" + js(c->dpi) + ",\"nombre\":" + js(c->nombre) + ",\"cubo\":" + to_string(cubo) +
           ",\"compras\":" + to_string(c->cantidadCompras) + ",\"estado\":" + js(estadoCuentaATexto(c->estado)) + "}";
}

string compraJson(const Compra* c) {
    return "{\"id\":" + to_string(c->id) + ",\"idObra\":" + to_string(c->idObra) +
           ",\"codigo\":" + js(Obra::codigoObra(c->idObra)) + ",\"titulo\":" + js(c->titulo) +
           ",\"artista\":" + js(c->artista) + ",\"precio\":" + Texto::dinero(c->precio) +
           ",\"origen\":" + js(c->origen) + ",\"destino\":" + js(c->destino) +
           ",\"ruta\":" + js(c->ruta->texto()) + ",\"distancia\":" + js(Texto::distancia(c->ruta->distanciaTotal)) + "}";
}

string obraJson(const Obra* o, const string& artista) {
    string precio = "null"; // Solo tiene precio mientras está a la venta
    if (o->publicacion != nullptr) precio = Texto::dinero(o->publicacion->precio);
    return "{\"id\":" + to_string(o->id) + ",\"codigo\":" + js(o->codigo()) +
           ",\"titulo\":" + js(o->titulo) + ",\"idArtista\":" + to_string(o->idArtista) +
           ",\"artista\":" + js(artista) + ",\"estado\":" + js(estadoATexto(o->estado)) +
           ",\"precio\":" + precio + ",\"pixeles\":" + to_string(o->lienzo->cantidadPixeles()) + "}";
}

string usuarioJson(const Usuario* u) {
    int obras = u->cantidadObras();
    return "{\"id\":" + to_string(u->id) + ",\"nombre\":" + js(u->nombre) +
           ",\"correo\":" + js(u->correo) + ",\"obras\":" + to_string(obras) +
           ",\"semaforo\":" + js(ArbolBST::nombreSemaforo(obras)) +
           ",\"color\":" + js(ArbolBST::colorSemaforo(obras)) + "}";
}

/** Recorrido inorden del BST que va agregando cada usuario a la lista JSON. */
void usuariosInorden(NodoBST* nodo, string& lista) {
    if (nodo == nullptr) return;
    usuariosInorden(nodo->izquierdo, lista);
    if (!lista.empty()) lista += ",";
    lista += usuarioJson(nodo->usuario);
    usuariosInorden(nodo->derecho, lista);
}

/** Lee un archivo completo. Devuelve false si no existe. */
bool leerArchivo(const string& ruta, string& contenido) {
    ifstream f(ruta, ios::binary);
    if (!f.is_open()) return false;
    stringstream s;
    s << f.rdbuf();
    contenido = s.str();
    return true;
}

/**
 * Parte número "numero" de la ruta, separando por "/".
 * Ejemplo: "/api/obras/5/evaluar" -> 0:"api", 1:"obras", 2:"5", 3:"evaluar".
 * Devuelve "" si no existe esa parte.
 */
string segmento(const string& ruta, int numero) {
    int actual = 0;
    size_t inicio = 1; // Se salta la "/" inicial
    while (inicio <= ruta.size()) {
        size_t fin = ruta.find('/', inicio);
        if (fin == string::npos) fin = ruta.size();
        if (actual == numero) return ruta.substr(inicio, fin - inicio);
        actual++;
        inicio = fin + 1;
    }
    return "";
}

int cantidadSegmentos(const string& ruta) {
    int cantidad = 0;
    while (!segmento(ruta, cantidad).empty()) cantidad++;
    return cantidad;
}

bool esNumero(const string& texto) {
    if (texto.empty() || texto.size() > 9) return false;
    for (size_t i = 0; i < texto.size(); i++) {
        if (texto[i] < '0' || texto[i] > '9') return false;
    }
    return true;
}

/** Tipo de contenido según la extensión del archivo. */
string tipoPorExtension(const string& ruta) {
    size_t punto = ruta.rfind('.');
    if (punto == string::npos) return "application/octet-stream";
    string extension = ruta.substr(punto + 1);
    if (extension == "html") return "text/html; charset=utf-8";
    if (extension == "js") return "application/javascript; charset=utf-8";
    if (extension == "css") return "text/css; charset=utf-8";
    if (extension == "png") return "image/png";
    if (extension == "svg") return "image/svg+xml";
    if (extension == "dot") return "text/plain; charset=utf-8";
    if (extension == "json") return "application/json; charset=utf-8";
    return "application/octet-stream";
}

/** Nombre de reporte válido: letras, dígitos o "_" y extensión .png, .dot o .svg. */
bool nombreReporteValido(const string& archivo) {
    size_t punto = archivo.find('.');
    if (punto == string::npos || punto == 0) return false;
    for (size_t i = 0; i < punto; i++) {
        char c = archivo[i];
        bool valido = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        if (!valido) return false;
    }
    string extension = archivo.substr(punto + 1);
    return extension == "png" || extension == "dot" || extension == "svg";
}

} // namespace

// ---------------------------------------------------------------------------
// Arranque y enrutamiento
// ---------------------------------------------------------------------------

ServidorWeb::ServidorWeb(Sistema& sistema) : sistema(sistema) {}

bool ServidorWeb::iniciar(int puerto, const string& carpetaWeb) {
    this->carpetaWeb = carpetaWeb;
    string prueba;
    if (!leerArchivo(carpetaWeb + "/index.html", prueba)) {
        cerr << "No se encontro la carpeta '" << carpetaWeb
             << "'. Ejecute el programa desde la carpeta EDD_Fase2.\n";
        return false;
    }
    return ServidorHttp::iniciar(puerto, *this);
}

void ServidorWeb::atender(const Peticion& req, Respuesta& res) {
    string metodo = req.metodo;
    string ruta = req.ruta;
    int partes = cantidadSegmentos(ruta);

    // Descarga de reportes generados: /reportes/<archivo>
    if (segmento(ruta, 0) == "reportes" && partes == 2 && metodo == "GET") {
        rutaDescargarReporte(res, segmento(ruta, 1));
        return;
    }

    // Todo lo que no empieza con /api/ son archivos de la interfaz (carpeta web/)
    if (segmento(ruta, 0) != "api") {
        rutaArchivoWeb(req, res);
        return;
    }

    string recurso = segmento(ruta, 1); // login, usuarios, obras, ...
    string id = segmento(ruta, 2);      // número, "carga" o tipo de reporte
    string accion = segmento(ruta, 3);  // exportar o evaluar

    if (recurso == "login" && partes == 2 && metodo == "POST") {
        rutaLogin(req, res);
    } else if (recurso == "logout" && partes == 2 && metodo == "POST") {
        rutaLogout(req, res);
    } else if (recurso == "registro" && partes == 2 && metodo == "POST") {
        rutaRegistro(req, res);
    } else if (recurso == "usuarios" && partes == 2 && metodo == "GET") {
        rutaListarUsuarios(req, res);
    } else if (recurso == "usuarios" && partes == 3 && id == "carga" && metodo == "POST") {
        rutaCargaMasiva(req, res);
    } else if (recurso == "usuarios" && partes == 3 && esNumero(id) && metodo == "GET") {
        rutaBuscarUsuario(req, res, id);
    } else if (recurso == "usuarios" && partes == 3 && esNumero(id) && metodo == "DELETE") {
        rutaEliminarUsuario(req, res, id);
    } else if (recurso == "obras" && partes == 2 && metodo == "GET") {
        rutaListarObras(req, res);
    } else if (recurso == "obras" && partes == 2 && metodo == "POST") {
        rutaImportarObra(req, res);
    } else if (recurso == "obras" && partes == 3 && esNumero(id) && metodo == "DELETE") {
        rutaEliminarObra(req, res, id);
    } else if (recurso == "obras" && partes == 4 && esNumero(id) && accion == "exportar" && metodo == "GET") {
        rutaExportarObra(req, res, id);
    } else if (recurso == "obras" && partes == 4 && esNumero(id) && accion == "evaluar" && metodo == "POST") {
        rutaEvaluarObra(req, res, id);
    } else if (recurso == "obras" && partes == 4 && esNumero(id) && accion == "miniatura" && metodo == "GET") {
        rutaMiniatura(req, res, id);
    } else if (recurso == "obras" && partes == 4 && esNumero(id) && accion == "publicar" && metodo == "POST") {
        rutaPublicarObra(req, res, id);
    } else if (recurso == "perfil" && partes == 2 && (metodo == "GET" || metodo == "POST")) {
        rutaPerfil(req, res);
    } else if (recurso == "clientes" && partes == 2 && metodo == "GET") {
        rutaListarClientes(req, res);
    } else if (recurso == "clientes" && partes == 2 && metodo == "POST") {
        rutaRegistrarCliente(req, res);
    } else if (recurso == "clientes" && partes == 3 && id == "carga" && metodo == "POST") {
        rutaCargaClientes(req, res);
    } else if (recurso == "clientes" && partes == 4 && accion == "estado" && metodo == "POST") {
        rutaEstadoCliente(req, res, id);
    } else if (recurso == "rutas" && partes == 2 && metodo == "GET") {
        rutaListarRutas(req, res);
    } else if (recurso == "rutas" && partes == 2 && metodo == "POST") {
        rutaRegistrarRuta(req, res);
    } else if (recurso == "rutas" && partes == 3 && id == "carga" && metodo == "POST") {
        rutaCargaRutas(req, res);
    } else if (recurso == "marketplace" && partes == 2 && metodo == "GET") {
        rutaMarketplace(req, res);
    } else if (recurso == "marketplace" && partes == 3 && esNumero(id) && metodo == "DELETE") {
        rutaEliminarPublicacion(req, res, id);
    } else if (recurso == "marketplace" && partes == 4 && esNumero(id) && accion == "envio" && metodo == "GET") {
        rutaCotizarEnvio(req, res, id);
    } else if (recurso == "auditoria" && partes == 2 && metodo == "GET") {
        rutaAuditoria(req, res);
    } else if (recurso == "compras" && partes == 2 && metodo == "GET") {
        rutaListarCompras(req, res);
    } else if (recurso == "compras" && partes == 2 && metodo == "POST") {
        rutaComprar(req, res);
    } else if (recurso == "recorridos" && partes == 2 && metodo == "GET") {
        rutaRecorridos(req, res);
    } else if (recurso == "reportes" && partes == 3 && metodo == "GET") {
        rutaReporte(req, res, id);
    } else {
        responderError(res, "Ruta no encontrada.", 404);
    }
}

// ---------------------------------------------------------------------------
// Sesiones
// ---------------------------------------------------------------------------

string ServidorWeb::nuevoToken() {
    static random_device rd;
    static mt19937_64 gen(rd());
    ostringstream s;
    s << hex << gen() << gen();
    return s.str();
}

const ServidorWeb::Sesion* ServidorWeb::sesionDe(const Peticion& req, Respuesta& res) {
    map<string, Sesion>::iterator it = sesiones.find(req.token);
    if (it == sesiones.end()) {
        responderError(res, "Sesion no valida. Inicie sesion de nuevo.", 401);
        return nullptr;
    }
    // Si el artista fue eliminado por el administrador, su sesión deja de valer
    if (it->second.rol == Sistema::Rol::Artista && !sistema.usuarios().buscar(it->second.idUsuario)) {
        sesiones.erase(it);
        responderError(res, "El usuario ya no existe.", 401);
        return nullptr;
    }
    // Si el administrador bloquea al cliente mientras está conectado, también sale
    if (it->second.rol == Sistema::Rol::Cliente) {
        Cliente* cliente = sistema.clientes().buscar(it->second.dpi);
        if (cliente == nullptr || cliente->estado != EstadoCuenta::Activa) {
            sesiones.erase(it);
            responderError(res, "La cuenta no esta activa.", 401);
            return nullptr;
        }
    }
    return &it->second;
}

const ServidorWeb::Sesion* ServidorWeb::exigirAdmin(const Peticion& req, Respuesta& res) {
    const Sesion* s = sesionDe(req, res);
    if (s && s->rol != Sistema::Rol::Administrador) {
        responderError(res, "Solo el administrador puede hacer esto.", 403);
        return nullptr;
    }
    return s;
}

const ServidorWeb::Sesion* ServidorWeb::exigirArtista(const Peticion& req, Respuesta& res) {
    const Sesion* s = sesionDe(req, res);
    if (s && s->rol != Sistema::Rol::Artista) {
        responderError(res, "Solo un artista puede hacer esto.", 403);
        return nullptr;
    }
    return s;
}

const ServidorWeb::Sesion* ServidorWeb::exigirCliente(const Peticion& req, Respuesta& res) {
    const Sesion* s = sesionDe(req, res);
    if (s && s->rol != Sistema::Rol::Cliente) {
        responderError(res, "Solo un cliente puede hacer esto.", 403);
        return nullptr;
    }
    return s;
}

Obra* ServidorWeb::obraPermitida(const Sesion& s, int idObra, Respuesta& res) {
    Obra* obra = sistema.carteras().buscarObra(idObra);
    bool permitida = false;
    if (obra != nullptr) {
        if (obra->estado == EstadoObra::Publicado) permitida = true; // El catálogo es público
        if (s.rol == Sistema::Rol::Administrador) permitida = true;
        if (s.rol == Sistema::Rol::Artista && obra->idArtista == s.idUsuario) permitida = true;
        if (s.rol == Sistema::Rol::Cliente && sistema.clientes().buscar(s.dpi)->comproObra(idObra)) permitida = true;
    }
    if (!permitida) {
        responderError(res, "No existe la obra " + Obra::codigoObra(idObra) + ".", 404);
        return nullptr;
    }
    return obra;
}

// ---------------------------------------------------------------------------
// Rutas de la API
// ---------------------------------------------------------------------------

// --- Sesión -------------------------------------------------------------

void ServidorWeb::rutaLogin(const Peticion& req, Respuesta& res) {
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    Usuario* u = nullptr;
    Cliente* cliente = nullptr;
    string error;
    Sistema::Rol rol = sistema.iniciarSesion(Texto::recortar(textoDe(c, "identificador")),
                                             textoDe(c, "contrasena"), u, cliente, error);
    if (rol == Sistema::Rol::Ninguno) {
        responderError(res, error, 401);
        return;
    }

    string token = nuevoToken();
    Sesion sesion;
    sesion.rol = rol;
    sesion.idUsuario = 0;
    if (u != nullptr) sesion.idUsuario = u->id;
    if (cliente != nullptr) sesion.dpi = cliente->dpi;
    sesiones[token] = sesion;

    string rolTexto = "artista";
    string nombre = "Administrador";
    if (rol == Sistema::Rol::Administrador) {
        rolTexto = "admin";
    } else if (rol == Sistema::Rol::Cliente) {
        rolTexto = "cliente";
        nombre = cliente->nombre;
    } else {
        nombre = u->nombre;
    }
    responderOk(res, "\"token\":" + js(token) + ",\"rol\":" + js(rolTexto) +
                         ",\"id\":" + to_string(sesion.idUsuario) + ",\"nombre\":" + js(nombre));
}

void ServidorWeb::rutaLogout(const Peticion& req, Respuesta& res) {
    sesiones.erase(req.token);
    responderOk(res);
}

/** Registro autónomo (sin sesión) y registro manual del administrador. */
void ServidorWeb::rutaRegistro(const Peticion& req, Respuesta& res) {
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    int id = 0; // 0 = el sistema asigna el siguiente ID libre
    if (c.campo("id") != nullptr && !enteroDelCuerpo(res, c, "id", id)) return;

    string error = sistema.registrarArtista(id, textoDe(c, "nombre"), textoDe(c, "correo"),
                                            textoDe(c, "contrasena"));
    if (!error.empty()) {
        responderError(res, error);
        return;
    }
    responderOk(res);
}

// --- Usuarios (BST, solo administrador) ---------------------------------

void ServidorWeb::rutaListarUsuarios(const Peticion& req, Respuesta& res) {
    if (!exigirAdmin(req, res)) return;
    string lista;
    usuariosInorden(sistema.usuarios().obtenerRaiz(), lista);
    responderOk(res, "\"usuarios\":[" + lista + "]");
}

void ServidorWeb::rutaBuscarUsuario(const Peticion& req, Respuesta& res, const string& idTexto) {
    if (!exigirAdmin(req, res)) return;
    Usuario* u = sistema.usuarios().buscar(stoi(idTexto));
    if (u == nullptr) {
        responderError(res, "No existe el usuario con ID " + idTexto + ".", 404);
        return;
    }
    responderOk(res, "\"usuario\":" + usuarioJson(u));
}

void ServidorWeb::rutaEliminarUsuario(const Peticion& req, Respuesta& res, const string& idTexto) {
    if (!exigirAdmin(req, res)) return;
    string error = sistema.eliminarUsuario(stoi(idTexto));
    if (!error.empty()) {
        responderError(res, error, 404);
        return;
    }
    responderOk(res);
}

/** Carga masiva: el cuerpo de la petición es el contenido del archivo JSON. */
void ServidorWeb::rutaCargaMasiva(const Peticion& req, Respuesta& res) {
    if (!exigirAdmin(req, res)) return;
    string errores;
    int insertados = sistema.cargarUsuariosTexto(req.cuerpo, errores);
    responderOk(res, "\"insertados\":" + to_string(insertados) + ",\"errores\":" + js(errores));
}

// --- Obras (Lista de Listas) --------------------------------------------

/** Administrador: todas las carteras. Artista: solo la suya. */
void ServidorWeb::rutaListarObras(const Peticion& req, Respuesta& res) {
    const Sesion* s = sesionDe(req, res);
    if (!s) return;
    if (s->rol == Sistema::Rol::Cliente) {
        responderError(res, "Los clientes ven las obras en el Marketplace.", 403);
        return;
    }
    bool esAdmin = s->rol == Sistema::Rol::Administrador;

    string lista;
    NodoArtista* inicio = sistema.carteras().primero();
    if (inicio != nullptr) {
        NodoArtista* a = inicio;
        do { // Recorrido de la cabecera circular
            if (esAdmin || a->idArtista == s->idUsuario) {
                for (NodoObra* n = a->primeraObra; n != nullptr; n = n->siguiente) {
                    if (!lista.empty()) lista += ",";
                    lista += obraJson(n->obra, a->nombre);
                }
            }
            a = a->siguiente;
        } while (a != inicio);
    }

    string extra;
    if (!esAdmin) {
        Usuario* u = sistema.usuarios().buscar(s->idUsuario);
        extra = ",\"yo\":" + usuarioJson(u);
    }
    responderOk(res, "\"obras\":[" + lista + "]" + extra);
}

void ServidorWeb::rutaImportarObra(const Peticion& req, Respuesta& res) {
    const Sesion* s = exigirArtista(req, res);
    if (!s) return;
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    string titulo = textoDe(c, "titulo");
    string lienzo = textoDe(c, "lienzo"); // contenido del archivo JSON
    if (titulo.empty()) {
        responderError(res, "El titulo es obligatorio.");
        return;
    }
    if (lienzo.empty()) {
        responderError(res, "Falta el archivo JSON del lienzo.");
        return;
    }

    string error;
    Obra* obra = sistema.importarObra(s->idUsuario, titulo, lienzo, error);
    if (obra == nullptr) {
        responderError(res, "Lienzo: " + error);
        return;
    }
    responderOk(res, "\"obra\":" + obraJson(obra, ""));
}

void ServidorWeb::rutaEliminarObra(const Peticion& req, Respuesta& res, const string& idTexto) {
    const Sesion* s = exigirArtista(req, res);
    if (!s) return;
    string error = sistema.eliminarObra(s->idUsuario, stoi(idTexto));
    if (!error.empty()) {
        responderError(res, error);
        return;
    }
    responderOk(res);
}

// --- Lienzo (Matriz Dispersa) -------------------------------------------

void ServidorWeb::rutaExportarObra(const Peticion& req, Respuesta& res, const string& idTexto) {
    const Sesion* s = sesionDe(req, res);
    if (!s) return;
    Obra* obra = obraPermitida(*s, stoi(idTexto), res);
    if (!obra) return;
    res.tipoContenido = "application/json; charset=utf-8";
    res.cuerpo = sistema.lienzoATexto(obra);
}

// --- Evaluación (AVL) ---------------------------------------------------

void ServidorWeb::rutaEvaluarObra(const Peticion& req, Respuesta& res, const string& idTexto) {
    if (!exigirAdmin(req, res)) return;
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    const JsonValor* aprobar = c.campo("aprobar");
    if (aprobar == nullptr || !aprobar->esBooleano()) {
        responderError(res, "Falta \"aprobar\" (true/false).");
        return;
    }
    string error = sistema.evaluarObra(stoi(idTexto), aprobar->booleano);
    if (!error.empty()) {
        responderError(res, error);
        return;
    }
    responderOk(res);
}

// --- Miniatura del pixel art --------------------------------------------

void ServidorWeb::rutaMiniatura(const Peticion& req, Respuesta& res, const string& idTexto) {
    const Sesion* s = sesionDe(req, res);
    if (!s) return;
    Obra* obra = obraPermitida(*s, stoi(idTexto), res);
    if (!obra) return;
    res.tipoContenido = "image/bmp";
    res.cuerpo = ImagenBmp::desdeLienzo(*obra->lienzo);
}

// --- Perfil del artista -------------------------------------------------

/** GET devuelve los datos actuales; POST los cambia. */
void ServidorWeb::rutaPerfil(const Peticion& req, Respuesta& res) {
    const Sesion* s = exigirArtista(req, res);
    if (!s) return;
    if (req.metodo == "POST") {
        JsonValor c;
        if (!leerCuerpo(req, res, c)) return;
        string error = sistema.editarPerfil(s->idUsuario, textoDe(c, "nombre"), textoDe(c, "correo"),
                                            textoDe(c, "contrasena"));
        if (!error.empty()) {
            responderError(res, error);
            return;
        }
    }
    responderOk(res, "\"perfil\":" + usuarioJson(sistema.usuarios().buscar(s->idUsuario)));
}

// --- Clientes (Tabla Hash, solo administrador) --------------------------

/** Clientes en el orden de los cubos, métricas de la tabla y cuántos hay en cada cubo. */
void ServidorWeb::rutaListarClientes(const Peticion& req, Respuesta& res) {
    if (!exigirAdmin(req, res)) return;
    TablaHash& tabla = sistema.clientes();
    string lista;
    string distribucion;
    for (int i = 0; i < tabla.cantidadCubos(); i++) {
        if (i > 0) distribucion += ",";
        distribucion += to_string(tabla.largoCubo(i));
        NodoHash* n = tabla.cubo(i);
        while (n != nullptr) {
            if (!lista.empty()) lista += ",";
            lista += clienteJson(n->cliente, i);
            n = n->siguiente;
        }
    }
    string metricas = "{\"n\":" + to_string(tabla.cantidad()) + ",\"m\":" + to_string(tabla.cantidadCubos()) +
                      ",\"carga\":" + js(Texto::dinero(tabla.factorCarga())) +
                      ",\"colisiones\":" + to_string(tabla.colisiones()) +
                      ",\"ocupados\":" + to_string(tabla.cubosOcupados()) +
                      ",\"cadena\":" + to_string(tabla.cadenaMasLarga()) +
                      ",\"rehash\":" + to_string(tabla.cantidadRehash()) + "}";
    responderOk(res, "\"clientes\":[" + lista + "],\"metricas\":" + metricas +
                         ",\"distribucion\":[" + distribucion + "]");
}

void ServidorWeb::rutaRegistrarCliente(const Peticion& req, Respuesta& res) {
    if (!exigirAdmin(req, res)) return;
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;
    string error = sistema.registrarCliente(Texto::recortar(textoDe(c, "dpi")), textoDe(c, "nombre"),
                                            textoDe(c, "contrasena"));
    if (!error.empty()) {
        responderError(res, error);
        return;
    }
    responderOk(res);
}

void ServidorWeb::rutaCargaClientes(const Peticion& req, Respuesta& res) {
    if (!exigirAdmin(req, res)) return;
    string errores;
    int insertados = sistema.cargarClientesTexto(req.cuerpo, errores);
    responderOk(res, "\"insertados\":" + to_string(insertados) + ",\"errores\":" + js(errores));
}

void ServidorWeb::rutaEstadoCliente(const Peticion& req, Respuesta& res, const string& dpi) {
    if (!exigirAdmin(req, res)) return;
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    string texto = textoDe(c, "estado");
    EstadoCuenta estado = EstadoCuenta::Activa;
    if (texto == "Bloqueada") {
        estado = EstadoCuenta::Bloqueada;
    } else if (texto == "Inhabilitada") {
        estado = EstadoCuenta::Inhabilitada;
    } else if (texto != "Activa") {
        responderError(res, "Estado de cuenta no valido.");
        return;
    }
    string error = sistema.cambiarEstadoCliente(dpi, estado);
    if (!error.empty()) {
        responderError(res, error, 404);
        return;
    }
    responderOk(res);
}

// --- Red vial (Grafo) ---------------------------------------------------

/** Departamentos (para los formularios) y todas las rutas de la lista de adyacencia. */
void ServidorWeb::rutaListarRutas(const Peticion& req, Respuesta& res) {
    if (!sesionDe(req, res)) return;
    string departamentos;
    string rutas;
    NodoDepartamento* d = sistema.redVial().primero();
    while (d != nullptr) {
        if (!departamentos.empty()) departamentos += ",";
        departamentos += js(d->nombre);
        NodoArista* a = d->primeraArista;
        while (a != nullptr) {
            if (!rutas.empty()) rutas += ",";
            rutas += "{\"origen\":" + js(d->nombre) + ",\"destino\":" + js(a->destino->nombre) +
                     ",\"distancia\":" + js(Texto::distancia(a->distancia)) + "}";
            a = a->siguiente;
        }
        d = d->siguiente;
    }
    responderOk(res, "\"departamentos\":[" + departamentos + "],\"rutas\":[" + rutas + "]");
}

void ServidorWeb::rutaRegistrarRuta(const Peticion& req, Respuesta& res) {
    if (!exigirAdmin(req, res)) return;
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;
    string error = sistema.registrarRuta(textoDe(c, "origen"), textoDe(c, "destino"), textoDe(c, "distancia"));
    if (!error.empty()) {
        responderError(res, error);
        return;
    }
    responderOk(res);
}

/** Carga masiva: el cuerpo de la petición es el contenido del archivo .txt. */
void ServidorWeb::rutaCargaRutas(const Peticion& req, Respuesta& res) {
    if (!exigirAdmin(req, res)) return;
    string errores;
    int cargadas = sistema.cargarRutasTexto(req.cuerpo, errores);
    responderOk(res, "\"insertados\":" + to_string(cargadas) + ",\"errores\":" + js(errores));
}

// --- Marketplace (Árbol B) ----------------------------------------------

void ServidorWeb::rutaPublicarObra(const Peticion& req, Respuesta& res, const string& idTexto) {
    const Sesion* s = exigirArtista(req, res);
    if (!s) return;
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    double precio = 0;
    if (!Texto::aNumero(textoDe(c, "precio"), precio)) {
        responderError(res, "El precio debe ser un numero.");
        return;
    }
    string error = sistema.publicarObra(s->idUsuario, stoi(idTexto), precio, textoDe(c, "departamento"));
    if (!error.empty()) {
        responderError(res, error);
        return;
    }
    responderOk(res);
}

/** Catálogo ordenado por precio, con filtro ?min=&max= (búsqueda por rango en el Árbol B). */
void ServidorWeb::rutaMarketplace(const Peticion& req, Respuesta& res) {
    if (!sesionDe(req, res)) return;
    double minimo = 0;
    double maximo = 0;
    bool validos = parametroPrecio(req, "min", 0, minimo) && parametroPrecio(req, "max", 1e300, maximo);
    if (!validos) {
        responderError(res, "Los precios del rango deben ser numeros positivos.");
        return;
    }
    if (minimo > maximo) {
        responderError(res, "El precio minimo no puede ser mayor que el maximo.");
        return;
    }

    ListaPublicaciones resultado;
    int visitados = sistema.catalogo().buscarRango(minimo, maximo, resultado);
    string lista;
    NodoPublicacion* n = resultado.primero;
    while (n != nullptr) {
        if (!lista.empty()) lista += ",";
        lista += publicacionJson(n->publicacion);
        n = n->siguiente;
    }
    responderOk(res, "\"obras\":[" + lista + "],\"total\":" + to_string(sistema.catalogo().cantidadClaves()) +
                         ",\"visitados\":" + to_string(visitados) +
                         ",\"nodos\":" + to_string(sistema.catalogo().cantidadNodos()));
}

void ServidorWeb::rutaEliminarPublicacion(const Peticion& req, Respuesta& res, const string& idTexto) {
    if (!exigirAdmin(req, res)) return;
    string error = sistema.eliminarPublicacion(stoi(idTexto));
    if (!error.empty()) {
        responderError(res, error, 404);
        return;
    }
    responderOk(res);
}

/** Auditoría del Árbol B: medidas, claves por nivel y revisión de sus reglas. */
void ServidorWeb::rutaAuditoria(const Peticion& req, Respuesta& res) {
    if (!exigirAdmin(req, res)) return;
    ArbolB& arbol = sistema.catalogo();
    responderOk(res, "\"obras\":" + to_string(arbol.cantidadClaves()) + ",\"nodos\":" + to_string(arbol.cantidadNodos()) +
                         ",\"altura\":" + to_string(arbol.altura()) + ",\"niveles\":" + js(arbol.niveles()) +
                         ",\"problema\":" + js(arbol.validar()));
}

// --- Compras (Dijkstra + Árbol B + AVL) ---------------------------------

/** Calcula la ruta de entrega antes de comprar: ?destino=Petén. */
void ServidorWeb::rutaCotizarEnvio(const Peticion& req, Respuesta& res, const string& idTexto) {
    if (!exigirCliente(req, res)) return;
    string error;
    Ruta* ruta = sistema.cotizarEnvio(stoi(idTexto), req.parametro("destino"), error);
    if (ruta == nullptr) {
        responderError(res, error);
        return;
    }
    responderOk(res, "\"ruta\":" + js(ruta->texto()) + ",\"distancia\":" + js(Texto::distancia(ruta->distanciaTotal)));
    delete ruta;
}

void ServidorWeb::rutaComprar(const Peticion& req, Respuesta& res) {
    const Sesion* s = exigirCliente(req, res);
    if (!s) return;
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;
    int idObra = 0;
    if (!enteroDelCuerpo(res, c, "obra", idObra)) return;
    string error;
    Compra* compra = sistema.comprarObra(s->dpi, idObra, textoDe(c, "destino"), error);
    if (compra == nullptr) {
        responderError(res, error);
        return;
    }
    responderOk(res, "\"compra\":" + compraJson(compra));
}

void ServidorWeb::rutaListarCompras(const Peticion& req, Respuesta& res) {
    const Sesion* s = exigirCliente(req, res);
    if (!s) return;
    string lista;
    Compra* c = sistema.clientes().buscar(s->dpi)->primeraCompra;
    while (c != nullptr) {
        if (!lista.empty()) lista += ",";
        lista += compraJson(c);
        c = c->siguiente;
    }
    responderOk(res, "\"compras\":[" + lista + "]");
}

// --- Recorridos ---------------------------------------------------------

void ServidorWeb::rutaRecorridos(const Peticion& req, Respuesta& res) {
    if (!exigirAdmin(req, res)) return;

    string preorden;
    string inorden;
    string postorden;
    if (req.parametro("arbol") == "avl") {
        preorden = sistema.bitacora().preorden();
        inorden = sistema.bitacora().inorden();
        postorden = sistema.bitacora().postorden();
    } else {
        preorden = sistema.usuarios().preorden();
        inorden = sistema.usuarios().inorden();
        postorden = sistema.usuarios().postorden();
    }
    responderOk(res, "\"preorden\":" + js(preorden) + ",\"inorden\":" + js(inorden) +
                         ",\"postorden\":" + js(postorden));
}

// --- Reportes Graphviz --------------------------------------------------

/** Genera reportes/<nombre>.dot, .png y .svg y devuelve el SVG para mostrarlo. */
void ServidorWeb::rutaReporte(const Peticion& req, Respuesta& res, const string& tipo) {
    const Sesion* s = sesionDe(req, res);
    if (!s) return;
    bool admin = s->rol == Sistema::Rol::Administrador;
    bool artista = s->rol == Sistema::Rol::Artista;
    string dot;
    string nombre;
    string motor = "dot";

    if (tipo == "bst" && admin) {
        dot = sistema.usuarios().generarDot();
        nombre = "bst";
    } else if (tipo == "avl" && admin) {
        dot = sistema.bitacora().generarDot();
        nombre = "avl";
    } else if (tipo == "lista" && admin) {
        dot = sistema.carteras().generarDot();
        nombre = "lista_de_listas";
    } else if (tipo == "hash" && admin) {
        dot = sistema.clientes().generarDot();
        nombre = "tabla_hash";
    } else if (tipo == "arbolb" && admin) {
        dot = sistema.catalogo().generarDot();
        nombre = "arbol_b";
    } else if (tipo == "grafo" && admin) {
        dot = sistema.redVial().generarDot(nullptr);
        nombre = "grafo";
    } else if (tipo == "adyacencia" && admin) {
        dot = sistema.redVial().generarDotAdyacencia();
        nombre = "lista_adyacencia";
    } else if (tipo == "ruta" && s->rol == Sistema::Rol::Cliente) {
        Compra* compra = sistema.clientes().buscar(s->dpi)->buscarCompra(parametroEntero(req, "compra"));
        if (compra == nullptr) {
            responderError(res, "No existe esa compra.", 404);
            return;
        }
        dot = sistema.redVial().generarDot(compra->ruta);
        nombre = "ruta_" + to_string(compra->id);
    } else if (tipo == "cartera" && artista) {
        dot = sistema.carteras().generarDotArtista(s->idUsuario);
        nombre = "cartera_" + to_string(s->idUsuario);
    } else if (tipo == "matriz") {
        Obra* obra = obraPermitida(*s, parametroEntero(req, "obra"), res);
        if (!obra) return;
        dot = obra->lienzo->generarDot(obra->titulo);
        nombre = "matriz_" + to_string(obra->id);
    } else {
        responderError(res, "Reporte no disponible.", 404);
        return;
    }

    string base = "reportes/" + nombre;
    bool generado = Graphviz::exportar(dot, base, motor) &&
                    Graphviz::renderizar(base + ".dot", base + ".svg", motor, "svg");
    string svg;
    if (!generado || !leerArchivo(base + ".svg", svg)) {
        responderError(res, "No se pudo ejecutar Graphviz ('" + motor + "'). Verifique que este instalado y en el PATH.", 500);
        return;
    }
    res.tipoContenido = "image/svg+xml";
    res.cuerpo = svg;
}

/** Descarga de un reporte ya generado (.png, .dot o .svg). */
void ServidorWeb::rutaDescargarReporte(Respuesta& res, const string& archivo) {
    string contenido;
    if (!nombreReporteValido(archivo) || !leerArchivo("reportes/" + archivo, contenido)) {
        res.estado = 404;
        res.cuerpo = "No existe el reporte.";
        return;
    }
    res.tipoContenido = tipoPorExtension(archivo);
    res.cuerpo = contenido;
    res.nombreDescarga = archivo;
}

// --- Interfaz (carpeta web/) ---------------------------------------------

void ServidorWeb::rutaArchivoWeb(const Peticion& req, Respuesta& res) {
    string ruta = req.ruta;
    if (ruta == "/") ruta = "/index.html";

    // No se permite salir de la carpeta web/ con ".."
    string contenido;
    if (req.metodo != "GET" || ruta.find("..") != string::npos ||
        !leerArchivo(carpetaWeb + ruta, contenido)) {
        res.estado = 404;
        res.cuerpo = "No encontrado.";
        return;
    }
    res.tipoContenido = tipoPorExtension(ruta);
    res.cuerpo = contenido;
}
