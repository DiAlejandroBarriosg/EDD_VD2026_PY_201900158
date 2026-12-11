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
            default:  r += c;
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
