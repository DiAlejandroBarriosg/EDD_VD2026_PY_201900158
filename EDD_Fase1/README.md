# PixelCanvas Pro - Fase 1

Proyecto 1 de Estructuras de Datos (Vacaciones de Diciembre 2026). Aplicación en C++17:
el programa levanta un servidor local y la interfaz se usa desde el navegador. Reportes
en Graphviz.

## Requisitos

| Herramienta | Uso |
|---|---|
| Compilador C++17 (g++ 9+, clang, MSVC 2019+) | Compilar |
| CMake 3.16+ | Construir el proyecto |
| Graphviz (`dot` en el PATH) | Reportes |
| Navegador (Chrome, Edge o Firefox) | Interfaz |

En Ubuntu/Debian: `sudo apt install build-essential cmake graphviz`.
En Windows: Visual Studio 2019+ (o MinGW de MSYS2) con CMake, y Graphviz marcando
"agregar al PATH".

No se usan bibliotecas externas: el servidor HTTP está hecho a mano con los sockets del sistema
operativo (`src/web/ServidorHttp.cpp`).

## Compilar y ejecutar

```bash
cd EDD_Fase1
cmake -S . -B build
cmake --build build
./build/PixelCanvasPro          # luego abrir http://localhost:8080
./build/pruebas_estructuras     # pruebas de consola + reportes en reportes/
```

Ejecute los programas **desde la carpeta `EDD_Fase1`**, porque usan las rutas relativas `web/`,
`datos/` y `reportes/`. Si el puerto 8080 está ocupado: `./build/PixelCanvasPro 8081`.

Credenciales del administrador: `pixeladmin@pixelart.org` / `VD2026`.

## Estructura de carpetas

```
EDD_Fase1/
├── CMakeLists.txt
├── src/
│   ├── estructuras/   ArbolBST, ListaDeListas, MatrizDispersa, ArbolAVL (hechas desde cero)
│   ├── modelos/       Usuario, Obra
│   ├── utilidades/    Graphviz (DOT -> PNG), Json (lector mínimo propio)
│   ├── web/           ServidorHttp (sockets) y ServidorWeb (rutas de la API)
│   ├── Sistema.*      Fachada que conecta las estructuras (la GUI solo habla con esta clase)
│   └── main.cpp
├── web/               Interfaz: index.html, app.js, estilos.css
├── pruebas/           main_pruebas.cpp (pruebas de consola) y JSON de prueba
├── datos/             usuarios.json (carga masiva), lienzo_corazon.json (obra por capas)
├── reportes/          Salida .dot y .png de Graphviz
└── documentación/     Manual técnico y manual de usuario
```
