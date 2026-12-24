# Manual Técnico · PixelCanvas Pro (Fase 2)

| Dato | Valor |
|---|---|
| Curso | Estructuras de Datos, Vacaciones de Diciembre 2026 |
| Proyecto | Proyecto 2: PixelCanvas Pro F2 |
| Estudiante | Diego Alejandro Barrios |
| Carné | 201900158 |
| Repositorio | `https://github.com/DiAlejandroBarriosg/EDD_VD2026_PY_201900158` |

## Índice

1. [Descripción general](#1-descripción-general)
2. [Requisitos y compilación](#2-requisitos-y-compilación)
3. [Arquitectura](#3-arquitectura)
4. [Tabla Hash (clientes)](#4-tabla-hash-clientes)
5. [Árbol B de orden 5 (Marketplace)](#5-árbol-b-de-orden-5-marketplace)
6. [Grafo Dirigido Ponderado (red vial)](#6-grafo-dirigido-ponderado-red-vial)
7. [Algoritmo de Dijkstra](#7-algoritmo-de-dijkstra)
8. [Árbol AVL (bitácora)](#8-árbol-avl-bitácora)
9. [Árbol Binario de Búsqueda (artistas)](#9-árbol-binario-de-búsqueda-artistas)
10. [Lista de Listas (carteras)](#10-lista-de-listas-carteras)
11. [Matriz Dispersa Ortogonal (lienzos)](#11-matriz-dispersa-ortogonal-lienzos)
12. [Flujos principales](#12-flujos-principales)
13. [Archivos de entrada](#13-archivos-de-entrada)
14. [Reportes con Graphviz](#14-reportes-con-graphviz)
15. [Servidor e interfaz web](#15-servidor-e-interfaz-web)
16. [Pruebas](#16-pruebas)
17. [Decisiones de diseño](#17-decisiones-de-diseño)

---

## 1. Descripción general

La Fase 2 convierte la galería de la Fase 1 en una tienda con envíos:

- **Administrador**: además de lo anterior, carga clientes y rutas, supervisa la Tabla Hash y el
  Árbol B, bloquea cuentas y elimina publicaciones.
- **Artista**: publica sus obras aprobadas con un precio y un departamento de origen, y edita su
  perfil.
- **Cliente** (rol nuevo): inicia sesión con su DPI, busca obras por rango de precios, compra y ve
  la ruta de entrega.

| Estructura | Guarda | Clave | Fase |
|---|---|---|---|
| Tabla Hash | Clientes | DPI | 2 |
| Árbol B (orden 5) | Obras a la venta | Precio | 2 |
| Grafo con lista de adyacencia | Departamentos y rutas | Nombre | 2 |
| Árbol AVL | Bitácora de obras | ID de obra | 1, ampliada |
| Árbol Binario de Búsqueda | Artistas | ID de usuario | 1 |
| Lista de Listas | Cartera de cada artista | ID de artista | 1 |
| Matriz Dispersa | Lienzo de cada obra | (fila, columna) | 1 |

Todas están hechas desde cero con punteros y memoria dinámica. Dentro de ellas no se usan
contenedores de la STL, solo `string`.

## 2. Requisitos y compilación

Se necesita un compilador C++17, Graphviz (`dot` en el PATH) y un navegador. En Windows con g++ de
MSYS2, desde la carpeta `EDD_Fase2`:

```powershell
mkdir build -Force
g++ -std=c++17 -Isrc src/main.cpp src/Sistema.cpp src/estructuras/ArbolBST.cpp src/estructuras/ArbolAVL.cpp src/estructuras/ArbolB.cpp src/estructuras/TablaHash.cpp src/estructuras/Grafo.cpp src/estructuras/ListaDeListas.cpp src/estructuras/MatrizDispersa.cpp src/utilidades/Graphviz.cpp src/utilidades/Json.cpp src/utilidades/Texto.cpp src/utilidades/ImagenBmp.cpp src/web/ServidorHttp.cpp src/web/ServidorWeb.cpp -o build/PixelCanvasPro.exe -lws2_32
.\build\PixelCanvasPro.exe
```

`-lws2_32` enlaza los sockets de Windows, que son parte del sistema operativo. También hay un
`CMakeLists.txt` con dos ejecutables: `PixelCanvasPro` y `pruebas_estructuras`. Los programas se
ejecutan **desde la carpeta `EDD_Fase2`**, porque usan rutas relativas.

## 3. Arquitectura

```
        Navegador (web/index.html, app.js, estilos.css)
                          │  HTTP + JSON
                 ServidorHttp → ServidorWeb
                          │
                       Sistema   (reglas y validaciones)
   ┌─────────┬─────────┬──┴───────┬──────────┬──────────┬──────────┐
TablaHash  ArbolB    Grafo     ArbolAVL   ArbolBST  ListaDeListas  MatrizDispersa
clientes   catálogo  envíos    bitácora   artistas  carteras       lienzos
```

Enlaces entre estructuras:

- `Usuario::cartera` → `NodoArtista`: del BST a la Lista de Listas en O(1).
- `Obra::publicacion` → `Publicacion`: de la cartera a la clave del Árbol B. Con ella se sabe el
  precio de la obra, así que se puede buscar y eliminar en el Árbol B en O(log n).
- `Publicacion::artista` → `NodoArtista`: si el artista cambia su nombre, el catálogo lo muestra
  actualizado sin tocar el árbol.
- `Cliente::primeraCompra` → lista enlazada de `Compra`, cada una con la `Ruta` que calculó Dijkstra.

**Propiedad de la memoria.** Cada estructura libera lo suyo en su destructor: la Tabla Hash a los
`Cliente` (y ellos a sus compras), el Árbol B a las `Publicacion`, el Grafo a sus vértices y aristas.
La copia está deshabilitada (`= delete`) para evitar liberaciones dobles.

## 4. Tabla Hash (clientes)

Archivos: `src/estructuras/TablaHash.h/.cpp` y `src/modelos/Cliente.h`.

La tabla es un arreglo dinámico de `M` cubos (`NodoHash**`). Cada cubo es el inicio de una lista
enlazada: si dos clientes caen en el mismo cubo, el segundo se enlaza después del primero
(**encadenamiento separado**).

**Función hash.** Polinómica con la regla de Horner en base 31, módulo M:

```cpp
int h = 0;
for (size_t i = 0; i < dpi.size(); i++) {
    unsigned char c = dpi[i];
    h = (h * 31 + c) % tamano;
}
```

Usa todos los dígitos del DPI. Tomar el DPI como número y sacar módulo 10 daría el último dígito, que
es parte del código de municipio: todos los DPI terminados en `0101` caerían en el mismo cubo.

**Rehash.** La tabla empieza con M = 13 (primo), igual que en el laboratorio. Cuando el factor de carga α = N / M pasa de 1, crece al
primer primo mayor que 2M (13 → 29 → 59 → 127…) y reubica todos los nodos, porque el índice depende
de M. Así las cadenas se mantienen cortas.

| Operación | Promedio | Peor caso | Descripción |
|---|---|---|---|
| `hash(dpi)` | O(1) | O(1) | El DPI tiene un largo fijo |
| `insertar(cliente)` | O(1)* | O(n) | Rechaza DPI repetidos |
| `buscar(dpi)` | O(1) | O(n) | Solo recorre un cubo |
| `crecer()` | O(n) | O(n²) | Rehash |

\* *Amortizado: el rehash ocurre pocas veces.*

**Métricas** (panel *Clientes*): N, M, α, colisiones, cubos ocupados, cadena más larga y cantidad de
rehash. Las **colisiones** son los clientes que no están de primeros en su cubo: N − cubos ocupados.

**Estado de la cuenta.** Cada cliente está *Activa*, *Bloqueada* o *Inhabilitada*. Al iniciar sesión se
busca el DPI en la tabla, se compara la contraseña y se revisa el estado; si no está activa, se
muestra el error. Si se bloquea a un cliente que está conectado, su sesión también termina.

![Reporte de la Tabla Hash](img/tabla_hash.png)

## 5. Árbol B de orden 5 (Marketplace)

Archivos: `src/estructuras/ArbolB.h/.cpp` y `src/modelos/Publicacion.h`.

| Regla para orden m = 5 | Valor |
|---|---|
| Máximo de hijos | 5 |
| Máximo de claves por nodo | 4 |
| Mínimo de claves por nodo (menos la raíz) | ⌈5/2⌉ − 1 = 2 |
| Hojas | Todas al mismo nivel |

**Clave.** Se ordena por precio y, si dos obras cuestan lo mismo, por ID de obra. Sin ese desempate no
se podrían publicar dos obras con el mismo precio.

**Inserción.** Se baja hasta la hoja y se inserta en orden. Cada nodo tiene espacio para una clave de
más: si llega a 5, `dividirHijo` lo parte en dos nodos de 2 claves y la del medio sube al padre. Si se
divide la raíz, el árbol crece un nivel.

En el ejemplo del laboratorio un nodo lleno (4 claves) se divide *antes* de insertar: quedan 2 claves a
la izquierda y 1 a la derecha, menos del mínimo de 2. Aquí se inserta primero y se divide después, con 5
claves, y quedan 2 y 2. Por eso los dos dibujos pueden ser distintos con los mismos datos.

```
        [ ... ]                     [ ... C ... ]
           |            --->          /       \
     [A B C D E]                  [A B]       [D E]
```

**Eliminación.**

1. En una hoja, se quita la clave.
2. En un nodo interno, se reemplaza con su predecesor (la mayor clave del hijo izquierdo) y se
   elimina el predecesor de la hoja.
3. De regreso, `repararHijo` corrige los nodos con menos de 2 claves: pide prestada una clave al
   hermano izquierdo o al derecho; si ninguno puede prestar, se fusiona con uno.

**Búsqueda por rango.** `buscarRango(min, max)` es un recorrido inorden que no entra a los hijos fuera
del rango: si una clave es menor que el mínimo se salta su hijo izquierdo, y si es mayor que el máximo
se detiene. El resultado sale ordenado por precio. El panel muestra cuántos nodos se visitaron.

| Operación | Complejidad |
|---|---|
| `insertar`, `buscar`, `extraer` | O(log n) |
| `buscarRango` | O(log n + k), con k = obras encontradas |
| `validar`, `niveles`, `generarDot` | O(n) |

**Auditoría.** `validar()` revisa el máximo y el mínimo de claves, que ningún nodo interno tenga
hijos faltantes, que las hojas estén al mismo nivel y que las claves estén ordenadas.

![Reporte del Árbol B](img/arbol_b.png)

## 6. Grafo Dirigido Ponderado (red vial)

Archivos: `src/estructuras/Grafo.h/.cpp`.

Se representa con **lista de adyacencia**: una lista enlazada de departamentos (`NodoDepartamento`) y,
en cada uno, una lista enlazada de las rutas que salen de él (`NodoArista`: destino y distancia). Se eligió
en lugar de una matriz de adyacencia porque cada departamento se conecta con pocos: solo se guardan
las rutas que existen.

- **Dirigido**: `Guatemala, Petén, 500` no crea la ruta de regreso.
- **Ponderado**: la distancia debe ser mayor que 0.
- Si una ruta se repite, se actualiza su distancia.
- Los nombres se comparan sin mayúsculas ni tildes (`Texto::aClave`): `Petén`, `peten` y `PETÉN` son
  el mismo vértice.

| Operación | Complejidad (V departamentos, E rutas) |
|---|---|
| `buscar(nombre)` | O(V) |
| `agregarRuta(origen, destino, distancia)` | O(V + rutas del origen) |
| `calcularRuta(origen, destino)` | O(V² + E) |

![Reporte del grafo](img/grafo.png)

![Reporte de la lista de adyacencia](img/lista_adyacencia.png)

## 7. Algoritmo de Dijkstra

`Grafo::calcularRuta(origen, destino)`. Cada vértice guarda `distanciaMinima`, `visitado` y `previo`.

1. Todos los departamentos empiezan a distancia infinita; el origen, en 0.
2. Se toma el departamento **no visitado más cercano** y se marca como visitado.
3. **Relajación**: para cada ruta que sale de él, si llegar al vecino pasando por aquí es más corto, se
   actualiza su distancia y su `previo`.
4. Se repite hasta llegar al destino o hasta que no quede ninguno alcanzable.
5. El camino se arma siguiendo `previo` desde el destino hacia el origen.

Si el destino termina a distancia infinita no hay camino: el método devuelve `nullptr` y el sistema
avisa que la dirección está **fuera de cobertura**.

Dijkstra necesita distancias no negativas: una vez visitado un departamento, su distancia ya no puede
mejorar. Por eso la carga rechaza las distancias negativas.

*Ejemplo con `datos/rutas.txt`:* de Guatemala a Petén la ruta directa mide 500 km, pero por Sololá son
125 + 300 = **425 km**, y esa es la que se elige.

![Ruta óptima resaltada](img/ruta_optima.png)

## 8. Árbol AVL (bitácora)

Archivos: `src/estructuras/ArbolAVL.h/.cpp`. Sigue ordenado por ID de obra. En esta fase cada nodo
guarda una **lista enlazada de estados** (`NodoEstado`) en lugar de un solo resultado:

| Evento | Estado que se inserta | Color del nodo |
|---|---|---|
| El administrador acepta | `Aceptado` | Verde |
| El administrador rechaza | `Rechazado` | Rojo |
| Un cliente compra | `vendida: de [artista] a [comprador]` | Azul |
| El administrador elimina la publicación | `El admin ha eliminado la obra` | Gris |

`insertar(id, titulo, estado, texto)` crea el nodo y rebalancea si la obra no está; si ya está, agrega
el estado al final de su historial. En ambos casos es O(log n). El factor de equilibrio es
`FE = altura(derecho) − altura(izquierdo)`.

**Rotaciones** (en `balancear()`):

| Caso | Condición | Rotación |
|---|---|---|
| Izquierda-Izquierda | FE < −1 y FE(hijo izq.) ≤ 0 | Simple a la derecha |
| Izquierda-Derecha | FE < −1 y FE(hijo izq.) > 0 | Izquierda sobre el hijo, luego derecha |
| Derecha-Derecha | FE > 1 y FE(hijo der.) ≥ 0 | Simple a la izquierda |
| Derecha-Izquierda | FE > 1 y FE(hijo der.) < 0 | Derecha sobre el hijo, luego izquierda |

Cada rotación actualiza las alturas de los dos nodos que mueve (`actualizarAltura`).

![Reporte del AVL](img/avl.png)

## 9. Árbol Binario de Búsqueda (artistas)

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


**Edición de perfil.** El artista puede cambiar nombre, correo y contraseña. El ID no cambia, porque es la
llave del árbol: así el nodo se queda en su lugar.

## 10. Lista de Listas (carteras)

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

En el reporte las obras se colorean por estado: celeste pendiente, verde aceptada, rojo rechazada, amarillo publicada, azul vendida y gris eliminada.

![Reporte de la Lista de Listas](img/lista_de_listas.png)


## 11. Matriz Dispersa Ortogonal (lienzos)

Archivos: `src/estructuras/MatrizDispersa.h/.cpp`.

- `NodoPixel`: `fila` (Y), `columna` (X), `color` (`#RRGGBB`) y cuatro punteros: `arriba`,
  `abajo`, `izquierda` y `derecha`.
- `NodoCabecera`: dos listas doblemente enlazadas y ordenadas, una de filas y otra de columnas.
  Su puntero `acceso` apunta al primer píxel de esa fila o columna y `ultimo` al último.
- Con `ultimo`, un píxel que va al final de su fila y de su columna se enlaza sin recorrerlas.
  Los archivos JSON traen los píxeles en orden, así que casi todas las inserciones son así: el
  lienzo de 460×636 (292 560 píxeles) se importa en unos 2 s en lugar de 11 s.
- Solo existen cabeceras de filas o columnas con al menos un píxel. Al eliminar el último píxel
  de una fila o columna, su cabecera también se elimina. Así la memoria es proporcional a los
  píxeles coloreados, no al tamaño del lienzo.

| Operación | Complejidad | Descripción |
|---|---|---|
| `insertar(fila, columna, color)` | O(F + C) | Crea las cabeceras que falten y enlaza el nodo en orden en su fila y su columna. Si va al final de ambas, el enlace es directo con `ultimo`. Si la celda existe, sobrescribe el color (así se aplican las capas) |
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
- Las coordenadas no tienen máximo. Si la cuadrícula completa pasa de 90 000 celdas
  (`LIMITE_CUADRICULA`, 300×300), el reporte solo dibuja las filas y columnas que tienen
  cabecera, es decir, las que tienen píxeles. Así un píxel en (1000, 3) no obliga a dibujar
  mil filas vacías.
- Si aun así quedan más de 90 000 celdas (un lienzo grande y lleno), cientos de miles de nodos
  congelarían a `dot`. En ese caso el reporte se dibuja con `generarDotTabla`: un solo nodo con
  una tabla HTML de Graphviz, donde cada `<TD>` es una celda de 2×2 puntos con el color del
  píxel o en blanco. Sigue siendo motor `dot`, pero solo tiene que acomodar un nodo. Cada fila
  se recorre por su lista de píxeles, así cada píxel se visita una sola vez.

| Lienzo | Tiempo del reporte |
|---|---|
| Chico (corazón, 9×8) | menos de 0,1 s |
| 160×160 (25 600 celdas) | unos 14 s (PNG y SVG) |
| 460×636 lleno (292 560 celdas, `capas_AOT.json`, como tabla) | unos 3 s |

![Reporte del lienzo (cuadrícula)](img/matriz.png)


## 12. Flujos principales

**Estados de una obra**

```
Pendiente ──rechazar──▶ Rechazado (definitivo)
    │
 aceptar
    ▼
Aceptado ──publicar──▶ Publicado ──comprar───▶ Vendido
                            └─────eliminar──▶ Eliminado
```

**Publicar** (`Sistema::publicarObra`): valida que la obra sea del artista y esté *Aceptada*, que el
precio sea mayor que 0 y que el departamento esté en el grafo. Luego crea la `Publicacion` y la inserta
en el Árbol B.

**Comprar** (`Sistema::comprarObra`):

1. Busca al cliente en la Tabla Hash.
2. `cotizarEnvio`: verifica que la obra siga publicada y que el destino exista en el grafo, y ejecuta
   Dijkstra. Si no hay camino, la compra no se hace.
3. Agrega la `Compra`, con su ruta, a la lista del cliente.
4. Saca la obra del Árbol B y la deja como *Vendido* en la cartera del artista.
5. Inserta en el AVL el estado `vendida: de … a …`.

**Eliminar un artista**: sus obras publicadas salen primero del Árbol B y quedan registradas en el AVL;
después se liberan su cartera y su nodo del BST. Las compras no se pierden, porque guardan su propia
copia de los datos.

## 13. Archivos de entrada

**Clientes (`.json`)**

```json
[ { "dpi": "1234567890101", "nombre": "Jens Pablo", "password": "sisaleedd2026" } ]
```

Se valida que estén los tres campos, que el DPI solo tenga dígitos y que no se repita. No se exige un
largo exacto. También se acepta `contrasena` en lugar de `password`.

**Rutas (`.txt`)**, una por línea:

```
Guatemala, Petén, 200
Petén, Sololá, 125
```

Se rechazan las líneas con campos faltantes, distancias que no son número, cero o negativas, y rutas de
un departamento a sí mismo. Las líneas vacías se ignoran. Si el archivo está guardado en ANSI (Bloc de
notas), la interfaz lo convierte para no perder las tildes.

En las cargas masivas un registro con error no detiene a los demás: al final se muestra cuántos
entraron y por qué se rechazó cada uno. Los formatos de artistas y lienzos son los de la Fase 1.

## 14. Reportes con Graphviz

Cada estructura arma su texto DOT en C++ y `Graphviz::exportar` ejecuta `dot`. Los archivos quedan en
`reportes/`.

| Reporte | Función | Archivo |
|---|---|---|
| Árbol B | `ArbolB::generarDot` | `arbol_b` |
| Tabla Hash | `TablaHash::generarDot` | `tabla_hash` |
| Grafo | `Grafo::generarDot(nullptr)` | `grafo` |
| Ruta óptima | `Grafo::generarDot(ruta)` | `ruta_<id de compra>` |
| Lista de adyacencia | `Grafo::generarDotAdyacencia` | `lista_adyacencia` |
| AVL | `ArbolAVL::generarDot` | `avl` |
| BST con semáforo | `ArbolBST::generarDot` | `bst` |
| Lista de Listas | `ListaDeListas::generarDot` | `lista_de_listas` |
| Lienzo | `MatrizDispersa::generarDot` | `matriz_<id de obra>` |

Las miniaturas del Marketplace no son reportes: `ImagenBmp` recorre la matriz dispersa y arma una
imagen BMP de un punto por píxel.

## 15. Servidor e interfaz web

El servidor HTTP está hecho con los sockets del sistema operativo y solo escucha en `127.0.0.1`. Al
iniciar sesión se entrega un token que el navegador envía en cada petición; cada ruta valida el rol.
Rutas nuevas de esta fase:

| Método y ruta | Rol | Qué hace |
|---|---|---|
| `GET /api/clientes` | Admin | Clientes, métricas y distribución por cubo |
| `POST /api/clientes` | Admin | Registra un cliente |
| `POST /api/clientes/carga` | Admin | Carga masiva JSON |
| `POST /api/clientes/{dpi}/estado` | Admin | Activa, bloquea o inhabilita |
| `GET /api/rutas` | Todos | Departamentos y rutas |
| `POST /api/rutas` | Admin | Ruta manual |
| `POST /api/rutas/carga` | Admin | Carga masiva .txt |
| `POST /api/obras/{id}/publicar` | Artista | Publica con precio y departamento |
| `GET /api/obras/{id}/miniatura` | Todos | Imagen del lienzo |
| `GET` y `POST /api/perfil` | Artista | Consulta y edita el perfil |
| `GET /api/marketplace?min=&max=` | Todos | Búsqueda por rango en el Árbol B |
| `DELETE /api/marketplace/{id}` | Admin | Elimina una publicación |
| `GET /api/marketplace/{id}/envio?destino=` | Cliente | Calcula la ruta de entrega |
| `GET /api/auditoria` | Admin | Auditoría del Árbol B |
| `GET` y `POST /api/compras` | Cliente | Lista sus compras o compra una obra |
| `GET /api/reportes/{tipo}` | Según tipo | Nuevos: `hash`, `arbolb`, `grafo`, `adyacencia`, `ruta?compra=` |

## 16. Pruebas

`pruebas/main_pruebas.cpp` prueba las estructuras y los flujos sin interfaz:

- **Tabla Hash**: más de 20 000 clientes; todos se encuentran después de cada rehash.
- **Árbol B**: 3000 inserciones y 6000 intentos de eliminación al azar, con `validar()` después de cada uno.
- **Dijkstra**: en 200 grafos al azar, sus distancias coinciden con las de Floyd-Warshall.
- **Flujos**: publicar, comprar, eliminar, bloquear y editar perfil, con sus casos de error.

```text
== Tabla Hash ==
  [OK]    13 clientes en 13 cubos (carga = 1)
  [OK]    Conteo de colisiones
  [OK]    DPI repetido rechazado
  [OK]    Con 14 clientes crece a 29 cubos
  [OK]    20 014 clientes: todos se encuentran
  [OK]    Cadena mas larga = 3, carga = 0.59
  [OK]    DPI inexistente devuelve nullptr
== Arbol B (orden 5) ==
  [OK]    La quinta clave divide la raiz y sube la del medio
  [OK]    3000 inserciones: siempre valido
  [OK]    Altura = 6
  [OK]    Rango [100, 120]: 152 obras en orden
  [OK]    El rango visita 69 de 1160 nodos
  [OK]    6000 eliminaciones al azar: siempre valido (quedan 402)
  [OK]    Solo se encuentran las que no se eliminaron
  [OK]    Se puede vaciar por completo
== Grafo y Dijkstra ==
  [OK]    Ruta mas corta con escala: 425 km (sin importar tildes ni mayusculas)
  [OK]    Es dirigido: de regreso no hay ruta
  [OK]    Ruta repetida actualiza la distancia
  [OK]    Ahora conviene la ruta directa: 400 km
  [OK]    Mismo departamento: 0 km
  [OK]    200 grafos al azar: mismas distancias que Floyd-Warshall
== Cargas masivas ==
  [OK]    7 artistas en el BST
  [OK]    12 clientes en la Tabla Hash
  [OK]    20 rutas en el grafo
  [OK]    11 departamentos
  [OK]    Clientes con errores: 2 validos
Registro 2: El DPI 1111111110101 ya existe.
Registro 3: El DPI "12345ABC" solo puede tener digitos.
Registro 4: Falta el campo "password"
Registro 5: DPI, nombre y contrasena son obligatorios.
  [OK]    Rutas con errores: 2 validas
Linea 2: La distancia debe ser mayor que 0.
Linea 3: Se esperaba: origen, destino, distancia.
Linea 4: El origen y el destino no pueden ser el mismo departamento.
Linea 5: La distancia "treinta" no es un numero.
Linea 6: La distancia debe ser mayor que 0.
  [OK]    Las lineas con error no crean departamentos
  [OK]    Tildes escritas como \u00e9
  [OK]    Emoji escrito como \ud83c\udfa8
  [OK]    JSON con 300 000 corchetes: JSON invalido (posicion 100): demasiados niveles anidados
== Sesion ==
  [OK]    Administrador
  [OK]    Artista por correo (BST)
  [OK]    Cliente por DPI (Tabla Hash)
  [OK]    Contrasena incorrecta
  [OK]    Cuenta bloqueada: Su cuenta esta bloqueada. Comuniquese con el administrador.
  [OK]    Cuenta activada de nuevo
== Publicar en el Marketplace ==
  [OK]    Una obra pendiente no se publica
  [OK]    Una obra rechazada no se publica
  [OK]    El rechazo es definitivo
  [OK]    Precio 0 rechazado
  [OK]    Departamento fuera de las rutas rechazado
  [OK]    Un artista no publica obras de otro
  [OK]    Publicacion correcta
  [OK]    No se publica dos veces
  [OK]    17 obras en el Arbol B
Nivel 0: [15.00 | 20.00 | 25.00 | 27.50]
Nivel 1: [9.99 | 12.00] [17.50 | 18.00] [22.50 | 23.00 | 24.00] [25.00 | 26.00] [28.00 | 30.00 | 45.00 | 60.00]
  [OK]    reportes/arbol_b.png
== Comprar ==
  [OK]    Fuera de cobertura: no hay una ruta desde Guatemala hasta Huehuetenango. Actualice su direccion o busque otra obra.
  [OK]    Fuera del radar: "Belice" no esta en las rutas cargadas. Actualice su direccion o busque otra obra.
  [OK]    Compra enviada por Guatemala -> Sololá -> Petén
  [OK]    La obra sale del Arbol B
  [OK]    La obra queda como Vendido en la cartera
  [OK]    AVL: vendida: de Jens Pablo a Alejandra González
  [OK]    No se vende dos veces: La obra ya no esta disponible.
  [OK]    reportes/ruta_optima.png
== Administrador elimina ==
  [OK]    Publicacion eliminada
  [OK]    AVL actualizado
  [OK]    La obra eliminada no se vuelve a publicar
  [OK]    El nombre nuevo del artista se ve en el catalogo
  [OK]    Perfil: correo de otro artista rechazado
  [OK]    Al eliminar un artista sus 4 publicaciones salen del Arbol B
== Reportes ==
  [OK]    reportes/tabla_hash.png
  [OK]    reportes/grafo.png
  [OK]    reportes/lista_adyacencia.png
  [OK]    reportes/avl.png
  [OK]    reportes/bst.png
  [OK]    reportes/lista_de_listas.png
  [OK]    reportes/matriz.png

Todas las pruebas pasaron.
```

## 17. Decisiones de diseño

Puntos que el enunciado no define o deja abiertos:

1. **Orden para publicar.** El administrador aprueba la obra y después el artista la publica con su
   precio. La evaluación es definitiva: no se puede evaluar dos veces.
2. **Un solo campo para iniciar sesión.** Si tiene solo dígitos es un DPI (Tabla Hash); si no, es un
   correo (administrador o BST).
3. **Bloqueada e inhabilitada** son dos estados distintos con su propio mensaje; ambos impiden entrar.
4. **Obra eliminada por el administrador.** Sigue en la cartera del artista como *Eliminado* y no se puede
   volver a publicar.
5. **Mismo departamento de origen y destino**: la ruta mide 0 km y la compra es válida.
6. **La ruta se guarda con la compra.** Si las distancias cambian después, el total de la compra no cambia.
7. **Precios en dólares**, como en el reporte de ejemplo, redondeados a centavos.
8. **Sin persistencia.** Los datos viven en memoria y se pierden al cerrar el programa.
9. **Contraseñas en texto plano**, porque así vienen en los archivos de carga.
