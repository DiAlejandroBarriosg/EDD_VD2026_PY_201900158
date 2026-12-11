#ifndef JSON_H
#define JSON_H

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

/**
 * Lector JSON mínimo, solo para la carga masiva. No forma parte de las
 * estructuras evaluadas, por eso usa vector internamente.
 * Soporta objetos, arreglos, cadenas, números, true/false/null.
 */
class JsonValor {
public:
    enum class Tipo { Nulo, Booleano, Numero, Cadena, Arreglo, Objeto };

    Tipo tipo = Tipo::Nulo;
    bool booleano = false;
    double numero = 0;
    string cadena;
    vector<JsonValor> elementos;                        // Arreglo
    vector<pair<string, JsonValor>> campos;   // Objeto

    bool esArreglo() const { return tipo == Tipo::Arreglo; }
    bool esObjeto() const { return tipo == Tipo::Objeto; }
    bool esBooleano() const { return tipo == Tipo::Booleano; }

    /** Devuelve el campo o nullptr si no existe. */
    const JsonValor* campo(const string& nombre) const;

    /** Lectura de campos con error descriptivo si falta o tiene otro tipo. */
    int enteroDe(const string& nombre) const;
    string cadenaDe(const string& nombre) const;
};

namespace Json {
/** Parsea el texto. Lanza runtime_error con la posición del error. */
JsonValor parsear(const string& texto);
/** Lee y parsea un archivo. */
JsonValor leerArchivo(const string& ruta);
}

#endif
