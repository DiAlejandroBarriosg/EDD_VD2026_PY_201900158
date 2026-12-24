#include "Sistema.h"
#include "utilidades/Json.h"
#include "utilidades/Texto.h"

#include <cmath>
#include <fstream>
#include <sstream>
#include <vector>

using namespace std;

const string Sistema::CORREO_ADMIN = "pixeladmin@pixelart.org";
const string Sistema::CONTRASENA_ADMIN = "VD2026";

Sistema::Sistema() : siguienteIdUsuario(1), siguienteIdObra(1), siguienteIdCompra(1) {}

/** Acepta solo "#RRGGBB" (6 dígitos hexadecimales). Evita texto extraño dentro del DOT. */
bool Sistema::colorValido(const string& color) {
    if (color.size() != 7) return false; // "#" + 6 caracteres
    if (color[0] != '#') return false;

    // Cada uno de los 6 caracteres debe ser 0-9, a-f o A-F
    for (size_t i = 1; i < color.size(); i++) {
        char c = color[i];
        bool esDigito = c >= '0' && c <= '9';
        bool esLetraMinuscula = c >= 'a' && c <= 'f';
        bool esLetraMayuscula = c >= 'A' && c <= 'F';
        if (!esDigito && !esLetraMinuscula && !esLetraMayuscula) return false;
    }
    return true;
}

bool Sistema::correoValido(const string& correo) {
    size_t arroba = correo.find('@');
    return arroba != string::npos && arroba > 0 &&
           correo.find('.', arroba) != string::npos && correo.back() != '.';
}

Sistema::Rol Sistema::iniciarSesion(const string& identificador, const string& contrasena,
                                    Usuario*& usuario, Cliente*& cliente, string& error) {
    usuario = nullptr;
    cliente = nullptr;
    if (identificador == CORREO_ADMIN) {
        if (contrasena == CONTRASENA_ADMIN) return Rol::Administrador;
        error = "Contrasena incorrecta.";
        return Rol::Ninguno;
    }

    // Solo dígitos: es un DPI, se valida en la Tabla Hash
    if (Texto::soloDigitos(identificador)) {
        Cliente* c = tabla.buscar(identificador);
        if (c == nullptr) { error = "No existe un cliente con ese DPI."; return Rol::Ninguno; }
        if (c->contrasena != contrasena) { error = "Contrasena incorrecta."; return Rol::Ninguno; }
        if (c->estado == EstadoCuenta::Bloqueada) {
            error = "Su cuenta esta bloqueada. Comuniquese con el administrador.";
            return Rol::Ninguno;
        }
        if (c->estado == EstadoCuenta::Inhabilitada) {
            error = "Su cuenta esta inhabilitada. Comuniquese con el administrador.";
            return Rol::Ninguno;
        }
        cliente = c;
        return Rol::Cliente;
    }

    // Si no, es un correo: se busca al artista en el BST
    Usuario* u = bst.buscarPorCorreo(identificador);
    if (!u) { error = "No existe un usuario con ese correo."; return Rol::Ninguno; }
    if (u->contrasena != contrasena) { error = "Contrasena incorrecta."; return Rol::Ninguno; }
    usuario = u;
    return Rol::Artista;
}

string Sistema::registrarArtista(int id, const string& nombre,
                                      const string& correo, const string& contrasena) {
    if (nombre.empty() || correo.empty() || contrasena.empty())
        return "Nombre, correo y contrasena son obligatorios.";
    if (!correoValido(correo)) return "El correo \"" + correo + "\" no es valido.";
    if (correo == CORREO_ADMIN || bst.buscarPorCorreo(correo))
        return "El correo \"" + correo + "\" ya esta registrado.";
    if (id <= 0) id = siguienteIdUsuario;
    if (bst.buscar(id)) return "El ID " + to_string(id) + " ya existe.";

    Usuario* u = new Usuario(id, nombre, correo, contrasena);
    bst.insertar(u);
    u->cartera = lista.agregarArtista(id, nombre); // Enlace BST -> Lista de Listas
    if (id >= siguienteIdUsuario) siguienteIdUsuario = id + 1;
    return "";
}

string Sistema::editarPerfil(int id, const string& nombre, const string& correo,
                             const string& contrasena) {
    Usuario* u = bst.buscar(id);
    if (u == nullptr) return "No existe el usuario con ID " + to_string(id) + ".";
    if (nombre.empty() || correo.empty()) return "Nombre y correo son obligatorios.";
    if (!correoValido(correo)) return "El correo \"" + correo + "\" no es valido.";

    Usuario* duenoDelCorreo = bst.buscarPorCorreo(correo);
    bool esDeOtro = duenoDelCorreo != nullptr && duenoDelCorreo != u;
    if (correo == CORREO_ADMIN || esDeOtro) return "El correo \"" + correo + "\" ya esta registrado.";

    // El ID es la llave del BST y no cambia, así que el nodo se queda en su lugar
    u->nombre = nombre;
    u->correo = correo;
    if (!contrasena.empty()) u->contrasena = contrasena;
    if (u->cartera != nullptr) u->cartera->nombre = nombre; // También en la Lista de Listas
    return "";
}

string Sistema::eliminarUsuario(int id) {
    Usuario* u = bst.buscar(id);
    if (u == nullptr) return "No existe el usuario con ID " + to_string(id) + ".";

    // Sus obras a la venta salen primero del Árbol B, porque su cartera se va a liberar
    if (u->cartera != nullptr) {
        NodoObra* n = u->cartera->primeraObra;
        while (n != nullptr) {
            if (n->obra->estado == EstadoObra::Publicado) {
                retirarDelCatalogo(n->obra, EstadoObra::Eliminado, "El admin ha eliminado la obra");
            }
            n = n->siguiente;
        }
    }
    lista.eliminarArtista(id); // Libera sus obras y lienzos
    bst.eliminar(id);          // Las entradas del AVL se conservan como historial
    return "";
}

int Sistema::cargarUsuariosJson(const string& ruta, string& errores) {
    errores.clear();
    try {
        return cargarUsuarios(Json::leerArchivo(ruta), errores);
    } catch (const exception& e) {
        errores = e.what();
        return 0;
    }
}

int Sistema::cargarUsuariosTexto(const string& json, string& errores) {
    errores.clear();
    try {
        return cargarUsuarios(Json::parsear(json), errores);
    } catch (const exception& e) {
        errores = e.what();
        return 0;
    }
}

int Sistema::cargarUsuarios(const JsonValor& raiz, string& errores) {
    if (!raiz.esArreglo()) { errores = "El archivo debe contener un arreglo de usuarios."; return 0; }

    int insertados = 0;
    for (size_t i = 0; i < raiz.elementos.size(); i++) {
        const JsonValor& item = raiz.elementos[i];
        try {
            int id = item.enteroDe("id");
            string err;
            // En la carga masiva el ID viene del archivo: no se asigna uno automático
            if (id <= 0) err = "El ID debe ser un entero positivo.";
            else err = registrarArtista(id, item.cadenaDe("nombre"), item.cadenaDe("correo"),
                                        item.cadenaDe("contrasena"));
            if (err.empty()) insertados++;
            else errores += "Registro " + to_string(i + 1) + ": " + err + "\n";
        } catch (const exception& e) {
            errores += "Registro " + to_string(i + 1) + ": " + e.what() + "\n";
        }
    }
    return insertados;
}

Obra* Sistema::crearObra(int idArtista, const string& titulo) {
    Usuario* u = bst.buscar(idArtista);
    if (!u || titulo.empty()) return nullptr;
    if (!u->cartera) u->cartera = lista.agregarArtista(u->id, u->nombre);
    Obra* obra = new Obra(siguienteIdObra++, titulo, idArtista);
    u->cartera->agregarObra(obra);
    return obra;
}

Obra* Sistema::importarObra(int idArtista, const string& titulo, const string& json,
                            string& error) {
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

string Sistema::cargarLienzoJson(Obra* obra, const string& ruta) {
    if (!obra) return "Obra invalida.";
    try {
        return cargarLienzo(obra, Json::leerArchivo(ruta));
    } catch (const exception& e) {
        return e.what();
    }
}

string Sistema::cargarLienzoTexto(Obra* obra, const string& json) {
    if (!obra) return "Obra invalida.";
    try {
        return cargarLienzo(obra, Json::parsear(json));
    } catch (const exception& e) {
        return e.what();
    }
}

string Sistema::cargarLienzo(Obra* obra, const JsonValor& raiz) {
    try {
        if (!raiz.esArreglo()) return "El archivo debe contener un arreglo de capas.";

        // Se aplican las capas en orden de id_capa: la mayor queda encima
        vector<const JsonValor*> capas;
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
                string color = p.cadenaDe("color");
                if (!colorValido(color))
                    return "Color invalido \"" + color + "\": use el formato #RRGGBB.";
                totalPixeles++;
            }
        }
        if (totalPixeles == 0) return "El lienzo no tiene pixeles.";
        for (const JsonValor* capa : capas)
            for (const JsonValor& p : capa->campo("pixeles")->elementos)
                obra->lienzo->insertar(p.enteroDe("fila"), p.enteroDe("columna"), p.cadenaDe("color"));
    } catch (const exception& e) {
        return e.what();
    }
    return "";
}

string Sistema::lienzoATexto(const Obra* obra) const {
    string out = "[\n  {\n    \"id_capa\": 1,\n    \"pixeles\": [";
    bool primero = true;
    // Recorrido por las cabeceras de fila: solo se visitan los píxeles existentes
    for (const NodoCabecera* f = obra->lienzo->primeraFila(); f; f = f->siguiente) {
        for (const NodoPixel* p = f->acceso; p; p = p->derecha) {
            if (!primero) out += ","; // Coma entre píxeles, menos antes del primero
            out += "\n";
            out += "      { \"fila\": " + to_string(p->fila) + ", \"columna\": " +
                   to_string(p->columna) + ", \"color\": \"" + p->color + "\" }";
            primero = false;
        }
    }
    out += "\n    ]\n  }\n]\n";
    return out;
}

string Sistema::exportarLienzoJson(const Obra* obra, const string& ruta) const {
    if (!obra) return "Obra invalida.";
    ofstream out(ruta);
    if (!out) return "No se pudo escribir " + ruta;
    out << lienzoATexto(obra);
    return "";
}

string Sistema::eliminarObra(int idArtista, int idObra) {
    NodoArtista* cartera = lista.buscarArtista(idArtista);
    if (cartera == nullptr) return "La obra no existe en su cartera.";
    Obra* obra = cartera->buscarObra(idObra);
    if (obra == nullptr) return "La obra no existe en su cartera.";
    if (obra->estado != EstadoObra::Pendiente)
        return "Solo se pueden eliminar obras pendientes de revision.";
    cartera->eliminarObra(idObra);
    return "";
}

string Sistema::evaluarObra(int idObra, bool aprobar) {
    Obra* obra = lista.buscarObra(idObra);
    if (!obra) return "No existe la obra " + Obra::codigoObra(idObra) + ".";
    if (obra->estado != EstadoObra::Pendiente) {
        return "La obra " + obra->codigo() + " ya fue evaluada (" + estadoATexto(obra->estado) +
               "). La decision es definitiva.";
    }
    if (aprobar) {
        obra->estado = EstadoObra::Aceptado;
    } else {
        obra->estado = EstadoObra::Rechazado;
    }
    avl.insertar(obra->id, obra->titulo, obra->estado, estadoATexto(obra->estado));
    return "";
}

// ---------------------------------------------------------------------------
// Clientes (Tabla Hash)
// ---------------------------------------------------------------------------

string Sistema::registrarCliente(const string& dpi, const string& nombre, const string& contrasena) {
    if (dpi.empty() || nombre.empty() || contrasena.empty()) return "DPI, nombre y contrasena son obligatorios.";
    if (!Texto::soloDigitos(dpi)) return "El DPI \"" + dpi + "\" solo puede tener digitos.";

    Cliente* nuevo = new Cliente(dpi, nombre, contrasena);
    if (!tabla.insertar(nuevo)) {
        delete nuevo;
        return "El DPI " + dpi + " ya existe.";
    }
    return "";
}

int Sistema::cargarClientesTexto(const string& json, string& errores) {
    errores.clear();
    try {
        return cargarClientes(Json::parsear(json), errores);
    } catch (const exception& e) {
        errores = e.what();
        return 0;
    }
}

int Sistema::cargarClientesJson(const string& ruta, string& errores) {
    errores.clear();
    try {
        return cargarClientes(Json::leerArchivo(ruta), errores);
    } catch (const exception& e) {
        errores = e.what();
        return 0;
    }
}

int Sistema::cargarClientes(const JsonValor& raiz, string& errores) {
    if (!raiz.esArreglo()) { errores = "El archivo debe contener un arreglo de clientes."; return 0; }

    int insertados = 0;
    for (size_t i = 0; i < raiz.elementos.size(); i++) {
        const JsonValor& item = raiz.elementos[i];
        string error;
        try {
            // El ejemplo del enunciado usa "password"; también se acepta "contrasena"
            string campoClave = "password";
            if (item.campo("password") == nullptr && item.campo("contrasena") != nullptr) campoClave = "contrasena";
            error = registrarCliente(Texto::recortar(item.cadenaDe("dpi")), item.cadenaDe("nombre"),
                                     item.cadenaDe(campoClave));
        } catch (const exception& e) {
            error = e.what();
        }
        if (error.empty()) insertados++;
        else errores += "Registro " + to_string(i + 1) + ": " + error + "\n";
    }
    return insertados;
}

string Sistema::cambiarEstadoCliente(const string& dpi, EstadoCuenta estado) {
    Cliente* c = tabla.buscar(dpi);
    if (c == nullptr) return "No existe un cliente con el DPI " + dpi + ".";
    c->estado = estado;
    return "";
}

// ---------------------------------------------------------------------------
// Red vial (Grafo)
// ---------------------------------------------------------------------------

string Sistema::registrarRuta(const string& origen, const string& destino, const string& distancia) {
    if (Texto::recortar(origen).empty() || Texto::recortar(destino).empty())
        return "El origen y el destino son obligatorios.";
    if (Texto::aClave(origen) == Texto::aClave(destino))
        return "El origen y el destino no pueden ser el mismo departamento.";
    double km = 0;
    if (!Texto::aNumero(distancia, km))
        return "La distancia \"" + Texto::recortar(distancia) + "\" no es un numero.";
    if (km <= 0) return "La distancia debe ser mayor que 0.";
    grafo.agregarRuta(origen, destino, km);
    return "";
}

int Sistema::cargarRutasTexto(const string& contenido, string& errores) {
    errores.clear();
    istringstream entrada(contenido);
    string linea;
    int numero = 0;
    int cargadas = 0;
    while (getline(entrada, linea)) {
        numero++;
        if (Texto::recortar(linea).empty()) continue; // Las líneas vacías se ignoran

        string error;
        size_t coma1 = linea.find(',');
        size_t coma2 = string::npos;
        if (coma1 != string::npos) coma2 = linea.find(',', coma1 + 1);
        if (coma2 == string::npos) {
            error = "Se esperaba: origen, destino, distancia.";
        } else {
            error = registrarRuta(linea.substr(0, coma1), linea.substr(coma1 + 1, coma2 - coma1 - 1),
                                  linea.substr(coma2 + 1));
        }
        if (error.empty()) cargadas++;
        else errores += "Linea " + to_string(numero) + ": " + error + "\n";
    }
    return cargadas;
}

int Sistema::cargarRutasArchivo(const string& ruta, string& errores) {
    ifstream archivo(ruta);
    if (!archivo) { errores = "No se pudo abrir " + ruta; return 0; }
    stringstream contenido;
    contenido << archivo.rdbuf();
    return cargarRutasTexto(contenido.str(), errores);
}

// ---------------------------------------------------------------------------
// Marketplace (Árbol B + Grafo + AVL)
// ---------------------------------------------------------------------------

string Sistema::publicarObra(int idArtista, int idObra, double precio, const string& departamento) {
    NodoArtista* cartera = lista.buscarArtista(idArtista);
    Obra* obra = nullptr;
    if (cartera != nullptr) obra = cartera->buscarObra(idObra);
    if (obra == nullptr) return "La obra no existe en su cartera.";

    if (obra->estado == EstadoObra::Pendiente) return "El administrador todavia no ha aprobado la obra.";
    if (obra->estado == EstadoObra::Rechazado) return "La obra fue rechazada y no se puede publicar.";
    if (obra->estado == EstadoObra::Publicado) return "La obra ya esta publicada.";
    if (obra->estado == EstadoObra::Vendido) return "La obra ya fue vendida.";
    if (obra->estado == EstadoObra::Eliminado) return "El administrador elimino esta obra del catalogo.";

    if (!(precio >= 0.01)) return "El precio debe ser mayor que 0.";
    if (precio > 1000000000) return "El precio es demasiado grande.";
    precio = floor(precio * 100 + 0.5) / 100; // Se redondea a centavos
    NodoDepartamento* origen = grafo.buscar(departamento);
    if (origen == nullptr) return "El departamento de origen no esta en las rutas cargadas.";

    Publicacion* p = new Publicacion(obra->id, obra->titulo, precio, origen->nombre, cartera);
    arbolB.insertar(p);
    obra->publicacion = p;
    obra->estado = EstadoObra::Publicado;
    return "";
}

void Sistema::retirarDelCatalogo(Obra* obra, EstadoObra nuevoEstado, const string& texto) {
    Publicacion* p = arbolB.extraer(obra->publicacion->precio, obra->id);
    delete p;
    obra->publicacion = nullptr;
    obra->estado = nuevoEstado;
    avl.insertar(obra->id, obra->titulo, nuevoEstado, texto);
}

string Sistema::eliminarPublicacion(int idObra) {
    Obra* obra = lista.buscarObra(idObra);
    if (obra == nullptr || obra->estado != EstadoObra::Publicado)
        return "La obra " + Obra::codigoObra(idObra) + " no esta en el catalogo.";
    retirarDelCatalogo(obra, EstadoObra::Eliminado, "El admin ha eliminado la obra");
    return "";
}

Ruta* Sistema::cotizarEnvio(int idObra, const string& destino, string& error) {
    Obra* obra = lista.buscarObra(idObra);
    if (obra == nullptr || obra->estado != EstadoObra::Publicado) {
        error = "La obra ya no esta disponible.";
        return nullptr;
    }
    if (Texto::recortar(destino).empty()) {
        error = "Ingrese el departamento de destino.";
        return nullptr;
    }
    if (grafo.buscar(destino) == nullptr) {
        error = "Fuera del radar: \"" + Texto::recortar(destino) +
                "\" no esta en las rutas cargadas. Actualice su direccion o busque otra obra.";
        return nullptr;
    }
    Ruta* ruta = grafo.calcularRuta(obra->publicacion->departamento, destino);
    if (ruta == nullptr) {
        error = "Fuera de cobertura: no hay una ruta desde " + obra->publicacion->departamento + " hasta " +
                grafo.buscar(destino)->nombre + ". Actualice su direccion o busque otra obra.";
    }
    return ruta;
}

Compra* Sistema::comprarObra(const string& dpi, int idObra, const string& destino, string& error) {
    Cliente* cliente = tabla.buscar(dpi);
    if (cliente == nullptr) { error = "No existe el cliente."; return nullptr; }

    Ruta* ruta = cotizarEnvio(idObra, destino, error); // Valida la obra y la cobertura
    if (ruta == nullptr) return nullptr;

    Obra* obra = lista.buscarObra(idObra);
    Publicacion* p = obra->publicacion;
    string artista = p->artista->nombre;
    Compra* compra = new Compra(siguienteIdCompra, obra->id, obra->titulo, artista, p->precio,
                                p->departamento, grafo.buscar(destino)->nombre, ruta);
    siguienteIdCompra++;
    cliente->agregarCompra(compra);
    retirarDelCatalogo(obra, EstadoObra::Vendido, "vendida: de " + artista + " a " + cliente->nombre);
    return compra;
}
