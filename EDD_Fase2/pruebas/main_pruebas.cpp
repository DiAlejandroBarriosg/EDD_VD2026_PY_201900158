/**
 * Programa de consola para probar las estructuras sin interfaz.
 * Uso (desde la carpeta EDD_Fase2):  ./build/pruebas_estructuras
 * Genera los .dot y .png en reportes/.
 */
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include "Sistema.h"
#include "utilidades/Graphviz.h"
#include "utilidades/Texto.h"

using namespace std;

static int fallos = 0;

static void comprobar(bool condicion, const string& descripcion) {
    if (condicion) {
        cout << "  [OK]    " << descripcion << "\n";
    } else {
        cout << "  [FALLO] " << descripcion << "\n";
        fallos++;
    }
}

/** Lienzo mínimo de un píxel para crear obras de prueba. */
static const string LIENZO = R"([{"id_capa":1,"pixeles":[{"fila":0,"columna":0,"color":"#3366CC"}]}])";

/** Crea una obra, la aprueba y la publica. Devuelve su ID. */
static int obraPublicada(Sistema& s, int artista, const string& titulo, double precio, const string& depto) {
    string error;
    Obra* obra = s.importarObra(artista, titulo, LIENZO, error);
    s.evaluarObra(obra->id, true);
    string resultado = s.publicarObra(artista, obra->id, precio, depto);
    if (!resultado.empty()) cout << "  " << resultado << "\n";
    return obra->id;
}

static void probarTablaHash() {
    cout << "== Tabla Hash ==\n";
    TablaHash tabla;
    for (int i = 0; i < 13; i++) {
        tabla.insertar(new Cliente(to_string(1000 + i * 11), "Cliente " + to_string(i), "x"));
    }
    comprobar(tabla.cantidad() == 13 && tabla.cantidadCubos() == 13, "13 clientes en 13 cubos (carga = 1)");
    comprobar(tabla.colisiones() == tabla.cantidad() - tabla.cubosOcupados(), "Conteo de colisiones");

    Cliente* repetido = new Cliente("1000", "Repetido", "x");
    comprobar(!tabla.insertar(repetido), "DPI repetido rechazado");
    delete repetido;

    tabla.insertar(new Cliente("99999", "El numero 14", "x"));
    comprobar(tabla.cantidadCubos() == 29 && tabla.cantidadRehash() == 1, "Con 14 clientes crece a 29 cubos");

    // Muchas claves: después de cada rehash se deben encontrar todas
    for (int i = 0; i < 20000; i++) {
        tabla.insertar(new Cliente(to_string(2000000000 + i * 7), "Masivo", "x"));
    }
    bool todas = true;
    for (int i = 0; i < 20000; i++) {
        if (tabla.buscar(to_string(2000000000 + i * 7)) == nullptr) todas = false;
    }
    comprobar(todas && tabla.cantidad() == 20014, "20 014 clientes: todos se encuentran");
    comprobar(tabla.factorCarga() <= 1 && tabla.cadenaMasLarga() <= 12,
              "Cadena mas larga = " + to_string(tabla.cadenaMasLarga()) + ", carga = " +
                  Texto::dinero(tabla.factorCarga()));
    comprobar(tabla.buscar("555") == nullptr, "DPI inexistente devuelve nullptr");
}

/** Inserta y elimina al azar y revisa las reglas del Árbol B después de cada operación. */
static void probarArbolB() {
    cout << "== Arbol B (orden 5) ==\n";
    ArbolB chico;
    double precios[] = {25, 30, 18, 20, 23};
    for (int i = 0; i < 5; i++) chico.insertar(new Publicacion(i + 1, "Obra", precios[i], "Guatemala", nullptr));
    comprobar(chico.niveles() == "Nivel 0: [23.00]\nNivel 1: [18.00 | 20.00] [25.00 | 30.00]\n",
              "La quinta clave divide la raiz y sube la del medio");

    const int TOTAL = 3000;
    double* precio = new double[TOTAL];
    bool* adentro = new bool[TOTAL];
    ArbolB arbol;
    srand(2026);
    bool valido = true;
    int esperadas = 0;
    for (int i = 0; i < TOTAL; i++) {
        precio[i] = rand() % 500 + 1; // Pocos precios distintos: muchos repetidos
        adentro[i] = true;
        arbol.insertar(new Publicacion(i, "Obra", precio[i], "Guatemala", nullptr));
        esperadas++;
        if (!arbol.validar().empty()) valido = false;
    }
    comprobar(valido && arbol.cantidadClaves() == TOTAL, "3000 inserciones: siempre valido");
    comprobar(arbol.altura() <= 7, "Altura = " + to_string(arbol.altura()));

    // Rango contra un conteo directo sobre el arreglo
    ListaPublicaciones resultado;
    int visitados = arbol.buscarRango(100, 120, resultado);
    int directas = 0;
    for (int i = 0; i < TOTAL; i++) {
        if (precio[i] >= 100 && precio[i] <= 120) directas++;
    }
    bool ordenado = true;
    for (NodoPublicacion* n = resultado.primero; n->siguiente != nullptr; n = n->siguiente) {
        if (n->publicacion->precio > n->siguiente->publicacion->precio) ordenado = false;
    }
    comprobar(resultado.cantidad == directas && ordenado, "Rango [100, 120]: " + to_string(directas) + " obras en orden");
    comprobar(visitados < arbol.cantidadNodos() / 5,
              "El rango visita " + to_string(visitados) + " de " + to_string(arbol.cantidadNodos()) + " nodos");

    valido = true;
    for (int k = 0; k < 6000; k++) {
        int i = rand() % TOTAL;
        Publicacion* p = arbol.extraer(precio[i], i);
        if ((p != nullptr) != adentro[i]) valido = false;
        if (p != nullptr) esperadas--;
        delete p;
        adentro[i] = false;
        if (!arbol.validar().empty() || arbol.cantidadClaves() != esperadas) valido = false;
    }
    comprobar(valido, "6000 eliminaciones al azar: siempre valido (quedan " + to_string(esperadas) + ")");

    bool seEncuentran = true;
    for (int i = 0; i < TOTAL; i++) {
        if ((arbol.buscar(precio[i], i) != nullptr) != adentro[i]) seEncuentran = false;
    }
    comprobar(seEncuentran, "Solo se encuentran las que no se eliminaron");

    for (int i = 0; i < TOTAL; i++) delete arbol.extraer(precio[i], i);
    comprobar(arbol.cantidadClaves() == 0 && arbol.altura() == 0, "Se puede vaciar por completo");
    delete[] precio;
    delete[] adentro;
}

/** Compara Dijkstra con Floyd-Warshall en grafos al azar. */
static void probarGrafo() {
    cout << "== Grafo y Dijkstra ==\n";
    Grafo g;
    g.agregarRuta("Guatemala", "Petén", 500);
    g.agregarRuta("Guatemala", "Sololá", 125);
    g.agregarRuta("Sololá", "Petén", 300);
    Ruta* ruta = g.calcularRuta("GUATEMALA", "peten");
    comprobar(ruta != nullptr && ruta->distanciaTotal == 425 && ruta->texto() == "Guatemala -> Sololá -> Petén",
              "Ruta mas corta con escala: 425 km (sin importar tildes ni mayusculas)");
    delete ruta;
    comprobar(g.calcularRuta("Petén", "Guatemala") == nullptr, "Es dirigido: de regreso no hay ruta");
    comprobar(!g.agregarRuta("Guatemala", "Peten", 400) && g.cantidadAristas() == 3,
              "Ruta repetida actualiza la distancia");
    ruta = g.calcularRuta("Guatemala", "Petén");
    comprobar(ruta->distanciaTotal == 400, "Ahora conviene la ruta directa: 400 km");
    delete ruta;
    ruta = g.calcularRuta("Petén", "Petén");
    comprobar(ruta != nullptr && ruta->distanciaTotal == 0, "Mismo departamento: 0 km");
    delete ruta;

    const int V = 12;
    bool iguales = true;
    srand(7);
    for (int intento = 0; intento < 200; intento++) {
        Grafo azar;
        double d[V][V];
        for (int i = 0; i < V; i++) {
            for (int j = 0; j < V; j++) {
                d[i][j] = 1e9;
                if (i == j) d[i][j] = 0;
            }
        }
        for (int k = 0; k < 25; k++) {
            int i = rand() % V;
            int j = rand() % V;
            if (i == j) continue;
            d[i][j] = rand() % 100 + 1;
            azar.agregarRuta("D" + to_string(i), "D" + to_string(j), d[i][j]);
        }
        for (int k = 0; k < V; k++) {
            for (int i = 0; i < V; i++) {
                for (int j = 0; j < V; j++) {
                    if (d[i][k] + d[k][j] < d[i][j]) d[i][j] = d[i][k] + d[k][j];
                }
            }
        }
        for (int i = 0; i < V; i++) {
            for (int j = 0; j < V; j++) {
                bool existen = azar.buscar("D" + to_string(i)) != nullptr && azar.buscar("D" + to_string(j)) != nullptr;
                Ruta* r = azar.calcularRuta("D" + to_string(i), "D" + to_string(j));
                bool hayRuta = existen && d[i][j] < 1e9;
                if ((r != nullptr) != hayRuta) iguales = false;
                if (r != nullptr && r->distanciaTotal != d[i][j]) iguales = false;
                delete r;
            }
        }
    }
    comprobar(iguales, "200 grafos al azar: mismas distancias que Floyd-Warshall");
}

int main() {
    filesystem::create_directories("reportes"); // En un clon nuevo la carpeta puede no existir
    probarTablaHash();
    probarArbolB();
    probarGrafo();

    Sistema s;
    string errores;
    cout << "== Cargas masivas ==\n";
    comprobar(s.cargarUsuariosJson("datos/usuarios.json", errores) == 7, "7 artistas en el BST");
    comprobar(s.cargarClientesJson("datos/clientes.json", errores) == 12 && errores.empty(), "12 clientes en la Tabla Hash");
    comprobar(s.cargarRutasArchivo("datos/rutas.txt", errores) == 20 && errores.empty(), "20 rutas en el grafo");
    comprobar(s.redVial().cantidadDepartamentos() == 11, "11 departamentos");

    Sistema conErrores;
    comprobar(conErrores.cargarClientesJson("pruebas/clientes_con_errores.json", errores) == 2, "Clientes con errores: 2 validos");
    cout << errores;
    comprobar(conErrores.cargarRutasArchivo("pruebas/rutas_con_errores.txt", errores) == 2, "Rutas con errores: 2 validas");
    cout << errores;
    comprobar(conErrores.redVial().cantidadDepartamentos() == 3, "Las lineas con error no crean departamentos");
    comprobar(conErrores.cargarClientesTexto(R"([{"dpi":"77","nombre":"Jos\u00e9","password":"x"}])", errores) == 1 &&
                  conErrores.clientes().buscar("77")->nombre == "José", "Tildes escritas como \\u00e9");

    int conEmoji = conErrores.cargarClientesTexto(R"([{"dpi":"78","nombre":"Ana \ud83c\udfa8","password":"x"}])", errores);
    comprobar(conEmoji == 1 && conErrores.clientes().buscar("78")->nombre == "Ana 🎨", "Emoji escrito como \\ud83c\\udfa8");
    int anidado = conErrores.cargarClientesTexto(string(300000, '['), errores);
    comprobar(anidado == 0 && !errores.empty(), "JSON con 300 000 corchetes: " + errores);

    cout << "== Sesion ==\n";
    Usuario* u = nullptr;
    Cliente* c = nullptr;
    string err;
    comprobar(s.iniciarSesion("pixeladmin@pixelart.org", "VD2026", u, c, err) == Sistema::Rol::Administrador, "Administrador");
    comprobar(s.iniciarSesion("jens@example.com", "12345", u, c, err) == Sistema::Rol::Artista && u->id == 100, "Artista por correo (BST)");
    comprobar(s.iniciarSesion("3012458790101", "ale2026", u, c, err) == Sistema::Rol::Cliente && c != nullptr, "Cliente por DPI (Tabla Hash)");
    comprobar(s.iniciarSesion("3012458790101", "mala", u, c, err) == Sistema::Rol::Ninguno, "Contrasena incorrecta");
    s.cambiarEstadoCliente("3012458790101", EstadoCuenta::Bloqueada);
    bool impedido = s.iniciarSesion("3012458790101", "ale2026", u, c, err) == Sistema::Rol::Ninguno && c == nullptr;
    comprobar(impedido, "Cuenta bloqueada: " + err);
    s.cambiarEstadoCliente("3012458790101", EstadoCuenta::Activa);
    comprobar(s.iniciarSesion("3012458790101", "ale2026", u, c, err) == Sistema::Rol::Cliente, "Cuenta activada de nuevo");

    cout << "== Publicar en el Marketplace ==\n";
    Obra* pendiente = s.importarObra(100, "Sin revisar", LIENZO, err);
    comprobar(!s.publicarObra(100, pendiente->id, 10, "Guatemala").empty(), "Una obra pendiente no se publica");
    Obra* rechazada = s.importarObra(100, "Rechazada", LIENZO, err);
    s.evaluarObra(rechazada->id, false);
    comprobar(!s.publicarObra(100, rechazada->id, 10, "Guatemala").empty(), "Una obra rechazada no se publica");
    comprobar(!s.evaluarObra(rechazada->id, true).empty(), "El rechazo es definitivo");
    Obra* aceptada = s.importarObra(100, "Aceptada", LIENZO, err);
    s.evaluarObra(aceptada->id, true);
    comprobar(!s.publicarObra(100, aceptada->id, 0, "Guatemala").empty(), "Precio 0 rechazado");
    comprobar(!s.publicarObra(100, aceptada->id, 10, "Belice").empty(), "Departamento fuera de las rutas rechazado");
    comprobar(!s.publicarObra(150, aceptada->id, 10, "Guatemala").empty(), "Un artista no publica obras de otro");
    comprobar(s.publicarObra(100, aceptada->id, 27.5, "guatemala").empty(), "Publicacion correcta");
    comprobar(!s.publicarObra(100, aceptada->id, 10, "Guatemala").empty(), "No se publica dos veces");

    string titulos[] = {"Retro Cityscape", "Circuit Dreams", "Concept Art", "Abstract Flow", "Underwater",
                        "Steampunk Clock", "Cyberpunk Alley", "Dinosaur", "Avatar", "Fractals",
                        "Alien", "Fairy Forest", "Epic Battlefield", "Pixel Cat", "Volcan de Agua", "Tikal"};
    double montos[] = {25, 30, 18, 20, 23, 25, 28, 15, 22.5, 12, 17.5, 24, 26, 9.99, 45, 60};
    int artistas[] = {100, 50, 150, 25};
    string origenes[] = {"Guatemala", "Escuintla", "Huehuetenango", "Petén"};
    int ids[16];
    for (int i = 0; i < 16; i++) ids[i] = obraPublicada(s, artistas[i % 4], titulos[i], montos[i], origenes[i % 4]);
    comprobar(s.catalogo().cantidadClaves() == 17 && s.catalogo().validar().empty(), "17 obras en el Arbol B");
    cout << s.catalogo().niveles();
    comprobar(Graphviz::exportar(s.catalogo().generarDot(), "reportes/arbol_b"), "reportes/arbol_b.png");

    cout << "== Comprar ==\n";
    Compra* compra = s.comprarObra("3012458790101", ids[0], "Huehuetenango", err);
    comprobar(compra == nullptr && s.catalogo().cantidadClaves() == 17, err);
    compra = s.comprarObra("3012458790101", ids[0], "Belice", err);
    comprobar(compra == nullptr, err);
    compra = s.comprarObra("3012458790101", ids[0], "peten", err);
    comprobar(compra != nullptr && compra->ruta->distanciaTotal == 425, "Compra enviada por " + compra->ruta->texto());
    comprobar(s.catalogo().cantidadClaves() == 16 && s.catalogo().validar().empty(), "La obra sale del Arbol B");
    comprobar(s.carteras().buscarObra(ids[0])->estado == EstadoObra::Vendido, "La obra queda como Vendido en la cartera");
    comprobar(s.bitacora().buscar(ids[0])->ultimoEstado->texto == "vendida: de Jens Pablo a Alejandra González",
              "AVL: " + s.bitacora().buscar(ids[0])->ultimoEstado->texto);
    Compra* segunda = s.comprarObra("2987456120101", ids[0], "Petén", err);
    comprobar(segunda == nullptr, "No se vende dos veces: " + err);
    comprobar(Graphviz::exportar(s.redVial().generarDot(compra->ruta), "reportes/ruta_optima"), "reportes/ruta_optima.png");

    cout << "== Administrador elimina ==\n";
    comprobar(s.eliminarPublicacion(ids[1]).empty() && s.catalogo().cantidadClaves() == 15, "Publicacion eliminada");
    comprobar(s.bitacora().buscar(ids[1])->ultimoEstado->texto == "El admin ha eliminado la obra", "AVL actualizado");
    comprobar(!s.publicarObra(50, ids[1], 5, "Guatemala").empty(), "La obra eliminada no se vuelve a publicar");
    s.editarPerfil(150, "Pedro R.", "pedro.nuevo@example.com", "");
    comprobar(s.carteras().buscarObra(ids[2])->publicacion->artista->nombre == "Pedro R.",
              "El nombre nuevo del artista se ve en el catalogo");
    comprobar(!s.editarPerfil(150, "Pedro", "jens@example.com", "").empty(), "Perfil: correo de otro artista rechazado");
    int antes = s.catalogo().cantidadClaves();
    s.eliminarUsuario(150);
    comprobar(s.catalogo().cantidadClaves() == antes - 4 && s.catalogo().validar().empty(),
              "Al eliminar un artista sus 4 publicaciones salen del Arbol B");

    cout << "== Reportes ==\n";
    s.cambiarEstadoCliente("1745896320301", EstadoCuenta::Bloqueada);
    comprobar(Graphviz::exportar(s.clientes().generarDot(), "reportes/tabla_hash"), "reportes/tabla_hash.png");
    comprobar(Graphviz::exportar(s.redVial().generarDot(nullptr), "reportes/grafo"), "reportes/grafo.png");
    comprobar(Graphviz::exportar(s.redVial().generarDotAdyacencia(), "reportes/lista_adyacencia"), "reportes/lista_adyacencia.png");
    comprobar(Graphviz::exportar(s.bitacora().generarDot(), "reportes/avl"), "reportes/avl.png");
    comprobar(Graphviz::exportar(s.usuarios().generarDot(), "reportes/bst"), "reportes/bst.png");
    comprobar(Graphviz::exportar(s.carteras().generarDot(), "reportes/lista_de_listas"), "reportes/lista_de_listas.png");
    Obra* corazon = s.crearObra(100, "Corazon");
    s.cargarLienzoJson(corazon, "datos/lienzos/corazon.json");
    comprobar(Graphviz::exportar(corazon->lienzo->generarDot(corazon->titulo), "reportes/matriz"), "reportes/matriz.png");

    if (fallos == 0) {
        cout << "\nTodas las pruebas pasaron.\n";
        return 0;
    }
    cout << "\nHubo fallos: " << fallos << "\n";
    return 1;
}
