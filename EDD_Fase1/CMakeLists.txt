cmake_minimum_required(VERSION 3.16)
project(PixelCanvasPro LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Núcleo: estructuras + lógica, independiente de la GUI
add_library(pixelcanvas_core STATIC
    src/estructuras/ArbolBST.cpp
    src/estructuras/ArbolAVL.cpp
    src/estructuras/ListaDeListas.cpp
    src/estructuras/MatrizDispersa.cpp
    src/utilidades/Graphviz.cpp
    src/utilidades/Json.cpp
    src/Sistema.cpp
)
target_include_directories(pixelcanvas_core PUBLIC src)

# Programa de consola que prueba las estructuras y genera los reportes
add_executable(pruebas_estructuras pruebas/main_pruebas.cpp)
target_link_libraries(pruebas_estructuras PRIVATE pixelcanvas_core)

# Aplicación: servidor local en C++ que sirve la interfaz web (carpeta web/).
# cpp-httplib (src/web/libs/httplib.h, MIT) solo se usa para el HTTP; las
# estructuras de datos siguen siendo propias.
find_package(Threads REQUIRED)
add_executable(PixelCanvasPro
    src/main.cpp
    src/web/ServidorWeb.cpp
)
target_link_libraries(PixelCanvasPro PRIVATE pixelcanvas_core Threads::Threads)
if(WIN32)
    target_link_libraries(PixelCanvasPro PRIVATE ws2_32)
    target_compile_definitions(PixelCanvasPro PRIVATE _WIN32_WINNT=0x0A00)
endif()
