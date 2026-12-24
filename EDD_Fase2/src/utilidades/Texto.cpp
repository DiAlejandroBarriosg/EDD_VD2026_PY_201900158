#include "Texto.h"

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>

using namespace std;

namespace Texto {

string recortar(const string& texto) {
    string blancos = " \t\r\n";
    size_t inicio = texto.find_first_not_of(blancos);
    if (inicio == string::npos) return "";
    size_t fin = texto.find_last_not_of(blancos);
    return texto.substr(inicio, fin - inicio + 1);
}

/**
 * Letra sin tilde que corresponde al segundo byte de una letra acentuada.
 * En UTF-8 las letras acentuadas del español ocupan dos bytes y el primero
 * siempre es 0xC3. Devuelve 0 si no es una letra del español.
 */
static char letraSinTilde(unsigned char segundoByte) {
    if (segundoByte == 0x81 || segundoByte == 0xA1) return 'a'; // Á á
    if (segundoByte == 0x89 || segundoByte == 0xA9) return 'e'; // É é
    if (segundoByte == 0x8D || segundoByte == 0xAD) return 'i'; // Í í
    if (segundoByte == 0x93 || segundoByte == 0xB3) return 'o'; // Ó ó
    if (segundoByte == 0x9A || segundoByte == 0xBA) return 'u'; // Ú ú
    if (segundoByte == 0x9C || segundoByte == 0xBC) return 'u'; // Ü ü
    if (segundoByte == 0x91 || segundoByte == 0xB1) return 'n'; // Ñ ñ
    return 0;
}

string aClave(const string& texto) {
    string limpio = recortar(texto);
    string clave = "";
    size_t i = 0;
    while (i < limpio.size()) {
        unsigned char c = limpio[i];
        bool esEspacio = c == ' ' || c == '\t';
        if (esEspacio) {
            // Varios espacios seguidos cuentan como uno
            if (clave[clave.size() - 1] != ' ') clave += ' ';
        } else if (c >= 'A' && c <= 'Z') {
            clave += (char)(c - 'A' + 'a');
        } else if (c == 0xC3 && i + 1 < limpio.size()) {
            char letra = letraSinTilde(limpio[i + 1]);
            if (letra != 0) {
                clave += letra;
            } else {
                clave += limpio[i];
                clave += limpio[i + 1];
            }
            i++; // La letra acentuada ocupa dos bytes
        } else {
            clave += limpio[i];
        }
        i++;
    }
    return clave;
}

string dinero(double cantidad) {
    ostringstream s;
    s << fixed << setprecision(2) << cantidad;
    return s.str();
}

string distancia(double cantidad) {
    string texto = dinero(cantidad);
    // Se quitan los ceros finales de la parte decimal y el punto si queda solo
    while (texto[texto.size() - 1] == '0') texto.erase(texto.size() - 1);
    if (texto[texto.size() - 1] == '.') texto.erase(texto.size() - 1);
    return texto;
}

bool aNumero(const string& texto, double& numero) {
    string limpio = recortar(texto);
    if (limpio.empty()) return false;
    // Solo dígitos, signo y punto (strtod también aceptaría "inf", "nan" o "0x10")
    for (size_t i = 0; i < limpio.size(); i++) {
        char c = limpio[i];
        bool valido = (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+';
        if (!valido) return false;
    }
    char* fin = nullptr;
    numero = strtod(limpio.c_str(), &fin);
    if (*fin != '\0') return false; // Sobró texto, por ejemplo "12.5.3"
    return isfinite(numero);
}

bool soloDigitos(const string& texto) {
    if (texto.empty()) return false;
    for (size_t i = 0; i < texto.size(); i++) {
        if (texto[i] < '0' || texto[i] > '9') return false;
    }
    return true;
}

} // namespace Texto
