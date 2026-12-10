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
    responderJson(res, "{\"ok\":true" + (extra.empty() ? "" : "," + extra) + "}");
}

/** Parsea el cuerpo como objeto JSON; responde 400 si no lo es. */
bool leerCuerpo(const Request& req, Response& res, JsonValor& cuerpo) {
    try {
        cuerpo = Json::parsear(req.body.empty() ? "{}" : req.body);
        if (!cuerpo.esObjeto()) throw std::runtime_error("Se esperaba un objeto JSON");
        return true;
    } catch (const std::exception& e) {
        responderError(res, e.what());
        return false;
    }
}

int parametroEntero(const Request& req, const std::string& nombre, int porDefecto = 0) {
    if (!req.has_param(nombre)) return porDefecto;
    try { return std::stoi(req.get_param_value(nombre)); } catch (...) { return porDefecto; }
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
    auto it = sesiones.find(req.get_header_value("X-Token"));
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
    if (!obra || (s.rol == Sistema::Rol::Artista && obra->idArtista != s.idUsuario)) {
        responderError(res, "No existe la obra " + Obra::codigoObra(idObra) + ".", 404);
        return nullptr;
    }
    return obra;
}

// ---------------------------------------------------------------------------
// Rutas de la API
// ---------------------------------------------------------------------------

void ServidorWeb::registrarRutas(httplib::Server& srv) {
    // Cada manejador toma el candado: las estructuras no son seguras entre hilos
    auto con = [this](auto manejador) {
        return [this, manejador](const Request& req, Response& res) {
            std::lock_guard<std::mutex> lock(candado);
            manejador(req, res);
        };
    };

    // --- Sesión ---------------------------------------------------------
    srv.Post("/api/login", con([this](const Request& req, Response& res) {
        JsonValor c;
        if (!leerCuerpo(req, res, c)) return;
        const JsonValor* correo = c.campo("correo");
        const JsonValor* clave = c.campo("contrasena");
        Usuario* u = nullptr;
        std::string error;
        Sistema::Rol rol = sistema.iniciarSesion(correo ? correo->cadena : "",
                                                 clave ? clave->cadena : "", u, error);
        if (rol == Sistema::Rol::Ninguno) return responderError(res, error, 401);

        std::string token = nuevoToken();
        sesiones[token] = {rol, u ? u->id : 0};
        bool admin = rol == Sistema::Rol::Administrador;
        responderOk(res, "\"token\":" + js(token) + ",\"rol\":" + js(admin ? "admin" : "artista") +
                             ",\"id\":" + std::to_string(u ? u->id : 0) +
                             ",\"nombre\":" + js(admin ? "Administrador" : u->nombre));
    }));

    srv.Post("/api/logout", con([this](const Request& req, Response& res) {
        sesiones.erase(req.get_header_value("X-Token"));
        responderOk(res);
    }));

    // Registro autónomo (sin sesión) y registro manual del administrador
    srv.Post("/api/registro", con([this](const Request& req, Response& res) {
        JsonValor c;
        if (!leerCuerpo(req, res, c)) return;
        const JsonValor* id = c.campo("id");
        auto texto = [&c](const char* campo) {
            const JsonValor* v = c.campo(campo);
            return v ? v->cadena : std::string();
        };
        std::string error = sistema.registrarArtista(id ? static_cast<int>(id->numero) : 0,
                                                     texto("nombre"), texto("correo"),
                                                     texto("contrasena"));
        if (!error.empty()) return responderError(res, error);
        responderOk(res);
    }));

    // --- Usuarios (BST, solo administrador) -----------------------------
    srv.Get("/api/usuarios", con([this](const Request& req, Response& res) {
        if (!exigirAdmin(req, res)) return;
        std::string lista;
        sistema.usuarios().paraCadaInorden([&lista](Usuario* u) {
            if (!lista.empty()) lista += ",";
            lista += usuarioJson(u);
        });
        responderOk(res, "\"usuarios\":[" + lista + "]");
    }));

    srv.Get(R"(/api/usuarios/(\d+))", con([this](const Request& req, Response& res) {
        if (!exigirAdmin(req, res)) return;
        Usuario* u = sistema.usuarios().buscar(std::stoi(req.matches[1]));
        if (!u) return responderError(res, "No existe el usuario con ID " + std::string(req.matches[1]) + ".", 404);
        responderOk(res, "\"usuario\":" + usuarioJson(u));
    }));

    srv.Delete(R"(/api/usuarios/(\d+))", con([this](const Request& req, Response& res) {
        if (!exigirAdmin(req, res)) return;
        std::string error = sistema.eliminarUsuario(std::stoi(req.matches[1]));
        if (!error.empty()) return responderError(res, error, 404);
        responderOk(res);
    }));

    // Carga masiva: el cuerpo es el contenido del archivo JSON
    srv.Post("/api/usuarios/carga", con([this](const Request& req, Response& res) {
        if (!exigirAdmin(req, res)) return;
        std::string errores;
        int n = sistema.cargarUsuariosTexto(req.body, errores);
        responderOk(res, "\"insertados\":" + std::to_string(n) + ",\"errores\":" + js(errores));
    }));

    // --- Obras (Lista de Listas) ----------------------------------------
    // Administrador: todas las carteras. Artista: solo la suya.
    srv.Get("/api/obras", con([this](const Request& req, Response& res) {
        const Sesion* s = sesionDe(req, res);
        if (!s) return;
        std::string lista;
        NodoArtista* inicio = sistema.carteras().primero();
        if (inicio) {
            NodoArtista* a = inicio;
            do { // Recorrido de la cabecera circular
                if (s->rol == Sistema::Rol::Administrador || a->idArtista == s->idUsuario) {
                    for (NodoObra* n = a->primeraObra; n; n = n->siguiente) {
                        if (!lista.empty()) lista += ",";
                        lista += obraJson(n->obra, a->nombre);
                    }
                }
                a = a->siguiente;
            } while (a != inicio);
        }
        std::string extra;
        if (s->rol == Sistema::Rol::Artista) {
            Usuario* u = sistema.usuarios().buscar(s->idUsuario);
            extra = ",\"yo\":" + usuarioJson(u);
        }
        responderOk(res, "\"obras\":[" + lista + "]" + extra);
    }));

    srv.Post("/api/obras", con([this](const Request& req, Response& res) {
        const Sesion* s = exigirArtista(req, res);
        if (!s) return;
        JsonValor c;
        if (!leerCuerpo(req, res, c)) return;
        const JsonValor* titulo = c.campo("titulo");
        const JsonValor* lienzo = c.campo("lienzo"); // contenido del archivo JSON
        if (!titulo || titulo->cadena.empty()) return responderError(res, "El titulo es obligatorio.");
        if (!lienzo || lienzo->cadena.empty()) return responderError(res, "Falta el archivo JSON del lienzo.");

        std::string error;
        Obra* obra = sistema.importarObra(s->idUsuario, titulo->cadena, lienzo->cadena, error);
        if (!obra) return responderError(res, "Lienzo: " + error);
        responderOk(res, "\"obra\":" + obraJson(obra, ""));
    }));

    srv.Delete(R"(/api/obras/(\d+))", con([this](const Request& req, Response& res) {
        const Sesion* s = exigirArtista(req, res);
        if (!s) return;
        std::string error = sistema.eliminarObra(s->idUsuario, std::stoi(req.matches[1]));
        if (!error.empty()) return responderError(res, error);
        responderOk(res);
    }));

    // --- Lienzo (Matriz Dispersa) ---------------------------------------
    srv.Get(R"(/api/obras/(\d+)/exportar)", con([this](const Request& req, Response& res) {
        const Sesion* s = sesionDe(req, res);
        if (!s) return;
        Obra* obra = obraPermitida(*s, std::stoi(req.matches[1]), res);
        if (!obra) return;
        res.set_content(sistema.lienzoATexto(obra), "application/json; charset=utf-8");
    }));

    // --- Evaluación (AVL) -----------------------------------------------
    srv.Post(R"(/api/obras/(\d+)/evaluar)", con([this](const Request& req, Response& res) {
        if (!exigirAdmin(req, res)) return;
        JsonValor c;
        if (!leerCuerpo(req, res, c)) return;
        const JsonValor* aprobar = c.campo("aprobar");
        if (!aprobar || !aprobar->esBooleano()) return responderError(res, "Falta \"aprobar\" (true/false).");
        std::string error = sistema.evaluarObra(std::stoi(req.matches[1]), aprobar->booleano);
        if (!error.empty()) return responderError(res, error, 404);
        responderOk(res);
    }));

    // --- Recorridos -----------------------------------------------------
    srv.Get("/api/recorridos", con([this](const Request& req, Response& res) {
        if (!exigirAdmin(req, res)) return;
        bool avl = req.get_param_value("arbol") == "avl";
        responderOk(res, "\"preorden\":" + js(avl ? sistema.bitacora().preorden() : sistema.usuarios().preorden()) +
                             ",\"inorden\":" + js(avl ? sistema.bitacora().inorden() : sistema.usuarios().inorden()) +
                             ",\"postorden\":" + js(avl ? sistema.bitacora().postorden() : sistema.usuarios().postorden()));
    }));

    // --- Reportes Graphviz ----------------------------------------------
    // Genera reportes/<nombre>.dot, .png y .svg y devuelve el SVG para mostrarlo
    srv.Get(R"(/api/reportes/(\w+))", con([this](const Request& req, Response& res) {
        const Sesion* s = sesionDe(req, res);
        if (!s) return;
        std::string tipo = req.matches[1];
        bool admin = s->rol == Sistema::Rol::Administrador;
        std::string dot, nombre, motor = "dot";

        if (tipo == "bst" && admin) {
            dot = sistema.usuarios().generarDot(); nombre = "bst";
        } else if (tipo == "avl" && admin) {
            dot = sistema.bitacora().generarDot(); nombre = "avl";
        } else if (tipo == "lista" && admin) {
            dot = sistema.carteras().generarDot(); nombre = "lista_de_listas";
        } else if (tipo == "cartera" && !admin) {
            dot = sistema.carteras().generarDotArtista(s->idUsuario);
            nombre = "cartera_" + std::to_string(s->idUsuario);
        } else if (tipo == "matriz") {
            Obra* obra = obraPermitida(*s, parametroEntero(req, "obra"), res);
            if (!obra) return;
            dot = obra->lienzo->generarDot(obra->titulo);
            nombre = "matriz_" + std::to_string(obra->id);
            motor = MatrizDispersa::MOTOR_REPORTE;
        } else {
            return responderError(res, "Reporte no disponible.", 404);
        }

        std::string base = "reportes/" + nombre;
        if (!Graphviz::exportar(dot, base, motor) ||
            !Graphviz::renderizar(base + ".dot", base + ".svg", motor, "svg"))
            return responderError(res, "No se pudo ejecutar Graphviz ('" + motor +
                                           "'). Verifique que este instalado y en el PATH.", 500);
        res.set_content(leerArchivo(base + ".svg"), "image/svg+xml");
    }));

    // Descarga del PNG ya generado
    srv.Get(R"(/reportes/([\w]+\.(png|dot|svg)))", [](const Request& req, Response& res) {
        std::string ruta = "reportes/" + std::string(req.matches[1]);
        std::string contenido = leerArchivo(ruta);
        if (contenido.empty()) { res.status = 404; return; }
        std::string ext = req.matches[2];
        res.set_content(contenido, ext == "png" ? "image/png" : ext == "svg" ? "image/svg+xml" : "text/plain");
        res.set_header("Content-Disposition", "attachment; filename=\"" + std::string(req.matches[1]) + "\"");
    });
}

bool ServidorWeb::iniciar(const std::string& host, int puerto, const std::string& carpetaWeb) {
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
