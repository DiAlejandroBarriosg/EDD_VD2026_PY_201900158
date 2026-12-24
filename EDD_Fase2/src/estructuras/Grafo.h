#ifndef GRAFO_H
#define GRAFO_H

#include <string>

using namespace std;

class NodoDepartamento;

/** Arista dirigida: una carretera que sale de un departamento hacia "destino". */
class NodoArista {
public:
    NodoDepartamento* destino;
    double distancia; // Siempre mayor que 0
    NodoArista* siguiente;

    NodoArista(NodoDepartamento* destino, double distancia)
        : destino(destino), distancia(distancia), siguiente(nullptr) {}
};

/** Vértice del grafo: un departamento con su lista de adyacencia. */
class NodoDepartamento {
public:
    string nombre; // Como venía en el archivo: "Petén"
    string clave;  // Para comparar: "peten"
    NodoArista* primeraArista;
    NodoDepartamento* siguiente;

    // Datos de trabajo de Dijkstra (se reinician en cada cálculo)
    double distanciaMinima;
    bool visitado;
    NodoDepartamento* previo;

    NodoDepartamento(const string& nombre, const string& clave)
        : nombre(nombre), clave(clave), primeraArista(nullptr), siguiente(nullptr),
          distanciaMinima(0), visitado(false), previo(nullptr) {}
};

/** Una parada de la ruta con los kilómetros recorridos hasta ahí. */
class NodoParada {
public:
    string departamento;
    double acumulado;
    NodoParada* siguiente;

    NodoParada(const string& departamento, double acumulado)
        : departamento(departamento), acumulado(acumulado), siguiente(nullptr) {}
};

/** Resultado de Dijkstra: lista enlazada de paradas desde el origen hasta el destino. */
class Ruta {
public:
    NodoParada* primera;
    double distanciaTotal;

    Ruta() : primera(nullptr), distanciaTotal(0) {}
    ~Ruta();

    Ruta(const Ruta&) = delete;
    Ruta& operator=(const Ruta&) = delete;

    /** Dijkstra arma el camino del destino al origen, por eso se agrega al inicio. */
    void agregarAlInicio(const string& departamento, double acumulado);

    /** "Guatemala -> Sololá -> Petén". */
    string texto() const;

    /** true si la ruta pasa directamente de un departamento al otro. */
    bool contieneTramo(const string& origen, const string& destino) const;
    bool contieneParada(const string& departamento) const;
};

/**
 * Grafo dirigido ponderado de departamentos con lista de adyacencia:
 * una lista enlazada de vértices, cada uno con su lista enlazada de aristas.
 */
class Grafo {
public:
    Grafo();
    ~Grafo();

    Grafo(const Grafo&) = delete;
    Grafo& operator=(const Grafo&) = delete;

    /**
     * Agrega la arista origen -> destino. Crea los departamentos que no existan.
     * Si la arista ya existe actualiza su distancia y devuelve false.
     */
    bool agregarRuta(const string& origen, const string& destino, double distancia);

    /** Busca sin importar mayúsculas ni tildes. nullptr si no existe. */
    NodoDepartamento* buscar(const string& nombre) const;

    /**
     * Algoritmo de Dijkstra. Devuelve la ruta más corta (quien llama la libera)
     * o nullptr si no hay camino o algún departamento no existe.
     */
    Ruta* calcularRuta(const string& origen, const string& destino);

    NodoDepartamento* primero() const { return primerDepartamento; }
    int cantidadDepartamentos() const { return totalDepartamentos; }
    int cantidadAristas() const { return totalAristas; }

    /** Reporte del grafo. Si se da una ruta, sus nodos y flechas salen resaltados. */
    string generarDot(const Ruta* ruta) const;
    /** Reporte de la lista de adyacencia: cada vértice con sus aristas enlazadas. */
    string generarDotAdyacencia() const;

private:
    NodoDepartamento* primerDepartamento;
    NodoDepartamento* ultimoDepartamento;
    int totalDepartamentos;
    int totalAristas;

    NodoDepartamento* buscarOCrear(const string& nombre);
    /** Vértice no visitado con la menor distancia. nullptr si ya no queda ninguno alcanzable. */
    NodoDepartamento* masCercanoSinVisitar() const;
};

#endif
