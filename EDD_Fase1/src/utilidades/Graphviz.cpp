#include "Graphviz.h"

#include <cstdlib>
#include <fstream>

namespace Graphviz {

std::string escaparHtml(const std::string& texto) {
    std::string r;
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

bool guardarDot(const std::string& contenido, const std::string& rutaDot) {
    std::ofstream archivo(rutaDot);
    if (!archivo) return false;
    archivo << contenido;
    return true;
}

bool renderizar(const std::string& rutaDot, const std::string& rutaSalida,
                const std::string& motor, const std::string& formato) {
    std::string comando = motor + " -T" + formato + " \"" + rutaDot +
                          "\" -o \"" + rutaSalida + "\"";
    return std::system(comando.c_str()) == 0;
}

bool exportar(const std::string& contenido, const std::string& rutaBase,
              const std::string& motor) {
    if (!guardarDot(contenido, rutaBase + ".dot")) return false;
    return renderizar(rutaBase + ".dot", rutaBase + ".png", motor, "png");
}

} // namespace Graphviz
