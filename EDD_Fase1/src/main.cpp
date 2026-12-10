/**
 * PixelCanvas Pro - Fase 1
 * Punto de entrada: levanta el servidor local y sirve la interfaz web.
 *
 * Uso (desde la carpeta EDD_Fase1):  ./build/PixelCanvasPro [puerto]
 * Luego abrir http://localhost:8080 en el navegador.
 */
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include "Sistema.h"
#include "web/ServidorWeb.h"

int main(int argc, char* argv[]) {
    int puerto = 8080;
    if (argc > 1) puerto = std::atoi(argv[1]); // Puerto opcional: PixelCanvasPro 8081
    std::filesystem::create_directories("reportes");

    Sistema sistema; // Única instancia: vive mientras el programa esté abierto
    ServidorWeb servidor(sistema);
    if (!servidor.iniciar("127.0.0.1", puerto, "web")) {
        std::cerr << "No se pudo iniciar el servidor en el puerto " << puerto
                  << " (¿ya está en uso? pruebe con otro: PixelCanvasPro 8081).\n";
        return 1;
    }
    return 0;
}
