/**
 * Programa de consola para probar las cuatro estructuras sin GUI.
 * Uso (desde la carpeta EDD_Fase1):  ./build/pruebas_estructuras
 * Genera los .dot y .png en reportes/.
 */
#include <filesystem>
#include <iostream>
#include <string>

#include "Sistema.h"
#include "utilidades/Graphviz.h"

static int fallos = 0;

static void comprobar(bool condicion, const std::string& descripcion) {
    if (condicion) {
        std::cout << "  [OK]    " << descripcion << "\n";
    } else {
        std::cout << "  [FALLO] " << descripcion << "\n";
        fallos++;
    }
}

int main() {
    std::filesystem::create_directories("reportes"); // En un clon nuevo la carpeta puede no existir
    Sistema sistema;
    std::string errores;

    std::cout << "== BST: carga masiva ==\n";
    int n = sistema.cargarUsuariosJson("datos/usuarios.json", errores);
    comprobar(n == 7, "Se insertan 7 usuarios validos (" + std::to_string(n) + ")");
    std::cout << "  Rechazados:\n" << errores;
    comprobar(sistema.registrarArtista(0, "Alejandra Gonzalez", "ale@example.com", "pw").empty(),
              "Registro autonomo con ID automatico");
    comprobar(sistema.usuarios().buscar(176) != nullptr, "ID automatico = 176");
    comprobar(!sistema.registrarArtista(0, "X", "ana@example.com", "pw").empty(),
              "Correo duplicado rechazado");
    std::string errNeg;
    comprobar(sistema.cargarUsuariosTexto(
                  R"([{"id":-5,"nombre":"Neg","correo":"neg@example.com","contrasena":"x"}])", errNeg) == 0,
              "Carga masiva rechaza ID negativo");

    std::cout << "  Inorden:   " << sistema.usuarios().inorden() << "\n";
    std::cout << "  Preorden:  " << sistema.usuarios().preorden() << "\n";
    std::cout << "  Postorden: " << sistema.usuarios().postorden() << "\n";

    std::cout << "== Sesion ==\n";
    Usuario* u = nullptr;
    std::string err;
    comprobar(sistema.iniciarSesion("pixeladmin@pixelart.org", "VD2026", u, err) ==
                  Sistema::Rol::Administrador, "Login administrador");
    comprobar(sistema.iniciarSesion("jens@example.com", "12345", u, err) == Sistema::Rol::Artista &&
                  u && u->id == 100, "Login artista");
    bool rechazado = sistema.iniciarSesion("jens@example.com", "mala", u, err) == Sistema::Rol::Ninguno;
    comprobar(rechazado, "Contrasena incorrecta rechazada: " + err);

    std::cout << "== Lista de listas + Matriz dispersa ==\n";
    Obra* corazon = sistema.crearObra(100, "Corazon");
    comprobar(sistema.cargarLienzoJson(corazon, "datos/lienzo_corazon.json").empty(),
              "Carga de lienzo por capas");
    comprobar(corazon->lienzo->obtener(1, 2)->color == "#FFFFFF",
              "La capa 3 sobrescribe a la capa 2 en (1,2)");
    comprobar(corazon->lienzo->obtener(0, 0) == nullptr, "Celda vacia no ocupa memoria");
    int antes = corazon->lienzo->cantidadPixeles();
    comprobar(corazon->lienzo->eliminar(8, 5) && corazon->lienzo->cantidadPixeles() == antes - 1,
              "Eliminar pixel (8,5)");
    comprobar(corazon->lienzo->maxFila() == 7, "Se elimina la cabecera de fila vacia");
    corazon->lienzo->insertar(8, 5, "#000000");
    sistema.exportarLienzoJson(corazon, "datos/exportado_corazon.json");

    // Validaciones del lienzo: si el archivo tiene un error, la obra no entra a la cartera
    std::string errLienzo;
    bool fallo = !sistema.importarObra(
        100, "X", R"([{"id_capa":1,"pixeles":[{"fila":0,"columna":0,"color":"rojo"}]}])", errLienzo);
    comprobar(fallo, "Color invalido rechazado: " + errLienzo);
    fallo = !sistema.importarObra(
        100, "X", R"([{"id_capa":1,"pixeles":[{"fila":300,"columna":0,"color":"#000000"}]}])", errLienzo);
    comprobar(fallo, "Coordenada fuera del lienzo rechazada: " + errLienzo);
    fallo = !sistema.importarObra(100, "X", "[]", errLienzo);
    comprobar(fallo, "Lienzo sin pixeles rechazado: " + errLienzo);
    comprobar(sistema.usuarios().buscar(100)->cantidadObras() == 1, "Los lienzos con error no se agregan");

    // Producción variada para ver los tres colores del semáforo
    const char* titulos[] = {"Mario Bros", "Brawl Stars", "Resident 4", "Guernica",
                             "Mona Lisa", "El Grito", "La Noche Estrellada"};
    for (int i = 0; i < 6; i++) sistema.crearObra(150, titulos[i]);       // 6 -> verde
    for (int i = 0; i < 4; i++) sistema.crearObra(75, titulos[i]);        // 4 -> azul
    sistema.crearObra(25, "Pixel Gato");                                  // 1 -> amarillo
    sistema.crearObra(176, "Paisaje");
    comprobar(sistema.usuarios().buscar(150)->cantidadObras() == 6, "Pedro tiene 6 obras");
    comprobar(sistema.carteras().cantidadArtistas() == 8, "8 artistas en la cabecera circular");
    NodoArtista* primero = sistema.carteras().primero();
    comprobar(primero->anterior->siguiente == primero, "La cabecera es circular");

    std::cout << "== AVL: bitacora ==\n";
    // Se evalúan en orden ascendente para forzar rotaciones
    for (int id = 1; id <= 12; id++) sistema.evaluarObra(id, id % 4 != 0);
    comprobar(sistema.bitacora().cantidad() == 12, "12 obras evaluadas en el AVL");
    comprobar(sistema.bitacora().alturaArbol() == 4, "Altura balanceada = 4 (" +
              std::to_string(sistema.bitacora().alturaArbol()) + ")");
    comprobar(sistema.carteras().buscarObra(4)->estado == EstadoObra::Rechazado,
              "La obra rechazada sigue en la lista con su estado");
    sistema.evaluarObra(4, true);
    comprobar(sistema.bitacora().cantidad() == 12 && sistema.bitacora().buscar(4)->aprobada,
              "Re-evaluacion actualiza sin duplicar");
    std::cout << "  Inorden AVL: " << sistema.bitacora().inorden() << "\n";

    std::cout << "== Eliminar usuario ==\n";
    comprobar(sistema.eliminarUsuario(100).empty(), "Eliminar raiz del BST (ID 100)");
    comprobar(sistema.usuarios().buscar(100) == nullptr && sistema.carteras().buscarArtista(100) == nullptr,
              "Se borra del BST y de la lista de listas");
    comprobar(sistema.bitacora().buscar(1) != nullptr, "El historial del AVL se conserva");
    std::cout << "  Inorden tras eliminar: " << sistema.usuarios().inorden() << "\n";

    std::cout << "== Reportes Graphviz ==\n";
    Obra* paisaje = sistema.crearObra(50, "Corazon 2");
    sistema.cargarLienzoJson(paisaje, "datos/lienzo_corazon.json");
    comprobar(Graphviz::exportar(sistema.usuarios().generarDot(), "reportes/bst"), "reportes/bst.png");
    comprobar(Graphviz::exportar(sistema.bitacora().generarDot(), "reportes/avl"), "reportes/avl.png");
    comprobar(Graphviz::exportar(sistema.carteras().generarDot(), "reportes/lista_de_listas"),
              "reportes/lista_de_listas.png");
    comprobar(Graphviz::exportar(sistema.carteras().generarDotArtista(150), "reportes/cartera_150"),
              "reportes/cartera_150.png");
    comprobar(Graphviz::exportar(paisaje->lienzo->generarDot(paisaje->titulo), "reportes/matriz",
                                 "neato"), "reportes/matriz.png");

    if (fallos == 0) {
        std::cout << "\nTodas las pruebas pasaron.\n";
        return 0;
    }
    std::cout << "\nHubo fallos.\n";
    return 1;
}
