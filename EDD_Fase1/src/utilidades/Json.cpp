#include "Json.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

const JsonValor* JsonValor::campo(const std::string& nombre) const {
    for (const auto& c : campos)
        if (c.first == nombre) return &c.second;
    return nullptr;
}

int JsonValor::enteroDe(const std::string& nombre) const {
    const JsonValor* v = campo(nombre);
    if (!v || v->tipo != Tipo::Numero)
        throw std::runtime_error("Falta el campo numerico \"" + nombre + "\"");
    return static_cast<int>(v->numero);
}

std::string JsonValor::cadenaDe(const std::string& nombre) const {
    const JsonValor* v = campo(nombre);
    if (!v) throw std::runtime_error("Falta el campo \"" + nombre + "\"");
    if (v->tipo == Tipo::Cadena) return v->cadena;
    if (v->tipo == Tipo::Numero) { // Se acepta "contrasena": 12345
        std::ostringstream s;
        s << static_cast<long long>(v->numero);
        return s.str();
    }
    throw std::runtime_error("El campo \"" + nombre + "\" debe ser texto");
}

namespace {

class Parser {
public:
    explicit Parser(const std::string& t) : txt(t), i(0) {}

    JsonValor documento() {
        JsonValor v = valor();
        espacios();
        if (i != txt.size()) error("contenido extra al final");
        return v;
    }

private:
    const std::string& txt;
    size_t i;

    [[noreturn]] void error(const std::string& msg) {
        throw std::runtime_error("JSON invalido (posicion " + std::to_string(i) + "): " + msg);
    }

    void espacios() {
        while (i < txt.size() && (txt[i] == ' ' || txt[i] == '\n' || txt[i] == '\r' || txt[i] == '\t'))
            i++;
    }

    void esperar(char c) {
        espacios();
        if (i >= txt.size() || txt[i] != c) error(std::string("se esperaba '") + c + "'");
        i++;
    }

    JsonValor valor() {
        espacios();
        if (i >= txt.size()) error("fin inesperado");
        char c = txt[i];
        if (c == '{') return objeto();
        if (c == '[') return arreglo();
        if (c == '"') { JsonValor v; v.tipo = JsonValor::Tipo::Cadena; v.cadena = cadena(); return v; }
        if (c == '-' || (c >= '0' && c <= '9')) return numero();
        if (txt.compare(i, 4, "true") == 0) { i += 4; JsonValor v; v.tipo = JsonValor::Tipo::Booleano; v.booleano = true; return v; }
        if (txt.compare(i, 5, "false") == 0) { i += 5; JsonValor v; v.tipo = JsonValor::Tipo::Booleano; return v; }
        if (txt.compare(i, 4, "null") == 0) { i += 4; return JsonValor(); }
        error("valor no reconocido");
    }

    JsonValor objeto() {
        JsonValor v; v.tipo = JsonValor::Tipo::Objeto;
        esperar('{');
        espacios();
        if (i < txt.size() && txt[i] == '}') { i++; return v; }
        while (true) {
            espacios();
            std::string clave = cadena();
            esperar(':');
            v.campos.emplace_back(clave, valor());
            espacios();
            if (i < txt.size() && txt[i] == ',') { i++; continue; }
            esperar('}');
            return v;
        }
    }

    JsonValor arreglo() {
        JsonValor v; v.tipo = JsonValor::Tipo::Arreglo;
        esperar('[');
        espacios();
        if (i < txt.size() && txt[i] == ']') { i++; return v; }
        while (true) {
            v.elementos.push_back(valor());
            espacios();
            if (i < txt.size() && txt[i] == ',') { i++; continue; }
            esperar(']');
            return v;
        }
    }

    std::string cadena() {
        if (i >= txt.size() || txt[i] != '"') error("se esperaba una cadena");
        i++;
        std::string r;
        while (i < txt.size() && txt[i] != '"') {
            char c = txt[i++];
            if (c == '\\' && i < txt.size()) {
                char e = txt[i++];
                switch (e) {
                    case 'n': r += '\n'; break;
                    case 't': r += '\t'; break;
                    case 'r': r += '\r'; break;
                    case 'u': // Se conserva tal cual; no se necesita unicode escapado
                        r += "\\u"; break;
                    default: r += e;
                }
            } else {
                r += c;
            }
        }
        if (i >= txt.size()) error("cadena sin cerrar");
        i++;
        return r;
    }

    JsonValor numero() {
        size_t inicio = i;
        if (txt[i] == '-') i++;
        while (i < txt.size() && (isdigit(static_cast<unsigned char>(txt[i])) || txt[i] == '.' ||
                                  txt[i] == 'e' || txt[i] == 'E' || txt[i] == '+' || txt[i] == '-'))
            i++;
        JsonValor v; v.tipo = JsonValor::Tipo::Numero;
        v.numero = std::strtod(txt.substr(inicio, i - inicio).c_str(), nullptr);
        return v;
    }
};

} // namespace

namespace Json {

JsonValor parsear(const std::string& texto) { return Parser(texto).documento(); }

JsonValor leerArchivo(const std::string& ruta) {
    std::ifstream archivo(ruta);
    if (!archivo) throw std::runtime_error("No se pudo abrir " + ruta);
    std::stringstream buffer;
    buffer << archivo.rdbuf();
    return parsear(buffer.str());
}

} // namespace Json
