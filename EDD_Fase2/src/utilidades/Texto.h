#ifndef TEXTO_H
#define TEXTO_H

#include <string>

using namespace std;

/** Funciones para limpiar y dar formato a textos. */
namespace Texto {

/** Quita espacios, tabuladores y saltos de línea al inicio y al final. */
string recortar(const string& texto);

/**
 * Convierte un nombre en una clave para comparar: minúsculas, sin tildes y
 * con un solo espacio entre palabras. "Petén", "PETÉN" y "peten" -> "peten".
 */
string aClave(const string& texto);

/** Precio con dos decimales: 25 -> "25.00". */
string dinero(double cantidad);

/** Distancia sin ceros de más: 200 -> "200", 12.50 -> "12.5". */
string distancia(double cantidad);

/** Convierte todo el texto a número. Devuelve false si sobra o falta algo ("12x", ""). */
bool aNumero(const string& texto, double& numero);

/** true si el texto no está vacío y solo tiene dígitos. */
bool soloDigitos(const string& texto);

} // namespace Texto

#endif
