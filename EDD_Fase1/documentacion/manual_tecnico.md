# Manual Técnico · PixelCanvas Pro (Fase 1)

| Dato | Valor |
|---|---|
| Curso | Estructuras de Datos, Vacaciones de Diciembre 2026 |
| Proyecto | Proyecto 1, Fase 1: PixelCanvas Pro |
| Estudiante | Diego Alejandro Barrios |
| Carné | 201900158 |
| Repositorio | `https://github.com/DiAlejandroBarriosg/EDD_VD2026_PY_201900158` |

## Índice

1. [Descripción general](#1-descripción-general)
2. [Requisitos y compilación](#2-requisitos-y-compilación)
3. [Arquitectura](#3-arquitectura)
4. [Modelos de datos](#4-modelos-de-datos)
5. [Árbol Binario de Búsqueda (usuarios)](#5-árbol-binario-de-búsqueda-usuarios)
6. [Lista de Listas (carteras)](#6-lista-de-listas-carteras)
7. [Matriz Dispersa Ortogonal (lienzo)](#7-matriz-dispersa-ortogonal-lienzo)
8. [Árbol AVL (bitácora)](#8-árbol-avl-bitácora)
9. [Fachada Sistema y flujos principales](#9-fachada-sistema-y-flujos-principales)
10. [Archivos JSON](#10-archivos-json)
11. [Reportes con Graphviz](#11-reportes-con-graphviz)
12. [Interfaz web](#12-interfaz-web)
13. [Pruebas](#13-pruebas)
14. [Suposiciones y decisiones de diseño](#14-suposiciones-y-decisiones-de-diseño)
15. [Limitaciones conocidas](#15-limitaciones-conocidas)

---

## 1. Descripción general

PixelCanvas Pro es una aplicación en C++ que simula una galería de Pixel Art. El programa C++
levanta un servidor local y la interfaz se usa desde el navegador (`http://localhost:8080`).
Tiene dos roles:

- **Administrador**: gestiona usuarios (BST), revisa obras (las acepta o rechaza) y consulta la
  bitácora de evaluaciones (AVL) y las carteras de todos los artistas (Lista de Listas).
- **Artista**: se registra, administra su cartera de obras e importa o exporta sus lienzos
  (Matriz Dispersa) en formato JSON.

Las cuatro estructuras se implementaron desde cero con punteros y memoria dinámica, sin
contenedores de la STL (solo `string`). Todos los archivos usan `using namespace std;`. Todos los reportes se generan con Graphviz desde el
código C++.

## 2. Requisitos y compilación

| Herramienta | Versión | Uso |
|---|---|---|
| Compilador C++ | C++17 (g++ 9+, clang o MSVC 2019+) | Compilar |
| CMake | 3.16 o superior | Construcción |
| Navegador | Chrome, Edge o Firefox recientes | Interfaz |
| Graphviz | `dot` en el PATH | Reportes |

No se usan bibliotecas externas. El servidor HTTP está hecho a mano con los sockets del sistema
operativo (`src/web/ServidorHttp.cpp`): winsock2 en Windows y sockets POSIX en Linux/macOS.

```bash
cd EDD_Fase1
cmake -S . -B build
cmake --build build
./build/PixelCanvasPro          # servidor + interfaz web: abrir http://localhost:8080
./build/PixelCanvasPro 8081     # en otro puerto, si el 8080 está ocupado
./build/pruebas_estructuras     # pruebas de consola + reportes en reportes/
```

`CMakeLists.txt` define tres objetivos:

| Objetivo | Tipo | Contenido |
|---|---|---|
| `pixelcanvas_core` | Biblioteca estática (código propio) | Estructuras, utilidades y `Sistema` (sin interfaz) |
| `pruebas_estructuras` | Ejecutable de consola | `pruebas/main_pruebas.cpp` |
| `PixelCanvasPro` | Servidor web | `src/main.cpp`, `src/web/ServidorHttp.cpp` y `src/web/ServidorWeb.cpp`; sirve la carpeta `web/` |

**Windows sin CMake (MSYS2 UCRT64).** Con el `g++` de MSYS2 en el PATH
(`C:\msys64\ucrt64\bin`) se puede compilar directamente desde PowerShell, en la carpeta
`EDD_Fase1`:

```powershell
mkdir build -Force
g++ -std=c++17 -Isrc src/main.cpp src/Sistema.cpp src/estructuras/ArbolBST.cpp src/estructuras/ArbolAVL.cpp src/estructuras/ListaDeListas.cpp src/estructuras/MatrizDispersa.cpp src/utilidades/Graphviz.cpp src/utilidades/Json.cpp src/web/ServidorHttp.cpp src/web/ServidorWeb.cpp -o build/PixelCanvasPro.exe -lws2_32
.\build\PixelCanvasPro.exe
```

`-lws2_32` enlaza los sockets de Windows (winsock2), que vienen con el sistema operativo y usa
`ServidorHttp.cpp`. En Linux/macOS no hace falta.

Los programas deben ejecutarse **desde la carpeta `EDD_Fase1`** porque usan las rutas relativas
`web/`, `datos/` y `reportes/`.

## 3. Arquitectura

```
      Navegador: web/index.html · web/app.js · web/estilos.css
                         │  HTTP + JSON (fetch)
                    ServidorHttp     (C++: sockets, lee peticiones y envía respuestas)
                         │
                    ServidorWeb      (C++: rutas /api/..., sesiones, Graphviz → SVG)
                         │
                      Sistema        (fachada: reglas de negocio y validaciones)
      ┌───────────┬──────┴────────┬───────────────┐
   ArbolBST   ListaDeListas   MatrizDispersa    ArbolAVL
  (usuarios)   (carteras)      (un lienzo        (bitácora)
                               por obra)
                         │
        Utilidades: Graphviz (DOT → PNG/SVG)  ·  Json (lector propio)
```

Estructura de carpetas:

```
EDD_Fase1/
├── CMakeLists.txt
├── src/
│   ├── estructuras/   ArbolBST, ListaDeListas, MatrizDispersa, ArbolAVL
│   ├── modelos/       Usuario.h, Obra.h
│   ├── utilidades/    Graphviz, Json
│   ├── web/           ServidorHttp (sockets) y ServidorWeb (rutas de la API)
│   ├── Sistema.h/.cpp
│   └── main.cpp
├── web/               index.html, app.js, estilos.css (interfaz)
├── pruebas/           main_pruebas.cpp y archivos JSON de prueba
├── datos/             usuarios.json, lienzo_corazon.json
├── reportes/          .dot y .png generados
└── documentación/     manuales e imágenes (img/)
```

Principios de diseño:

- **Separación de capas.** El navegador no guarda datos: cada acción llama a la API, y el
  servidor llama a `Sistema`. Toda la lógica y las estructuras se ejecutan en C++, y se pueden
  probar sin interfaz.
- **Propiedad de la memoria.** Cada estructura libera lo que contiene en su destructor: el BST
  es dueño de los `Usuario`, la Lista de Listas de los `NodoArtista` y `NodoObra`, cada `Obra`
  de su `MatrizDispersa`, y el AVL de sus nodos. La copia de las estructuras está deshabilitada
  (`= delete`) para evitar liberaciones dobles.
- **Relación entre estructuras.**
  - Cada `Usuario` del BST guarda un puntero `cartera` a su `NodoArtista` en la Lista de Listas,
    así que se llega a sus obras en O(1) y el semáforo se calcula con `cartera->cantidadObras`.
  - Cada `Obra` de la lista interna contiene su propia `MatrizDispersa`.
  - Al evaluar una obra se copian su ID, título y resultado al AVL.

```
 BST (Usuario 100) ──cartera──▶ NodoArtista 100 ⇄ NodoArtista 150 ⇄ ... (circular)
                                    │
                                    ▼
                                NodoObra ART-001 ⇄ NodoObra ART-002 ⇄ ...
                                    │
                                    ▼
                                MatrizDispersa (lienzo)
                                    │  evaluarObra()
                                    ▼
                                AVL: { ART-001, "Corazón", aprobada }
```

## 4. Modelos de datos

**`Usuario`** (`src/modelos/Usuario.h`)

| Campo | Tipo | Descripción |
|---|---|---|
| `id` | `int` | Llave del BST, única |
| `nombre` | `string` | Nombre del artista |
| `correo` | `string` | Único; se usa para iniciar sesión |
| `contrasena` | `string` | Texto plano (ver decisión 11) |
| `cartera` | `NodoArtista*` | Enlace a su cartera en la Lista de Listas |

**`Obra`** (`src/modelos/Obra.h`)

| Campo | Tipo | Descripción |
|---|---|---|
| `id` | `int` | Autoincremental global; se muestra como `ART-001` |
| `titulo` | `string` | Nombre de la obra |
| `idArtista` | `int` | Dueño de la obra |
| `estado` | `EstadoObra` | `Pendiente`, `Aceptado` o `Rechazado` |
| `lienzo` | `MatrizDispersa*` | Lienzo de la obra, creado en el constructor |

## 5. Árbol Binario de Búsqueda (usuarios)

Archivos: `src/estructuras/ArbolBST.h/.cpp`.

- Nodo `NodoBST`: puntero a `Usuario` e hijos `izquierdo` y `derecho`.
- Ordenado por `id`. No admite IDs duplicados.

| Operación | Complejidad | Descripción |
|---|---|---|
| `insertar(Usuario*)` | O(h) | Devuelve `false` si el ID ya existe |
| `buscar(id)` | O(h) | Búsqueda iterativa por ID |
| `buscarPorCorreo(correo)` | O(n) | Recorrido completo, porque el árbol está ordenado por ID; se usa al iniciar sesión |
| `eliminar(id)` | O(h) | Tres casos: hoja, un hijo, dos hijos (se reemplaza con el sucesor inorden) |
| `preorden` / `inorden` / `postorden` | O(n) | Devuelven `"id - nombre -> ..."` |
| `generarDot()` | O(n) | Reporte con semáforo |

*h = altura del árbol: O(log n) en promedio y O(n) en el peor caso (IDs insertados en orden).*

**Semáforo de actividad** (`colorSemaforo`, `nombreSemaforo`):

| Obras del artista | Color |
|---|---|
| 0 a 2 | Amarillo |
| 3 a 5 | Azul |
| 6 o más | Verde |

![Reporte del BST con semáforo](img/bst.png)

## 6. Lista de Listas (carteras)

Archivos: `src/estructuras/ListaDeListas.h/.cpp`.

- **Cabecera**: lista **circular doblemente enlazada** de `NodoArtista` (`siguiente`,
  `anterior`). Con un solo artista, el nodo se apunta a sí mismo. `cabeza->anterior` es el
  último, así que agregar al final no requiere recorrer la lista.
- **Lista interna**: lista **doblemente enlazada no circular** de `NodoObra`, con punteros a la
  primera y a la última obra para insertar al final en O(1). `NodoArtista::cantidadObras` lleva
  el conteo que usa el semáforo.

| Operación | Complejidad | Descripción |
|---|---|---|
| `agregarArtista(id, nombre)` | O(n) | Busca primero; si ya existe lo devuelve |
| `buscarArtista(id)` | O(n) | Recorre la cabecera hasta volver al inicio |
| `eliminarArtista(id)` | O(n + m) | Reenlaza la cabecera y libera sus m obras |
| `buscarObra(idObra)` | O(total de obras) | Busca en todas las carteras |
| `NodoArtista::agregarObra` | O(1) | Inserta al final |
| `NodoArtista::buscarObra` / `eliminarObra` | O(m) | Dentro de una cartera |
| `generarDot()` | O(total) | Todas las carteras (administrador) |
| `generarDotArtista(id)` | O(m) | Solo la cartera de un artista |

En el reporte las obras se colorean por estado: azul pendiente, verde aceptada y rojo rechazada.

![Reporte de la Lista de Listas](img/lista_de_listas.png)

![Reporte de la cartera de un artista](img/cartera_150.png)

## 7. Matriz Dispersa Ortogonal (lienzo)

Archivos: `src/estructuras/MatrizDispersa.h/.cpp`.

- `NodoPixel`: `fila` (Y), `columna` (X), `color` (`#RRGGBB`) y cuatro punteros: `arriba`,
  `abajo`, `izquierda` y `derecha`.
- `NodoCabecera`: dos listas doblemente enlazadas y ordenadas, una de filas y otra de columnas.
  Su puntero `acceso` apunta al primer píxel de esa fila o columna.
- Solo existen cabeceras de filas o columnas con al menos un píxel. Al eliminar el último píxel
  de una fila o columna, su cabecera también se elimina. Así la memoria es proporcional a los
  píxeles coloreados, no al tamaño del lienzo.

| Operación | Complejidad | Descripción |
|---|---|---|
| `insertar(fila, columna, color)` | O(F + C) | Crea las cabeceras que falten y enlaza el nodo en orden en su fila y su columna. Si la celda existe, sobrescribe el color (así se aplican las capas) |
| `obtener(fila, columna)` | O(F + C) | `nullptr` si la celda está vacía |
| `eliminar(fila, columna)` | O(F + C) | Desenlaza en las cuatro direcciones y limpia cabeceras vacías |
| `limpiar()` | O(p) | Libera píxeles y cabeceras |
| `maxFila()` / `maxColumna()` | O(F) / O(C) | −1 si está vacía |

*F = filas con píxeles, C = columnas con píxeles, p = píxeles.*

Reporte (`generarDot()`, motor `dot`): dibuja la cuadrícula completa de
`0..maxFila × 0..maxColumna` con la raíz M, los encabezados X/Y, las celdas coloreadas y las
celdas vacías en blanco, como pide el enunciado.

- Cada fila queda al mismo nivel con `rank=same`, como en el ejemplo del laboratorio.
- Cada columna tiene su atributo `group` y bordes invisibles de arriba hacia abajo, para que
  `dot` la mantenga recta y en orden.
- `nodesep` y `ranksep` pequeños dejan las celdas casi pegadas, como una cuadrícula.

| Lienzo | Tiempo del reporte |
|---|---|
| Chico (corazón, 9×8) | menos de 0,1 s |
| 160×160 (25 600 celdas) | unos 14 s (PNG y SVG) |

![Reporte del lienzo (cuadrícula)](img/matriz.png)

## 8. Árbol AVL (bitácora)

Archivos: `src/estructuras/ArbolAVL.h/.cpp`.

- `NodoAVL`: `idObra`, `titulo`, `aprobada`, `altura`, `izquierdo` y `derecho`.
- Ordenado por ID de obra. Guarda solo ID, título y resultado, como indica el enunciado.
- **Factor de equilibrio:** `FE = altura(derecho) − altura(izquierdo)`. Se usa este signo porque
  coincide con la imagen de ejemplo del enunciado, donde un nodo con solo hijo izquierdo muestra
  FE −1.

| Operación | Complejidad | Descripción |
|---|---|---|
| `insertar(id, titulo, aprobada)` | O(log n) | Inserción recursiva con `balancear()` al regresar. Si el ID ya existe, actualiza el resultado y devuelve `false` |
| `buscar(id)` | O(log n) | |
| `preorden` / `inorden` / `postorden` | O(n) | |
| `generarDot()` | O(n) | ID, nombre, estado y FE; verde = aceptada, rojo = rechazada |

**Rotaciones** (en `balancear()`):

| Caso | Condición | Rotación |
|---|---|---|
| Izquierda-Izquierda | FE < −1 y FE(hijo izq.) ≤ 0 | Simple a la derecha |
| Izquierda-Derecha | FE < −1 y FE(hijo izq.) > 0 | Izquierda sobre el hijo, luego derecha |
| Derecha-Derecha | FE > 1 y FE(hijo der.) ≥ 0 | Simple a la izquierda |
| Derecha-Izquierda | FE > 1 y FE(hijo der.) < 0 | Derecha sobre el hijo, luego izquierda |

Cada rotación actualiza las alturas de los dos nodos que mueve (`actualizarAltura`).

![Reporte del AVL](img/avl.png)

## 9. Fachada Sistema y flujos principales

`src/Sistema.h/.cpp` contiene las reglas de negocio. Los métodos que pueden fallar devuelven un
`string` con el mensaje de error; una cadena vacía significa éxito.

| Método | Estructuras | Qué hace |
|---|---|---|
| `iniciarSesion` | BST | Compara con las credenciales fijas del administrador; si no coinciden, busca el correo en el BST y valida la contraseña |
| `registrarArtista` | BST + Lista | Valida campos obligatorios, formato y unicidad del correo, y unicidad del ID. Inserta en el BST y crea su cartera |
| `eliminarUsuario` | BST + Lista | Elimina la cartera (con sus lienzos) y luego el nodo del BST |
| `cargarUsuariosJson` / `cargarUsuariosTexto` | BST | Inserta cada registro con `registrarArtista`; los inválidos se acumulan en el mensaje de errores sin detener la carga. La versión `Texto` recibe el contenido subido desde el navegador |
| `importarObra` | Lista + Matriz | Carga el lienzo JSON en una obra nueva; solo si es válido la agrega `Pendiente` al final de la cartera (así un archivo con error no gasta un ID) |
| `crearObra` | Lista | Crea una obra con lienzo vacío (lo usan las pruebas de consola) |
| `cargarLienzoJson` / `cargarLienzoTexto` | Matriz | Valida todas las capas, las ordena por `id_capa` y aplica sus píxeles. Si el archivo tiene un error no se pinta nada |
| `lienzoATexto` / `exportarLienzoJson` | Matriz | Recorre las cabeceras de fila y produce el lienzo combinado como una sola capa |
| `eliminarObra` | Lista | El artista elimina una obra suya, solo si está pendiente |
| `evaluarObra` | Lista + AVL | Cambia el estado de la obra e inserta (o actualiza) su entrada en el AVL |

**Flujo de evaluación de una obra:**

1. El administrador selecciona una obra en *Gestión de obras* y presiona *Aceptar* o *Rechazar*.
2. `Sistema::evaluarObra` busca la obra en la Lista de Listas (`buscarObra`).
3. Cambia su `estado`; la obra **no se elimina** de la cartera.
4. Inserta `{id, título, aprobada}` en el AVL, que se rebalancea.
5. El navegador vuelve a pedir la lista de obras y refresca la tabla.

## 10. Archivos JSON

`src/utilidades/Json.h/.cpp` es un lector JSON mínimo escrito para el proyecto. No forma parte
de las estructuras evaluadas, por eso usa `vector` internamente. Lanza
`runtime_error` con el motivo del error (por ejemplo, `Falta el campo "correo"`), que
`Sistema` convierte en mensajes para el usuario.

**Carga masiva de usuarios** (ejemplo: `datos/usuarios.json`):

```json
[
  { "id": 180, "nombre": "Jens Pablo", "correo": "jens@example.com", "contrasena": "12345" }
]
```

Validaciones por registro: campos presentes, ID entero positivo, correo con formato válido,
correo no repetido e ID no repetido. El archivo de ejemplo incluye a propósito un ID duplicado y un correo inválido para
demostrar el manejo de errores (se insertan 7 de 9 registros).

**Lienzo por capas** (ejemplo: `datos/lienzo_corazon.json`):

```json
[
  { "id_capa": 1, "pixeles": [ { "fila": 0, "columna": 2, "color": "#FF0000" } ] }
]
```

- Las capas se aplican en orden ascendente de `id_capa`; la de mayor ID queda encima. Se ordenan
  con un ordenamiento por inserción escrito a mano (estable: capas con el mismo `id_capa`
  conservan el orden del archivo).
- Se rechazan coordenadas negativas, coordenadas mayores o iguales a 300 (`Sistema::MAX_COORDENADA`),
  colores que no tengan el formato `#RRGGBB`, capas sin arreglo `pixeles` y lienzos sin píxeles.
- Todo el archivo se valida antes de pintar: si hay un error, la obra no entra a la cartera.
- La exportación produce el mismo formato con una sola capa (`id_capa: 1`).

## 11. Reportes con Graphviz

`src/utilidades/Graphviz.h/.cpp`:

| Función | Descripción |
|---|---|
| `escaparHtml(texto)` | Escapa `&`, `<`, `>` y `"` para etiquetas HTML de Graphviz |
| `guardarDot(contenido, ruta)` | Escribe el archivo `.dot` |
| `renderizar(dot, salida, motor, formato)` | Ejecuta `dot` con `system` |
| `exportar(contenido, rutaBase, motor)` | Guarda el `.dot` y genera el `.png` en un paso |

La ruta `GET /api/reportes/<tipo>` del servidor llama a `exportar` (genera `.dot` y `.png`) y
además renderiza un `.svg`, que devuelve al navegador. La interfaz lo muestra en un visor con zoom
y un botón para descargar el PNG. Si Graphviz no está instalado, el servidor responde con un
mensaje de error y el `.dot` queda guardado.

| Reporte | Generador | Motor | Archivo |
|---|---|---|---|
| BST con semáforo | `ArbolBST::generarDot` | dot | `reportes/bst.png` |
| AVL | `ArbolAVL::generarDot` | dot | `reportes/avl.png` |
| Lista de Listas (todas) | `ListaDeListas::generarDot` | dot | `reportes/lista_de_listas.png` |
| Cartera del artista (su panel) | `ListaDeListas::generarDotArtista` | dot | `reportes/cartera_<idArtista>.png` |
| Lienzo (cuadrícula) | `MatrizDispersa::generarDot` | dot | `reportes/matriz_<idObra>.png` |

## 12. Interfaz web

### 12.1 Servidor (`src/web/ServidorHttp.h/.cpp` y `src/web/ServidorWeb.h/.cpp`)

El servidor HTTP está hecho a mano, sin bibliotecas externas, en dos partes:

- **`ServidorHttp`** maneja los sockets: abre el puerto solo en `127.0.0.1` (no se expone a la
  red), acepta cada conexión, lee la petición (primera línea, encabezados `Content-Length` y
  `X-Token`, y el cuerpo), llama al manejador y envía la respuesta con `Connection: close`.
  Atiende una petición a la vez. En Windows usa winsock2 y en Linux/macOS sockets POSIX
  (`#ifdef _WIN32`).
- **`ServidorWeb`** hereda de la clase abstracta `ManejadorHttp` e implementa `atender()`: separa
  la ruta en partes (`/api/obras/5/evaluar` → `api`, `obras`, `5`, `evaluar`) y llama a la
  función que corresponde (`rutaLogin`, `rutaImportarObra`, `rutaReporte`, etc.). Lo que no
  empieza con `/api/` se sirve como archivo de la carpeta `web/`; no se permite `..` en la ruta.

- **Sesiones.** Al iniciar sesión se genera un token aleatorio que el navegador envía en el
  encabezado `X-Token`. El servidor guarda `token → {rol, idUsuario}`. Cada ruta valida el rol:
  las de administrador responden 403 a un artista, y un artista solo puede ver o modificar sus
  propias obras. Si el administrador elimina a un artista, su sesión deja de valer.
- **Una petición a la vez.** Como `ServidorHttp` atiende las peticiones en orden, nunca hay dos
  funciones modificando las estructuras al mismo tiempo, y no hacen falta hilos ni candados.
- Las respuestas son JSON (`{"ok": true, ...}` o `{"ok": false, "error": "..."}`), escritas a
  mano con una función que escapa el texto.

| Método y ruta | Rol | Qué hace |
|---|---|---|
| `POST /api/login` | — | Inicia sesión; devuelve token, rol, ID y nombre |
| `POST /api/logout` | — | Cierra la sesión |
| `POST /api/registro` | — | Registro de artista (autónomo o desde el panel del administrador) |
| `GET /api/usuarios` | Admin | Usuarios en inorden del BST, con obras y semáforo |
| `GET /api/usuarios/{id}` | Admin | Búsqueda en el BST |
| `DELETE /api/usuarios/{id}` | Admin | Elimina usuario y cartera |
| `POST /api/usuarios/carga` | Admin | Carga masiva; el cuerpo es el archivo JSON |
| `GET /api/obras` | Ambos | Admin: todas las obras (recorre la cabecera circular). Artista: las suyas y su semáforo |
| `POST /api/obras` | Artista | Importa una obra: título y contenido del lienzo JSON |
| `DELETE /api/obras/{id}` | Artista | Elimina una obra pendiente |
| `GET /api/obras/{id}/exportar` | Ambos | Lienzo como JSON de una capa |
| `POST /api/obras/{id}/evaluar` | Admin | Acepta o rechaza; inserta en el AVL |
| `GET /api/recorridos?arbol=bst\|avl` | Admin | Preorden, inorden y postorden |
| `GET /api/reportes/{tipo}` | Según tipo | `bst`, `avl`, `lista` (admin); `cartera` (artista, la suya); `matriz?obra=` (ambos). Devuelve SVG |
| `GET /reportes/{archivo}.png` | — | Descarga de un reporte ya generado |

### 12.2 Navegador (`web/`)

- `index.html` contiene las tres vistas (acceso, administrador y artista) y los diálogos. Solo
  una vista se muestra a la vez, según el rol de la sesión guardada en `sessionStorage`.
- `app.js` (JavaScript sin bibliotecas) llama a la API con `fetch`. Los archivos JSON se leen con
  `archivo.text()` y se envían como cuerpo de la petición; las exportaciones se descargan como
  archivo.
- `app.js` está escrito de forma explícita, igual que el código C++: cada botón tiene una función
  con nombre (`alImportarObra`, `alEliminarUsuario`, etc.) que se conecta en `conectarEventos()`,
  y se usan ciclos `for` e `if/else` en lugar de funciones flecha, ternarios u otros atajos.
- Los reportes SVG se muestran como imagen (`<img>` con un `Blob`), no como HTML, para que
  ningún texto escrito por un usuario se ejecute en la página.

Se eligió una interfaz web servida por el mismo programa C++ para no depender de un framework de
escritorio: basta con un compilador y un navegador. La versión anterior en Qt 6 quedó
respaldada fuera de la carpeta de entrega.

## 13. Pruebas

`pruebas/main_pruebas.cpp` ejecuta casos sin GUI, agrupados en seis bloques (incluidas las validaciones de lienzo y de carga masiva): carga masiva del
BST, inicio de sesión, Lista de Listas con Matriz Dispersa, bitácora AVL, eliminación de
usuario y generación de reportes Graphviz. Las imágenes de este manual salen de ese programa.

Cada caso imprime `[OK]` o `[FALLO]`; el programa termina con código 1 si algún caso falla.

Salida de `./build/pruebas_estructuras` en la versión entregada:

```text
Warning: Unable to reclaim box space in spline routing for edge "A176" -> "A50". Something is probably seriously wrong.
== BST: carga masiva ==
  [OK]    Se insertan 7 usuarios validos (7)
  Rechazados:
Registro 8: El ID 50 ya existe.
Registro 9: El correo "sin-arroba" no es valido.
  [OK]    Registro autonomo con ID automatico
  [OK]    ID automatico = 176
  [OK]    Correo duplicado rechazado
  [OK]    Carga masiva rechaza ID negativo
  Inorden:   25 - Ana Morales -> 50 - Carlos Perez -> 75 - Maria Garcia -> 100 - Jens Pablo -> 125 - Luis Sosa -> 150 - Pedro Ramirez -> 175 - Elena Vasquez -> 176 - Alejandra Gonzalez
  Preorden:  100 - Jens Pablo -> 50 - Carlos Perez -> 25 - Ana Morales -> 75 - Maria Garcia -> 150 - Pedro Ramirez -> 125 - Luis Sosa -> 175 - Elena Vasquez -> 176 - Alejandra Gonzalez
  Postorden: 25 - Ana Morales -> 75 - Maria Garcia -> 50 - Carlos Perez -> 125 - Luis Sosa -> 176 - Alejandra Gonzalez -> 175 - Elena Vasquez -> 150 - Pedro Ramirez -> 100 - Jens Pablo
== Sesion ==
  [OK]    Login administrador
  [OK]    Login artista
  [OK]    Contrasena incorrecta rechazada: Contrasena incorrecta.
== Lista de listas + Matriz dispersa ==
  [OK]    Carga de lienzo por capas
  [OK]    La capa 3 sobrescribe a la capa 2 en (1,2)
  [OK]    Celda vacia no ocupa memoria
  [OK]    Eliminar pixel (8,5)
  [OK]    Se elimina la cabecera de fila vacia
  [OK]    Color invalido rechazado: Color invalido "rojo": use el formato #RRGGBB.
  [OK]    Coordenada fuera del lienzo rechazada: Coordenada fuera del lienzo: fila y columna deben ser menores a 300.
  [OK]    Lienzo sin pixeles rechazado: El lienzo no tiene pixeles.
  [OK]    Los lienzos con error no se agregan
  [OK]    Pedro tiene 6 obras
  [OK]    8 artistas en la cabecera circular
  [OK]    La cabecera es circular
== AVL: bitacora ==
  [OK]    12 obras evaluadas en el AVL
  [OK]    Altura balanceada = 4 (4)
  [OK]    La obra rechazada sigue en la lista con su estado
  [OK]    Re-evaluacion actualiza sin duplicar
  Inorden AVL: ART-001 - Corazon -> ART-002 - Mario Bros -> ART-003 - Brawl Stars -> ART-004 - Resident 4 -> ART-005 - Guernica -> ART-006 - Mona Lisa -> ART-007 - El Grito -> ART-008 - Mario Bros -> ART-009 - Brawl Stars -> ART-010 - Resident 4 -> ART-011 - Guernica -> ART-012 - Pixel Gato
== Eliminar usuario ==
  [OK]    Eliminar raiz del BST (ID 100)
  [OK]    Se borra del BST y de la lista de listas
  [OK]    El historial del AVL se conserva
  Inorden tras eliminar: 25 - Ana Morales -> 50 - Carlos Perez -> 75 - Maria Garcia -> 125 - Luis Sosa -> 150 - Pedro Ramirez -> 175 - Elena Vasquez -> 176 - Alejandra Gonzalez
== Reportes Graphviz ==
  [OK]    reportes/bst.png
  [OK]    reportes/avl.png
  [OK]    reportes/lista_de_listas.png
  [OK]    reportes/cartera_150.png
  [OK]    reportes/matriz.png

Todas las pruebas pasaron.
```

## 14. Suposiciones y decisiones de diseño

Estas decisiones no están definidas en el enunciado.

1. **El AVL guarda aprobadas y rechazadas.** El enunciado se contradice: la sección 4.2.4 dice
   "obras aprobadas", pero la sección 4.1 (función 02) y el reporte dicen que se insertan
   **todas las evaluadas**, verde las aprobadas y rojo las rechazadas. Se implementó la segunda
   versión.
2. **Re-evaluación.** Si el administrador evalúa de nuevo una obra, el AVL actualiza su estado
   en lugar de insertar un nodo duplicado.
3. **El administrador no está en el BST.** Sus credenciales son fijas
   (`pixeladmin@pixelart.org` / `VD2026`). En la imagen de ejemplo del enunciado aparece como
   raíz; si se exige, se puede insertar con un ID reservado.
4. **ID de usuario.** En el registro el ID es opcional; si se deja en "Automático" se asigna el
   mayor ID existente + 1. El correo también debe ser único.
5. **ID de obra.** Entero autoincremental global, mostrado como `ART-001`.
6. **Eliminar un usuario** borra su cartera y sus lienzos, pero **conserva sus entradas en el
   AVL**, porque es un historial.
7. **El artista solo puede eliminar obras pendientes.** Las evaluadas quedan como registro.
8. **Fila = Y, Columna = X**, con coordenadas desde 0. No se aceptan coordenadas negativas ni
   mayores o iguales a 300: el reporte dibuja también las celdas vacías, así que un píxel en
   (2000, 2000) serían 4 millones de nodos y congelaría la aplicación. Los archivos de prueba del
   curso son de 160×160 y caben con holgura; su reporte tarda unos 14 segundos.
9. **Celdas repetidas.** Si una celda aparece varias veces, gana la capa de mayor `id_capa`; dentro
   de la misma capa gana la última aparición en el archivo (`insertar` sobrescribe el color).
10. **Exportar diseño** genera un JSON con una sola capa (`id_capa: 1`) con el resultado ya
   combinado.
11. **Sin persistencia entre ejecuciones.** Los datos viven en memoria y se cargan con JSON.
12. **Contraseñas en texto plano**, porque el formato de carga masiva del enunciado las trae así
    y la fase no pide cifrado.
13. **El semáforo cuenta todas las obras** del artista, sin importar su estado.
14. **Interfaz web local.** El servidor solo escucha en `127.0.0.1` y los datos viven en la
    memoria del programa: cerrar el programa borra todo, aunque el navegador siga abierto.
15. **El color se valida** con el formato `#RRGGBB`. Sin esa validación, un texto con comillas
    terminaba dentro del archivo DOT y alteraba el reporte.

## 15. Limitaciones conocidas

- La sección 3.1 del enunciado pide una "aplicación de escritorio con GUI". La interfaz es web,
  pero toda la lógica, las estructuras y la generación de reportes están en C++, y el programa
  corre de forma local (`127.0.0.1`) como una aplicación de escritorio. Ver la sección 12.
- El lienzo se crea importando un archivo JSON; no hay un editor de píxeles en la interfaz.
- `buscarPorCorreo` es O(n). Con muchos usuarios convendría un índice por correo, pero queda
  fuera del alcance de esta fase.
