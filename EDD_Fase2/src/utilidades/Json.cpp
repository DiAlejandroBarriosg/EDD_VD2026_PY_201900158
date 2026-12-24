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
    // Debe caber en un int (evita valores sin sentido con números enormes)
    if (v->numero < -2147483648.0 || v->numero > 2147483647.0)
        throw runtime_error("El campo \"" + nombre + "\" esta fuera de rango");
    int entero = static_cast<int>(v->numero);
    if (entero != v->numero) // Por ejemplo 12.5
        throw runtime_error("El campo \"" + nombre + "\" debe ser un numero entero");
    return entero;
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
    explicit Parser(const string& t) : txt(t), i(0), profundidad(0) {}

    JsonValor documento() {
        JsonValor v = valor();
        espacios();
        if (i != txt.size()) error("contenido extra al final");
        return v;
    }

private:
    const string& txt;
    size_t i;
    int profundidad; // Objetos y arreglos abiertos en este momento

    // El parser es recursivo: sin límite, un archivo con miles de "[" agotaría la pila
    static const int PROFUNDIDAD_MAXIMA = 100;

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
        if (c == '{' || c == '[') {
            profundidad++;
            if (profundidad > PROFUNDIDAD_MAXIMA) error("demasiados niveles anidados");
            JsonValor v;
            if (c == '{') v = objeto();
            else v = arreglo();
            profundidad--;
            return v;
        }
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

    /** Lee los 4 dígitos hexadecimales de \uXXXX. */
    int cuatroHexadecimales() {
        if (i + 4 > txt.size()) error("\\u incompleto");
        int codigo = 0;
        for (int k = 0; k < 4; k++) {
            char c = txt[i];
            int digito = 0;
            if (c >= '0' && c <= '9') digito = c - '0';
            else if (c >= 'a' && c <= 'f') digito = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') digito = c - 'A' + 10;
            else error("\\u con digitos invalidos");
            codigo = codigo * 16 + digito;
            i++;
        }
        return codigo;
    }

    /** Devuelve en UTF-8 la letra escrita como \uXXXX. */
    string unicode() {
        int codigo = cuatroHexadecimales();

        // Los emojis vienen en dos partes: D800-DBFF seguida de DC00-DFFF
        if (codigo >= 0xD800 && codigo <= 0xDFFF) {
            bool haySegunda = codigo <= 0xDBFF && txt.compare(i, 2, "\\u") == 0;
            if (!haySegunda) return "?"; // Media letra: no se puede representar
            i += 2;
            int segunda = cuatroHexadecimales();
            if (segunda < 0xDC00 || segunda > 0xDFFF) return "?";
            codigo = 0x10000 + (codigo - 0xD800) * 1024 + (segunda - 0xDC00);
        }

        string r;
        if (codigo < 0x80) {            // Un byte
            r += (char)codigo;
        } else if (codigo < 0x800) {    // Dos bytes: letras con tilde, ñ
            r += (char)(0xC0 + codigo / 64);
            r += (char)(0x80 + codigo % 64);
        } else if (codigo >= 0x10000) { // Cuatro bytes: emojis
            r += (char)(0xF0 + codigo / 262144);
            r += (char)(0x80 + (codigo / 4096) % 64);
            r += (char)(0x80 + (codigo / 64) % 64);
            r += (char)(0x80 + codigo % 64);
        } else {                        // Tres bytes
            r += (char)(0xE0 + codigo / 4096);
            r += (char)(0x80 + (codigo / 64) % 64);
            r += (char)(0x80 + codigo % 64);
        }
        return r;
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
                    case 'u': r += unicode(); break; // Por ejemplo \u00e9 = é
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
