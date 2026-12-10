# Manual de Usuario · PixelCanvas Pro (Fase 1)

> Las capturas de `documentación/img/` se generaron con los archivos de prueba del proyecto.
> Puede reemplazarlas por capturas propias con el mismo nombre.

## Índice

1. [¿Qué es PixelCanvas Pro?](#1-qué-es-pixelcanvas-pro)
2. [Instalación y arranque](#2-instalación-y-arranque)
3. [Inicio de sesión y registro](#3-inicio-de-sesión-y-registro)
4. [Panel del artista](#4-panel-del-artista)
5. [Panel del administrador](#5-panel-del-administrador)
6. [Visor de gráficos](#6-visor-de-gráficos)
7. [Formato de los archivos JSON](#7-formato-de-los-archivos-json)
8. [Mensajes de error frecuentes](#8-mensajes-de-error-frecuentes)

---

## 1. ¿Qué es PixelCanvas Pro?

PixelCanvas Pro es una galería de Pixel Art. Los **artistas** suben sus obras (lienzos de
píxeles) y el **administrador** las revisa para aceptarlas o rechazarlas. Cada vista tiene
botones **Generar Grafico** que dibujan cómo están guardados los datos.

## 2. Instalación y arranque

Necesita tener instalado Graphviz y un navegador (Chrome, Edge o Firefox). Los pasos de
compilación están en el `README.md` y en el manual técnico.

1. Abra una terminal en la carpeta `EDD_Fase1` y ejecute:

   ```bash
   ./build/PixelCanvasPro
   ```

   En Windows, ejecute `build\PixelCanvasPro.exe` desde la carpeta `EDD_Fase1`.
2. La terminal muestra *"PixelCanvas Pro listo en http://localhost:8080"*.
3. Abra **http://localhost:8080** en el navegador.

Deje la terminal abierta mientras usa la aplicación; para detenerla presione **Ctrl+C**. Si el
puerto 8080 está ocupado, use otro: `./build/PixelCanvasPro 8081` y abra
`http://localhost:8081`.

> Los datos viven en la memoria del programa. Si detiene el programa se borran, aunque la página
> siga abierta: recargue la página e inicie sesión de nuevo.
>
> Si Graphviz no está instalado, la aplicación funciona, pero los botones **Generar Grafico**
> mostrarán un aviso.

## 3. Inicio de sesión y registro

Al abrir la página aparece la pantalla de acceso con dos pestañas.

![Ventana de acceso](img/01_login.png)

### Iniciar sesión

1. Escriba su **correo** y su **contraseña**.
2. Presione **Iniciar sesión** (o Enter).
3. Se abre el panel que corresponde a su rol. Si los datos no son válidos, aparece un mensaje en
   rojo debajo del botón.

Credenciales del administrador:

| Correo | Contraseña |
|---|---|
| `pixeladmin@pixelart.org` | `VD2026` |

![Error de inicio de sesión](img/02_login_error.png)

### Registrarse como artista

1. Abra la pestaña **Registrarse**.
2. Complete **Nombre**, **Correo** y **Contraseña** (obligatorios).
3. El **ID** es opcional: si lo deja vacío, el sistema asigna el siguiente libre.
4. Presione **Registrarme**. Si todo está bien aparece *"Registro exitoso. Ya puede iniciar
   sesión."* en verde y su correo queda escrito en la pestaña de inicio de sesión.

![Registro](img/03_registro.png)

## 4. Panel del artista

El panel del artista muestra arriba su nombre, su cantidad de obras y su color de semáforo, y
debajo su galería (tabla de obras). Para trabajar con una obra, haga clic en su fila.

![Panel del artista](img/04_artista_panel.png)

| Columna | Significado |
|---|---|
| ID | Código de la obra, por ejemplo `ART-001` |
| Título | Nombre de la obra |
| Estado | *Pendiente*, *Aceptado* o *Rechazado* |
| Píxeles | Cantidad de píxeles coloreados del lienzo |

**Semáforo:** amarillo con 0 a 2 obras, azul con 3 a 5 y verde con 6 o más.

### Importar una obra

1. Presione **Importar obra (JSON)** y elija un archivo de lienzo (por ejemplo
   `pruebas/ArchivoCapas_1.json`).
2. Escriba el título (se propone el nombre del archivo) y presione *Aceptar*.
3. La obra aparece en la tabla con estado *Pendiente*. Si el archivo tiene un error, se muestra
   el motivo y la obra no se crea.

![Importar obra](img/05_nueva_obra.png)

Si dos capas pintan la misma celda, gana la de mayor `id_capa`. Si una celda se repite dentro de
la misma capa, gana el último color del archivo.

### Exportar un diseño

Seleccione una obra y presione **Exportar diseño (JSON)**. El navegador descarga un archivo con
el lienzo combinado en una sola capa.

### Eliminar una obra

Seleccione una obra *Pendiente*, presione **Eliminar** y confirme. Las obras que ya fueron
aceptadas o rechazadas no se pueden eliminar.

### Gráficos del artista

Junto a cada opción hay un botón **Generar Grafico**:

| Opción | Qué muestra | Requiere obra seleccionada |
|---|---|---|
| Lienzo de la obra seleccionada (Matriz Dispersa) | El dibujo en una cuadrícula con coordenadas X/Y | Sí |
| Mi cartera (Lista de Listas) | Sus obras enlazadas, coloreadas por estado | No |

![Gráfico de la cartera](img/06_artista_cartera.png)

![Gráfico del lienzo](img/07_artista_grafico_lienzo.png)

Presione **Cerrar sesión** para volver a la pantalla de acceso.

## 5. Panel del administrador

El panel tiene cuatro pestañas y un botón **Cerrar sesión**.

### 5.1 Gestión de usuarios

![Gestión de usuarios](img/08_admin_usuarios.png)

La tabla muestra ID, nombre, correo, cantidad de obras y semáforo de cada artista.

| Botón | Qué hace |
|---|---|
| **Buscar** | Escriba un ID en el cuadro y presione *Buscar*; se selecciona el usuario o aparece un aviso si no existe |
| **Registrar usuario** | Abre un formulario con ID (opcional), nombre, correo y contraseña |
| **Carga masiva (JSON)** | Pide un archivo de usuarios (ver sección 7) y muestra abajo cuántos se cargaron y cuáles se rechazaron |
| **Eliminar seleccionado** | Elimina el usuario seleccionado, sus obras y sus lienzos, después de confirmar |
| **Generar Grafico** | Dibuja el árbol de usuarios con los colores del semáforo |

![Carga masiva](img/09_admin_carga_masiva.png)

### 5.2 Gestión de obras

La tabla lista las obras de todos los artistas con ID, título, artista, estado y píxeles.

1. Haga clic en una obra de la tabla.
2. Presione **Ver lienzo** para revisar el dibujo.
3. Presione **Aceptar** (verde) o **Rechazar** (rojo).

La obra cambia de estado, sigue en la cartera del artista y queda registrada en la bitácora.
Si evalúa otra vez la misma obra, la bitácora se actualiza con el nuevo resultado.

![Gestión de obras](img/10_admin_obras.png)

### 5.3 Reportes

Cada fila tiene un botón **Generar Grafico**:

| Reporte | Qué muestra |
|---|---|
| Árbol Binario de Búsqueda | Usuarios ordenados por ID con el color del semáforo |
| Árbol AVL | Obras evaluadas con ID, nombre y factor de equilibrio; verde aceptadas, rojo rechazadas |
| Lista de Listas | Las carteras de todos los artistas y sus obras |

Las imágenes también se guardan en la carpeta `reportes/`.

![Reportes](img/11_admin_reportes.png)

![Reporte AVL](img/12_admin_grafico_avl.png)

### 5.4 Recorridos

Elija **BST de usuarios** o **AVL de bitácora** en la lista desplegable para ver sus recorridos
preorden, inorden y postorden.

![Recorridos](img/13_admin_recorridos.png)

## 6. Visor de gráficos

Cada botón **Generar Grafico** abre el visor:

| Botón | Qué hace |
|---|---|
| **Acercar +** / **Alejar −** | Cambia el zoom. Los gráficos anchos se abren ajustados al ancho |
| **Descargar PNG** | Descarga la imagen PNG generada por Graphviz |
| **Cerrar** | Cierra el visor (también con la tecla Esc) |

La ruta del archivo generado (`reportes/...png`) aparece en el título del visor.

![Visor de gráficos](img/14_visor.png)

## 7. Formato de los archivos JSON

**Usuarios (carga masiva)**, ejemplo en `datos/usuarios.json`:

```json
[
  { "id": 180, "nombre": "Jens Pablo", "correo": "jens@example.com", "contrasena": "12345" }
]
```

**Lienzo**, ejemplo en `datos/lienzo_corazon.json`:

```json
[
  {
    "id_capa": 1,
    "pixeles": [
      { "fila": 0, "columna": 2, "color": "#FF0000" }
    ]
  }
]
```

- `fila` es la coordenada Y y `columna` la X; ambas van de 0 a 299 (lienzo máximo de 300×300).
- `color` va en formato `#RRGGBB` (por ejemplo `#FF0000`); cualquier otro texto se rechaza.
- El lienzo debe tener al menos un píxel.
- Puede haber varias capas; la de mayor `id_capa` queda encima.

## 8. Mensajes de error frecuentes

| Mensaje | Causa | Solución |
|---|---|---|
| *No existe un usuario con ese correo.* | El correo no está registrado | Revise el correo o regístrese |
| *Contrasena incorrecta.* | La contraseña no coincide | Vuelva a escribirla |
| *Nombre, correo y contrasena son obligatorios.* | Falta un campo al registrarse | Complete todos los campos |
| *El correo "…" no es valido.* | Formato de correo incorrecto | Use un correo como `nombre@dominio.com` |
| *El correo "…" ya esta registrado.* | Otro usuario usa ese correo | Use otro correo |
| *El ID … ya existe.* | ID repetido | Deje el ID en *Automático* o use otro |
| *Coordenadas negativas no permitidas.* | El lienzo tiene `fila` o `columna` menores que 0 | Corrija el archivo JSON |
| *Coordenada fuera del lienzo...* | Hay una `fila` o `columna` de 300 o más | Corrija el archivo JSON |
| *Color invalido...* | Un `color` no tiene el formato `#RRGGBB` | Corrija el archivo JSON |
| *El lienzo no tiene pixeles.* | El archivo no trae ningún píxel | Agregue al menos un píxel |
| *El ID debe ser un entero positivo.* | En la carga masiva, un `id` es 0 o negativo | Corrija el archivo JSON |
| *No se pudo ejecutar Graphviz…* | Graphviz no está instalado o no está en el PATH | Instale Graphviz y reinicie el programa |
| *La sesión terminó. Inicie sesión de nuevo.* | Se reinició el programa o el administrador eliminó su usuario | Vuelva a iniciar sesión (y a cargar los datos si el programa se reinició) |
| La página no abre | El programa no está corriendo o usa otro puerto | Ejecute `PixelCanvasPro` y abra la dirección que muestra la terminal |
