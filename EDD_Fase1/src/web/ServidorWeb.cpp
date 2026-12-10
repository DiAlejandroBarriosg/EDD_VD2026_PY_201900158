#include "ServidorWeb.h"

#include <fstream>
#include <iostream>
#include <random>
#include <sstream>

// Los archivos JSON se envían en el cuerpo; se sube el límite por si llegan como formulario
#define CPPHTTPLIB_FORM_URL_ENCODED_PAYLOAD_MAX_LENGTH (16 * 1024 * 1024)
#include "libs/httplib.h"
#include "utilidades/Graphviz.h"
#include "utilidades/Json.h"

using httplib::Request;
using httplib::Response;

ServidorWeb* ServidorWeb::activo = nullptr;

// ---------------------------------------------------------------------------
// Ayudas para escribir respuestas JSON
// ---------------------------------------------------------------------------

namespace {

/** Texto como cadena JSON (con comillas y caracteres escapados). */
std::string js(const std::string& texto) {
    std::string r = "\"";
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
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    r += buf;
                } else {
                    r += static_cast<char>(c);
                }
        }
    }
    return r + "\"";
}

void responderJson(Response& res, const std::string& cuerpo, int estado = 200) {
    res.status = estado;
    res.set_content(cuerpo, "application/json; charset=utf-8");
}

void responderError(Response& res, const std::string& mensaje, int estado = 400) {
    responderJson(res, "{\"ok\":false,\"error\":" + js(mensaje) + "}", estado);
}

void responderOk(Response& res, const std::string& extra = "") {
    std::string cuerpo = "{\"ok\":true";
    if (!extra.empty()) cuerpo += "," + extra;
    cuerpo += "}";
    responderJson(res, cuerpo);
}

/** Parsea el cuerpo como objeto JSON; responde 400 si no lo es. */
bool leerCuerpo(const Request& req, Response& res, JsonValor& cuerpo) {
    try {
        std::string texto = req.body;
        if (texto.empty()) texto = "{}";
        cuerpo = Json::parsear(texto);
        if (!cuerpo.esObjeto()) throw std::runtime_error("Se esperaba un objeto JSON");
        return true;
    } catch (const std::exception& e) {
        responderError(res, e.what());
        return false;
    }
}

/** Devuelve el texto de un campo del cuerpo, o "" si no viene. */
std::string textoDe(const JsonValor& cuerpo, const std::string& nombre) {
    const JsonValor* valor = cuerpo.campo(nombre);
    if (valor == nullptr) return "";
    return valor->cadena;
}

int parametroEntero(const Request& req, const std::string& nombre, int porDefecto = 0) {
    if (!req.has_param(nombre)) return porDefecto;
    try {
        return std::stoi(req.get_param_value(nombre));
    } catch (...) {
        return porDefecto;
    }
}

std::string obraJson(const Obra* o, const std::string& artista) {
    return "{\"id\":" + std::to_string(o->id) + ",\"codigo\":" + js(o->codigo()) +
           ",\"titulo\":" + js(o->titulo) + ",\"idArtista\":" + std::to_string(o->idArtista) +
           ",\"artista\":" + js(artista) + ",\"estado\":" + js(estadoATexto(o->estado)) +
           ",\"pixeles\":" + std::to_string(o->lienzo->cantidadPixeles()) + "}";
}

std::string usuarioJson(const Usuario* u) {
    int obras = u->cantidadObras();
    return "{\"id\":" + std::to_string(u->id) + ",\"nombre\":" + js(u->nombre) +
           ",\"correo\":" + js(u->correo) + ",\"obras\":" + std::to_string(obras) +
           ",\"semaforo\":" + js(ArbolBST::nombreSemaforo(obras)) +
           ",\"color\":" + js(ArbolBST::colorSemaforo(obras)) + "}";
}

/** Recorrido inorden del BST que va agregando cada usuario a la lista JSON. */
void usuariosInorden(NodoBST* nodo, std::string& lista) {
    if (nodo == nullptr) return;
    usuariosInorden(nodo->izquierdo, lista);
    if (!lista.empty()) lista += ",";
    lista += usuarioJson(nodo->usuario);
    usuariosInorden(nodo->derecho, lista);
}

std::string leerArchivo(const std::string& ruta) {
    std::ifstream f(ruta, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

} // namespace

// ---------------------------------------------------------------------------
// Sesiones
// ---------------------------------------------------------------------------

ServidorWeb::ServidorWeb(Sistema& sistema) : sistema(sistema) {}

std::string ServidorWeb::nuevoToken() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    std::ostringstream s;
    s << std::hex << gen() << gen();
    return s.str();
}

const ServidorWeb::Sesion* ServidorWeb::sesionDe(const Request& req, Response& res) {
    std::map<std::string, Sesion>::iterator it = sesiones.find(req.get_header_value("X-Token"));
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
    return &it->second;
}

const ServidorWeb::Sesion* ServidorWeb::exigirAdmin(const Request& req, Response& res) {
    const Sesion* s = sesionDe(req, res);
    if (s && s->rol != Sistema::Rol::Administrador) {
        responderError(res, "Solo el administrador puede hacer esto.", 403);
        return nullptr;
    }
    return s;
}

const ServidorWeb::Sesion* ServidorWeb::exigirArtista(const Request& req, Response& res) {
    const Sesion* s = sesionDe(req, res);
    if (s && s->rol != Sistema::Rol::Artista) {
        responderError(res, "Solo un artista puede hacer esto.", 403);
        return nullptr;
    }
    return s;
}

Obra* ServidorWeb::obraPermitida(const Sesion& s, int idObra, Response& res) {
    Obra* obra = sistema.carteras().buscarObra(idObra);
    bool esDeOtroArtista = obra != nullptr && s.rol == Sistema::Rol::Artista &&
                           obra->idArtista != s.idUsuario;
    if (obra == nullptr || esDeOtroArtista) {
        responderError(res, "No existe la obra " + Obra::codigoObra(idObra) + ".", 404);
        return nullptr;
    }
    return obra;
}

// ---------------------------------------------------------------------------
// Rutas de la API
//
// Cada ruta toma el candado al inicio: httplib atiende peticiones en varios
// hilos y las estructuras no son seguras entre hilos. El candado se suelta
// solo al terminar la función.
// ---------------------------------------------------------------------------

// --- Sesión -------------------------------------------------------------

void ServidorWeb::rutaLogin(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    Usuario* u = nullptr;
    std::string error;
    Sistema::Rol rol = activo->sistema.iniciarSesion(textoDe(c, "correo"), textoDe(c, "contrasena"),
                                                     u, error);
    if (rol == Sistema::Rol::Ninguno) {
        responderError(res, error, 401);
        return;
    }

    std::string token = activo->nuevoToken();
    Sesion sesion;
    sesion.rol = rol;
    sesion.idUsuario = 0;
    if (u != nullptr) sesion.idUsuario = u->id;
    activo->sesiones[token] = sesion;

    std::string rolTexto = "artista";
    std::string nombre = "Administrador";
    if (rol == Sistema::Rol::Administrador) {
        rolTexto = "admin";
    } else {
        nombre = u->nombre;
    }
    responderOk(res, "\"token\":" + js(token) + ",\"rol\":" + js(rolTexto) +
                         ",\"id\":" + std::to_string(sesion.idUsuario) + ",\"nombre\":" + js(nombre));
}

void ServidorWeb::rutaLogout(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    activo->sesiones.erase(req.get_header_value("X-Token"));
    responderOk(res);
}

/** Registro autónomo (sin sesión) y registro manual del administrador. */
void ServidorWeb::rutaRegistro(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    int id = 0; // 0 = el sistema asigna el siguiente ID libre
    const JsonValor* campoId = c.campo("id");
    if (campoId != nullptr) id = static_cast<int>(campoId->numero);

    std::string error = activo->sistema.registrarArtista(id, textoDe(c, "nombre"), textoDe(c, "correo"),
                                                         textoDe(c, "contrasena"));
    if (!error.empty()) {
        responderError(res, error);
        return;
    }
    responderOk(res);
}

// --- Usuarios (BST, solo administrador) ---------------------------------

void ServidorWeb::rutaListarUsuarios(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    if (!activo->exigirAdmin(req, res)) return;
    std::string lista;
    usuariosInorden(activo->sistema.usuarios().obtenerRaiz(), lista);
    responderOk(res, "\"usuarios\":[" + lista + "]");
}

void ServidorWeb::rutaBuscarUsuario(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    if (!activo->exigirAdmin(req, res)) return;
    std::string idTexto = req.matches[1];
    Usuario* u = activo->sistema.usuarios().buscar(std::stoi(idTexto));
    if (u == nullptr) {
        responderError(res, "No existe el usuario con ID " + idTexto + ".", 404);
        return;
    }
    responderOk(res, "\"usuario\":" + usuarioJson(u));
}

void ServidorWeb::rutaEliminarUsuario(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    if (!activo->exigirAdmin(req, res)) return;
    std::string idTexto = req.matches[1];
    std::string error = activo->sistema.eliminarUsuario(std::stoi(idTexto));
    if (!error.empty()) {
        responderError(res, error, 404);
        return;
    }
    responderOk(res);
}

/** Carga masiva: el cuerpo de la petición es el contenido del archivo JSON. */
void ServidorWeb::rutaCargaMasiva(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    if (!activo->exigirAdmin(req, res)) return;
    std::string errores;
    int insertados = activo->sistema.cargarUsuariosTexto(req.body, errores);
    responderOk(res, "\"insertados\":" + std::to_string(insertados) + ",\"errores\":" + js(errores));
}

// --- Obras (Lista de Listas) --------------------------------------------

/** Administrador: todas las carteras. Artista: solo la suya. */
void ServidorWeb::rutaListarObras(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    const Sesion* s = activo->sesionDe(req, res);
    if (!s) return;
    bool esAdmin = s->rol == Sistema::Rol::Administrador;

    std::string lista;
    NodoArtista* inicio = activo->sistema.carteras().primero();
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

    std::string extra;
    if (!esAdmin) {
        Usuario* u = activo->sistema.usuarios().buscar(s->idUsuario);
        extra = ",\"yo\":" + usuarioJson(u);
    }
    responderOk(res, "\"obras\":[" + lista + "]" + extra);
}

void ServidorWeb::rutaImportarObra(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    const Sesion* s = activo->exigirArtista(req, res);
    if (!s) return;
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    std::string titulo = textoDe(c, "titulo");
    std::string lienzo = textoDe(c, "lienzo"); // contenido del archivo JSON
    if (titulo.empty()) {
        responderError(res, "El titulo es obligatorio.");
        return;
    }
    if (lienzo.empty()) {
        responderError(res, "Falta el archivo JSON del lienzo.");
        return;
    }

    std::string error;
    Obra* obra = activo->sistema.importarObra(s->idUsuario, titulo, lienzo, error);
    if (obra == nullptr) {
        responderError(res, "Lienzo: " + error);
        return;
    }
    responderOk(res, "\"obra\":" + obraJson(obra, ""));
}

void ServidorWeb::rutaEliminarObra(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    const Sesion* s = activo->exigirArtista(req, res);
    if (!s) return;
    std::string idTexto = req.matches[1];
    std::string error = activo->sistema.eliminarObra(s->idUsuario, std::stoi(idTexto));
    if (!error.empty()) {
        responderError(res, error);
        return;
    }
    responderOk(res);
}

// --- Lienzo (Matriz Dispersa) -------------------------------------------

void ServidorWeb::rutaExportarObra(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    const Sesion* s = activo->sesionDe(req, res);
    if (!s) return;
    std::string idTexto = req.matches[1];
    Obra* obra = activo->obraPermitida(*s, std::stoi(idTexto), res);
    if (!obra) return;
    res.set_content(activo->sistema.lienzoATexto(obra), "application/json; charset=utf-8");
}

// --- Evaluación (AVL) ---------------------------------------------------

void ServidorWeb::rutaEvaluarObra(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    if (!activo->exigirAdmin(req, res)) return;
    JsonValor c;
    if (!leerCuerpo(req, res, c)) return;

    const JsonValor* aprobar = c.campo("aprobar");
    if (aprobar == nullptr || !aprobar->esBooleano()) {
        responderError(res, "Falta \"aprobar\" (true/false).");
        return;
    }
    std::string idTexto = req.matches[1];
    std::string error = activo->sistema.evaluarObra(std::stoi(idTexto), aprobar->booleano);
    if (!error.empty()) {
        responderError(res, error, 404);
        return;
    }
    responderOk(res);
}

// --- Recorridos ---------------------------------------------------------

void ServidorWeb::rutaRecorridos(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    if (!activo->exigirAdmin(req, res)) return;

    std::string preorden;
    std::string inorden;
    std::string postorden;
    if (req.get_param_value("arbol") == "avl") {
        preorden = activo->sistema.bitacora().preorden();
        inorden = activo->sistema.bitacora().inorden();
        postorden = activo->sistema.bitacora().postorden();
    } else {
        preorden = activo->sistema.usuarios().preorden();
        inorden = activo->sistema.usuarios().inorden();
        postorden = activo->sistema.usuarios().postorden();
    }
    responderOk(res, "\"preorden\":" + js(preorden) + ",\"inorden\":" + js(inorden) +
                         ",\"postorden\":" + js(postorden));
}

// --- Reportes Graphviz --------------------------------------------------

/** Genera reportes/<nombre>.dot, .png y .svg y devuelve el SVG para mostrarlo. */
void ServidorWeb::rutaReporte(const Request& req, Response& res) {
    std::lock_guard<std::mutex> lock(activo->candado);
    const Sesion* s = activo->sesionDe(req, res);
    if (!s) return;
    Sistema& sistema = activo->sistema;
    std::string tipo = req.matches[1];
    bool admin = s->rol == Sistema::Rol::Administrador;
    std::string dot;
    std::string nombre;
    std::string motor = "dot";

    if (tipo == "bst" && admin) {
        dot = sistema.usuarios().generarDot();
        nombre = "bst";
    } else if (tipo == "avl" && admin) {
        dot = sistema.bitacora().generarDot();
        nombre = "avl";
    } else if (tipo == "lista" && admin) {
        dot = sistema.carteras().generarDot();
        nombre = "lista_de_listas";
    } else if (tipo == "cartera" && !admin) {
        dot = sistema.carteras().generarDotArtista(s->idUsuario);
        nombre = "cartera_" + std::to_string(s->idUsuario);
    } else if (tipo == "matriz") {
        Obra* obra = activo->obraPermitida(*s, parametroEntero(req, "obra"), res);
        if (!obra) return;
        dot = obra->lienzo->generarDot(obra->titulo);
        nombre = "matriz_" + std::to_string(obra->id);
        motor = "neato";
    } else {
        responderError(res, "Reporte no disponible.", 404);
        return;
    }

    std::string base = "reportes/" + nombre;
    bool generado = Graphviz::exportar(dot, base, motor) &&
                    Graphviz::renderizar(base + ".dot", base + ".svg", motor, "svg");
    if (!generado) {
        responderError(res, "No se pudo ejecutar Graphviz ('" + motor +
                                "'). Verifique que este instalado y en el PATH.", 500);
        return;
    }
    res.set_content(leerArchivo(base + ".svg"), "image/svg+xml");
}

/** Descarga de un reporte ya generado (.png, .dot o .svg). */
void ServidorWeb::rutaDescargarReporte(const Request& req, Response& res) {
    std::string archivo = req.matches[1];
    std::string extension = req.matches[2];
    std::string contenido = leerArchivo("reportes/" + archivo);
    if (contenido.empty()) {
        res.status = 404;
        return;
    }

    std::string tipoContenido = "text/plain";
    if (extension == "png") {
        tipoContenido = "image/png";
    } else if (extension == "svg") {
        tipoContenido = "image/svg+xml";
    }
    res.set_content(contenido, tipoContenido);
    res.set_header("Content-Disposition", "attachment; filename=\"" + archivo + "\"");
}

// ---------------------------------------------------------------------------
// Registro de rutas y arranque
// ---------------------------------------------------------------------------

void ServidorWeb::registrarRutas(httplib::Server& srv) {
    srv.Post("/api/login", rutaLogin);
    srv.Post("/api/logout", rutaLogout);
    srv.Post("/api/registro", rutaRegistro);

    srv.Get("/api/usuarios", rutaListarUsuarios);
    srv.Get(R"(/api/usuarios/(\d+))", rutaBuscarUsuario);
    srv.Delete(R"(/api/usuarios/(\d+))", rutaEliminarUsuario);
    srv.Post("/api/usuarios/carga", rutaCargaMasiva);

    srv.Get("/api/obras", rutaListarObras);
    srv.Post("/api/obras", rutaImportarObra);
    srv.Delete(R"(/api/obras/(\d+))", rutaEliminarObra);
    srv.Get(R"(/api/obras/(\d+)/exportar)", rutaExportarObra);
    srv.Post(R"(/api/obras/(\d+)/evaluar)", rutaEvaluarObra);

    srv.Get("/api/recorridos", rutaRecorridos);
    srv.Get(R"(/api/reportes/(\w+))", rutaReporte);
    srv.Get(R"(/reportes/([\w]+\.(png|dot|svg)))", rutaDescargarReporte);
}

bool ServidorWeb::iniciar(const std::string& host, int puerto, const std::string& carpetaWeb) {
    activo = this; // Las rutas (funciones static) usan este puntero para llegar al sistema
    httplib::Server srv;
    if (!srv.set_mount_point("/", carpetaWeb)) {
        std::cerr << "No se encontro la carpeta '" << carpetaWeb
                  << "'. Ejecute el programa desde la carpeta EDD_Fase1.\n";
        return false;
    }
    registrarRutas(srv);
    std::cout << "PixelCanvas Pro listo en http://localhost:" << puerto << "\n"
              << "Abra esa direccion en el navegador. Ctrl+C para detener.\n";
    return srv.listen(host, puerto);
}
