#include "Json.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

using namespace std;

const JsonValor* JsonValor::campo(const string& nombre) const {
    // Búsqueda lineal entre los campos del objeto (nombre, valor)
    for (size_t i = 0; i < campos.size(); i++) {
        if (campos[i].first == nombre) return &campos[i].second;
    }
    return nullptr;
}

int JsonValor::enteroDe(const string& nombre) const {
    const JsonValor* v = campo(nombre);
    if (!v || v->tipo != Tipo::Numero)
        throw runtime_error("Falta el campo numerico \"" + nombre + "\"");
    return static_cast<int>(v->numero);
}

string JsonValor::cadenaDe(const string& nombre) const {
    const JsonValor* v = campo(nombre);
    if (!v) throw runtime_error("Falta el campo \"" + nombre + "\"");
    if (v->tipo == Tipo::Cadena) return v->cadena;
    if (v->tipo == Tipo::Numero) { // Se acepta "contrasena": 12345
        ostringstream s;
        s << static_cast<long long>(v->numero);
        return s.str();
    }
    throw runtime_error("El campo \"" + nombre + "\" debe ser texto");
}

namespace {

class Parser {
public:
    explicit Parser(const string& t) : txt(t), i(0) {}

    JsonValor documento() {
        JsonValor v = valor();
        espacios();
        if (i != txt.size()) error("contenido extra al final");
        return v;
    }

private:
    const string& txt;
    size_t i;

    [[noreturn]] void error(const string& msg) {
        throw runtime_error("JSON invalido (posicion " + to_string(i) + "): " + msg);
    }

    void espacios() {
        while (i < txt.size() && (txt[i] == ' ' || txt[i] == '\n' || txt[i] == '\r' || txt[i] == '\t'))
            i++;
    }

    void esperar(char c) {
        espacios();
        if (i >= txt.size() || txt[i] != c) error(string("se esperaba '") + c + "'");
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
            string clave = cadena();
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

    string cadena() {
        if (i >= txt.size() || txt[i] != '"') error("se esperaba una cadena");
        i++;
        string r;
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
        v.numero = strtod(txt.substr(inicio, i - inicio).c_str(), nullptr);
        return v;
    }
};

} // namespace

namespace Json {

JsonValor parsear(const string& texto) { return Parser(texto).documento(); }

JsonValor leerArchivo(const string& ruta) {
    ifstream archivo(ruta);
    if (!archivo) throw runtime_error("No se pudo abrir " + ruta);
    stringstream buffer;
    buffer << archivo.rdbuf();
    return parsear(buffer.str());
}

} // namespace Json
