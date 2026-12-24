#ifndef GRAPHVIZ_H
#define GRAPHVIZ_H

#include <string>

using namespace std;

/** Funciones auxiliares para escribir archivos DOT y renderizarlos. */
namespace Graphviz {

/** Escapa texto para usarlo dentro de una etiqueta HTML-like de Graphviz. */
string escaparHtml(const string& texto);

/**
 * Escapa texto para una etiqueta normal entre comillas (label="..."):
 * la comilla se escribe \" y la barra invertida \\, para que el DOT no se rompa.
 */
string escaparTexto(const string& texto);

/** Escribe el contenido DOT en la ruta indicada. Devuelve true si pudo. */
bool guardarDot(const string& contenido, const string& rutaDot);

/**
 * Ejecuta el comando de Graphviz (dot) para generar una imagen.
 * motor: "dot". formato: "png", "svg", "pdf".
 */
bool renderizar(const string& rutaDot, const string& rutaSalida,
                const string& motor = "dot",
                const string& formato = "png");

/** Guarda el DOT y lo renderiza en un solo paso. */
bool exportar(const string& contenido, const string& rutaBase,
              const string& motor = "dot");

} // namespace Graphviz

#endif
