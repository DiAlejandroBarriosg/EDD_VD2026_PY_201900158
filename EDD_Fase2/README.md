# PixelCanvas Pro - Fase 2

Proyecto 2 de Estructuras de Datos (Vacaciones de Diciembre 2026). Continúa la Fase 1 con tres
estructuras nuevas: **Tabla Hash** (clientes), **Árbol B de orden 5** (Marketplace) y **Grafo
Dirigido Ponderado con Dijkstra** (envíos). Está hecho en C++17 sin bibliotecas externas; el
programa levanta un servidor local y la interfaz se usa desde el navegador.

## Requisitos

- Compilador C++17 (g++ 9 o superior; en Windows, el de MSYS2)
- Graphviz, con `dot` en el PATH
- Un navegador (Chrome, Edge o Firefox)

## Compilar y ejecutar

En Windows, desde la carpeta `EDD_Fase2`:

```powershell
mkdir build -Force
g++ -std=c++17 -Isrc src/main.cpp src/Sistema.cpp src/estructuras/ArbolBST.cpp src/estructuras/ArbolAVL.cpp src/estructuras/ArbolB.cpp src/estructuras/TablaHash.cpp src/estructuras/Grafo.cpp src/estructuras/ListaDeListas.cpp src/estructuras/MatrizDispersa.cpp src/utilidades/Graphviz.cpp src/utilidades/Json.cpp src/utilidades/Texto.cpp src/utilidades/ImagenBmp.cpp src/web/ServidorHttp.cpp src/web/ServidorWeb.cpp -o build/PixelCanvasPro.exe -lws2_32
.\build\PixelCanvasPro.exe
```

Con CMake (Linux o Windows):

```bash
cmake -S . -B build
cmake --build build
./build/PixelCanvasPro
./build/pruebas_estructuras     # pruebas de consola
```

Luego se abre **http://localhost:8080**. Si el puerto está ocupado: `PixelCanvasPro 8081`.

## Credenciales y archivos de prueba

| Rol | Usuario | Contraseña | Se carga con |
|---|---|---|---|
| Administrador | `pixeladmin@pixelart.org` | `VD2026` | Fijo en el programa |
| Artista | `jens@example.com` | `12345` | `datos/usuarios.json` |
| Cliente | `3012458790101` | `ale2026` | `datos/clientes.json` |

| Archivo | Contenido |
|---|---|
| `datos/usuarios.json` | 9 artistas, 2 con error a propósito |
| `datos/clientes.json` | 12 clientes |
| `datos/rutas.txt` | 20 rutas entre 11 departamentos (distancias de ejemplo) |
| `datos/lienzos/` | 11 lienzos para importar como artista |
| `pruebas/clientes_con_errores.json`, `pruebas/rutas_con_errores.txt` | Registros inválidos para probar las validaciones |

## Carpetas

```
EDD_Fase2/
├── src/
│   ├── estructuras/   ArbolBST, ArbolAVL, ListaDeListas, MatrizDispersa (Fase 1)
│   │                  TablaHash, ArbolB, Grafo (Fase 2)
│   ├── modelos/       Usuario, Obra, Cliente, Publicacion
│   ├── utilidades/    Graphviz, Json, Texto, ImagenBmp
│   ├── web/           ServidorHttp (sockets) y ServidorWeb (rutas de la API)
│   ├── Sistema.*      Conecta las estructuras y valida las reglas
│   └── main.cpp
├── web/               Interfaz: index.html, app.js, estilos.css
├── datos/             Archivos de ejemplo
├── pruebas/           main_pruebas.cpp y archivos con errores
├── reportes/          Salida de Graphviz (.dot, .png, .svg)
└── documentación/     Manual técnico y manual de usuario
```
