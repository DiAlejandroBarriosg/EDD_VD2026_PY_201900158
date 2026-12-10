#include "Sistema.h"
#include "utilidades/Json.h"

#include <fstream>
#include <vector>

const std::string Sistema::CORREO_ADMIN = "pixeladmin@pixelart.org";
const std::string Sistema::CONTRASENA_ADMIN = "VD2026";

Sistema::Sistema() : siguienteIdUsuario(1), siguienteIdObra(1) {}

/** Acepta solo "#RRGGBB" (6 dígitos hexadecimales). Evita texto extraño dentro del DOT. */
bool Sistema::colorValido(const std::string& color) {
    if (color.size() != 7 || color[0] != '#') return false;
    for (size_t i = 1; i < color.size(); i++) {
        char c = color[i];
        bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        if (!hex) return false;
    }
    return true;
}

bool Sistema::correoValido(const std::string& correo) {
    size_t arroba = correo.find('@');
    return arroba != std::string::npos && arroba > 0 &&
           correo.find('.', arroba) != std::string::npos && correo.back() != '.';
}

Sistema::Rol Sistema::iniciarSesion(const std::string& correo, const std::string& contrasena,
                                    Usuario*& usuario, std::string& error) {
    usuario = nullptr;
    if (correo == CORREO_ADMIN) {
        if (contrasena == CONTRASENA_ADMIN) return Rol::Administrador;
        error = "Contrasena incorrecta.";
        return Rol::Ninguno;
    }
    Usuario* u = bst.buscarPorCorreo(correo);
    if (!u) { error = "No existe un usuario con ese correo."; return Rol::Ninguno; }
    if (u->contrasena != contrasena) { error = "Contrasena incorrecta."; return Rol::Ninguno; }
    usuario = u;
    return Rol::Artista;
}

std::string Sistema::registrarArtista(int id, const std::string& nombre,
                                      const std::string& correo, const std::string& contrasena) {
    if (nombre.empty() || correo.empty() || contrasena.empty())
        return "Nombre, correo y contrasena son obligatorios.";
    if (!correoValido(correo)) return "El correo \"" + correo + "\" no es valido.";
    if (correo == CORREO_ADMIN || bst.buscarPorCorreo(correo))
        return "El correo \"" + correo + "\" ya esta registrado.";
    if (id <= 0) id = siguienteIdUsuario;
    if (bst.buscar(id)) return "El ID " + std::to_string(id) + " ya existe.";

    Usuario* u = new Usuario(id, nombre, correo, contrasena);
    bst.insertar(u);
    u->cartera = lista.agregarArtista(id, nombre); // Enlace BST -> Lista de Listas
    if (id >= siguienteIdUsuario) siguienteIdUsuario = id + 1;
    return "";
}

std::string Sistema::eliminarUsuario(int id) {
    if (!bst.buscar(id)) return "No existe el usuario con ID " + std::to_string(id) + ".";
    lista.eliminarArtista(id); // Libera sus obras y lienzos
    bst.eliminar(id);          // Las entradas del AVL se conservan como historial
    return "";
}

int Sistema::cargarUsuariosJson(const std::string& ruta, std::string& errores) {
    errores.clear();
    try {
        return cargarUsuarios(Json::leerArchivo(ruta), errores);
    } catch (const std::exception& e) {
        errores = e.what();
        return 0;
    }
}

int Sistema::cargarUsuariosTexto(const std::string& json, std::string& errores) {
    errores.clear();
    try {
        return cargarUsuarios(Json::parsear(json), errores);
    } catch (const std::exception& e) {
        errores = e.what();
        return 0;
    }
}

int Sistema::cargarUsuarios(const JsonValor& raiz, std::string& errores) {
    if (!raiz.esArreglo()) { errores = "El archivo debe contener un arreglo de usuarios."; return 0; }

    int insertados = 0;
    for (size_t i = 0; i < raiz.elementos.size(); i++) {
        const JsonValor& item = raiz.elementos[i];
        try {
            int id = item.enteroDe("id");
            std::string err;
            // En la carga masiva el ID viene del archivo: no se asigna uno automático
            if (id <= 0) err = "El ID debe ser un entero positivo.";
            else err = registrarArtista(id, item.cadenaDe("nombre"), item.cadenaDe("correo"),
                                        item.cadenaDe("contrasena"));
            if (err.empty()) insertados++;
            else errores += "Registro " + std::to_string(i + 1) + ": " + err + "\n";
        } catch (const std::exception& e) {
            errores += "Registro " + std::to_string(i + 1) + ": " + e.what() + "\n";
        }
    }
    return insertados;
}

Obra* Sistema::crearObra(int idArtista, const std::string& titulo) {
    Usuario* u = bst.buscar(idArtista);
    if (!u || titulo.empty()) return nullptr;
    if (!u->cartera) u->cartera = lista.agregarArtista(u->id, u->nombre);
    Obra* obra = new Obra(siguienteIdObra++, titulo, idArtista);
    u->cartera->agregarObra(obra);
    return obra;
}

Obra* Sistema::importarObra(int idArtista, const std::string& titulo, const std::string& json,
                            std::string& error) {
    Usuario* u = bst.buscar(idArtista);
    if (!u || titulo.empty()) { error = "Artista o titulo invalido."; return nullptr; }

    // Se carga primero en una obra suelta; solo si el lienzo es válido entra a la cartera
    Obra* obra = new Obra(siguienteIdObra, titulo, idArtista);
    error = cargarLienzoTexto(obra, json);
    if (!error.empty()) { delete obra; return nullptr; }

    siguienteIdObra++;
    if (!u->cartera) u->cartera = lista.agregarArtista(u->id, u->nombre);
    u->cartera->agregarObra(obra);
    return obra;
}

std::string Sistema::cargarLienzoJson(Obra* obra, const std::string& ruta) {
    if (!obra) return "Obra invalida.";
    try {
        return cargarLienzo(obra, Json::leerArchivo(ruta));
    } catch (const std::exception& e) {
        return e.what();
    }
}

std::string Sistema::cargarLienzoTexto(Obra* obra, const std::string& json) {
    if (!obra) return "Obra invalida.";
    try {
        return cargarLienzo(obra, Json::parsear(json));
    } catch (const std::exception& e) {
        return e.what();
    }
}

std::string Sistema::cargarLienzo(Obra* obra, const JsonValor& raiz) {
    try {
        if (!raiz.esArreglo()) return "El archivo debe contener un arreglo de capas.";

        // Se aplican las capas en orden de id_capa: la mayor queda encima
        std::vector<const JsonValor*> capas;
        for (const JsonValor& c : raiz.elementos) {
            c.enteroDe("id_capa"); // valida que exista
            capas.push_back(&c);
        }
        // Ordenamiento por inserción según id_capa (de menor a mayor). Es estable:
        // si dos capas tienen el mismo id, conservan el orden en que venían en el archivo.
        for (size_t i = 1; i < capas.size(); i++) {
            const JsonValor* capaActual = capas[i];
            int idActual = capaActual->enteroDe("id_capa");
            size_t j = i;
            while (j > 0 && capas[j - 1]->enteroDe("id_capa") > idActual) {
                capas[j] = capas[j - 1]; // Se corre una posición a la derecha
                j--;
            }
            capas[j] = capaActual;
        }

        // Se valida todo antes de pintar, para no dejar el lienzo a medias
        int totalPixeles = 0;
        for (const JsonValor* capa : capas) {
            const JsonValor* pixeles = capa->campo("pixeles");
            if (!pixeles || !pixeles->esArreglo()) return "Una capa no tiene arreglo \"pixeles\".";
            for (const JsonValor& p : pixeles->elementos) {
                int fila = p.enteroDe("fila");
                int columna = p.enteroDe("columna");
                if (fila < 0 || columna < 0)
                    return "Coordenadas negativas no permitidas.";
                // Tope para que el reporte (que dibuja también las celdas vacías) no congele Graphviz
                if (fila >= MAX_COORDENADA || columna >= MAX_COORDENADA)
                    return "Coordenada fuera del lienzo: fila y columna deben ser menores a " +
                           std::to_string(MAX_COORDENADA) + ".";
                std::string color = p.cadenaDe("color");
                if (!colorValido(color))
                    return "Color invalido \"" + color + "\": use el formato #RRGGBB.";
                totalPixeles++;
            }
        }
        if (totalPixeles == 0) return "El lienzo no tiene pixeles.";
        for (const JsonValor* capa : capas)
            for (const JsonValor& p : capa->campo("pixeles")->elementos)
                obra->lienzo->insertar(p.enteroDe("fila"), p.enteroDe("columna"), p.cadenaDe("color"));
    } catch (const std::exception& e) {
        return e.what();
    }
    return "";
}

std::string Sistema::lienzoATexto(const Obra* obra) const {
    std::string out = "[\n  {\n    \"id_capa\": 1,\n    \"pixeles\": [";
    bool primero = true;
    // Recorrido por las cabeceras de fila: solo se visitan los píxeles existentes
    for (const NodoCabecera* f = obra->lienzo->primeraFila(); f; f = f->siguiente) {
        for (const NodoPixel* p = f->acceso; p; p = p->derecha) {
            if (!primero) out += ","; // Coma entre píxeles, menos antes del primero
            out += "\n";
            out += "      { \"fila\": " + std::to_string(p->fila) + ", \"columna\": " +
                   std::to_string(p->columna) + ", \"color\": \"" + p->color + "\" }";
            primero = false;
        }
    }
    out += "\n    ]\n  }\n]\n";
    return out;
}

std::string Sistema::exportarLienzoJson(const Obra* obra, const std::string& ruta) const {
    if (!obra) return "Obra invalida.";
    std::ofstream out(ruta);
    if (!out) return "No se pudo escribir " + ruta;
    out << lienzoATexto(obra);
    return "";
}

std::string Sistema::eliminarObra(int idArtista, int idObra) {
    NodoArtista* cartera = lista.buscarArtista(idArtista);
    if (cartera == nullptr) return "La obra no existe en su cartera.";
    Obra* obra = cartera->buscarObra(idObra);
    if (obra == nullptr) return "La obra no existe en su cartera.";
    if (obra->estado != EstadoObra::Pendiente)
        return "Solo se pueden eliminar obras pendientes de revision.";
    cartera->eliminarObra(idObra);
    return "";
}

std::string Sistema::evaluarObra(int idObra, bool aprobar) {
    Obra* obra = lista.buscarObra(idObra);
    if (!obra) return "No existe la obra " + Obra::codigoObra(idObra) + ".";
    if (aprobar) {
        obra->estado = EstadoObra::Aceptado;
    } else {
        obra->estado = EstadoObra::Rechazado;
    }
    avl.insertar(obra->id, obra->titulo, aprobar);
    return "";
}
