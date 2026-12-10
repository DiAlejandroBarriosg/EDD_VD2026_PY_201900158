#ifndef GRAPHVIZ_H
#define GRAPHVIZ_H

#include <string>

/** Funciones auxiliares para escribir archivos DOT y renderizarlos. */
namespace Graphviz {

/** Escapa texto para usarlo dentro de una etiqueta HTML-like de Graphviz. */
std::string escaparHtml(const std::string& texto);

/** Escribe el contenido DOT en la ruta indicada. Devuelve true si pudo. */
bool guardarDot(const std::string& contenido, const std::string& rutaDot);

/**
 * Ejecuta el comando de Graphviz (dot o neato) para generar una imagen.
 * motor: "dot", "neato" o "neato -n2" (posiciones fijas). formato: "png", "svg", "pdf".
 */
bool renderizar(const std::string& rutaDot, const std::string& rutaSalida,
                const std::string& motor = "dot",
                const std::string& formato = "png");

/** Guarda el DOT y lo renderiza en un solo paso. */
bool exportar(const std::string& contenido, const std::string& rutaBase,
              const std::string& motor = "dot");

} // namespace Graphviz

#endif
