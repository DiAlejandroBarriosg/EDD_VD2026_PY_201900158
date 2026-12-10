#ifndef JSON_H
#define JSON_H

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

/**
 * Lector JSON mínimo, solo para la carga masiva. No forma parte de las
 * estructuras evaluadas, por eso usa std::vector internamente.
 * Soporta objetos, arreglos, cadenas, números, true/false/null.
 */
class JsonValor {
public:
    enum class Tipo { Nulo, Booleano, Numero, Cadena, Arreglo, Objeto };

    Tipo tipo = Tipo::Nulo;
    bool booleano = false;
    double numero = 0;
    std::string cadena;
    std::vector<JsonValor> elementos;                        // Arreglo
    std::vector<std::pair<std::string, JsonValor>> campos;   // Objeto

    bool esArreglo() const { return tipo == Tipo::Arreglo; }
    bool esObjeto() const { return tipo == Tipo::Objeto; }
    bool esBooleano() const { return tipo == Tipo::Booleano; }

    /** Devuelve el campo o nullptr si no existe. */
    const JsonValor* campo(const std::string& nombre) const;

    /** Lectura de campos con error descriptivo si falta o tiene otro tipo. */
    int enteroDe(const std::string& nombre) const;
    std::string cadenaDe(const std::string& nombre) const;
};

namespace Json {
/** Parsea el texto. Lanza std::runtime_error con la posición del error. */
JsonValor parsear(const std::string& texto);
/** Lee y parsea un archivo. */
JsonValor leerArchivo(const std::string& ruta);
}

#endif
