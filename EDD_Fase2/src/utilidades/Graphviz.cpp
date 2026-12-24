#include "Graphviz.h"

#include <cstdlib>
#include <fstream>

using namespace std;

namespace Graphviz {

string escaparHtml(const string& texto) {
    string r;
    for (char c : texto) {
        switch (c) {
            case '&': r += "&amp;"; break;
            case '<': r += "&lt;"; break;
            case '>': r += "&gt;"; break;
            case '"': r += "&quot;"; break;
            default:
                // Los caracteres de control no son válidos en una etiqueta HTML
                if (c >= 0 && c < 32) r += ' ';
                else r += c;
        }
    }
    return r;
}

string escaparTexto(const string& texto) {
    string r;
    for (char c : texto) {
        if (c == '"') {
            r += "\\\"";
        } else if (c == '\\') {
            r += "\\\\";
        } else {
            r += c;
        }
    }
    return r;
}

bool guardarDot(const string& contenido, const string& rutaDot) {
    ofstream archivo(rutaDot);
    if (!archivo) return false;
    archivo << contenido;
    return true;
}

bool renderizar(const string& rutaDot, const string& rutaSalida,
                const string& motor, const string& formato) {
    string comando = motor + " -T" + formato + " \"" + rutaDot +
                          "\" -o \"" + rutaSalida + "\"";
    return system(comando.c_str()) == 0;
}

bool exportar(const string& contenido, const string& rutaBase,
              const string& motor) {
    if (!guardarDot(contenido, rutaBase + ".dot")) return false;
    return renderizar(rutaBase + ".dot", rutaBase + ".png", motor, "png");
}

} // namespace Graphviz
