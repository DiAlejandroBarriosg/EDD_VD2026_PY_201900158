cmake_minimum_required(VERSION 3.16)
project(PixelCanvasPro LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Núcleo: estructuras + lógica, independiente de la GUI
add_library(pixelcanvas_core STATIC
    src/estructuras/ArbolBST.cpp
    src/estructuras/ArbolAVL.cpp
    src/estructuras/ArbolB.cpp
    src/estructuras/TablaHash.cpp
    src/estructuras/Grafo.cpp
    src/estructuras/ListaDeListas.cpp
    src/estructuras/MatrizDispersa.cpp
    src/utilidades/Graphviz.cpp
    src/utilidades/Json.cpp
    src/utilidades/Texto.cpp
    src/utilidades/ImagenBmp.cpp
    src/Sistema.cpp
)
target_include_directories(pixelcanvas_core PUBLIC src)

# Programa de consola que prueba las estructuras y genera los reportes
add_executable(pruebas_estructuras pruebas/main_pruebas.cpp)
target_link_libraries(pruebas_estructuras PRIVATE pixelcanvas_core)

# Aplicación: servidor HTTP propio (sockets del sistema operativo, sin
# bibliotecas externas) que sirve la interfaz web (carpeta web/).
add_executable(PixelCanvasPro
    src/main.cpp
    src/web/ServidorHttp.cpp
    src/web/ServidorWeb.cpp
)
target_link_libraries(PixelCanvasPro PRIVATE pixelcanvas_core)
if(WIN32)
    target_link_libraries(PixelCanvasPro PRIVATE ws2_32) # Sockets de Windows (parte del sistema)
endif()
