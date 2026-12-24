# Manual de Usuario · PixelCanvas Pro (Fase 2)

## Índice

1. [Arranque](#1-arranque)
2. [Iniciar sesión](#2-iniciar-sesión)
3. [Administrador](#3-administrador)
4. [Artista](#4-artista)
5. [Cliente](#5-cliente)
6. [Visor de gráficos](#6-visor-de-gráficos)
7. [Mensajes frecuentes](#7-mensajes-frecuentes)

---

PixelCanvas Pro es una tienda de Pixel Art. Los **artistas** suben y venden sus obras, el
**administrador** las revisa y supervisa la tienda, y los **clientes** las compran y ven por dónde se
les envían.

## 1. Arranque

1. Compile el programa como indica el `README.md`.
2. Abra una terminal en la carpeta `EDD_Fase2` y ejecute `.\build\PixelCanvasPro.exe`.
3. Abra **http://localhost:8080** en el navegador.

Deje la terminal abierta. Al cerrarla, los datos se borran y hay que cargarlos otra vez.

**Orden recomendado la primera vez:** el administrador carga artistas, clientes y rutas → el artista
importa obras → el administrador las acepta → el artista las publica → el cliente compra.

## 2. Iniciar sesión

![Inicio de sesión](img/01_login.png)

| Rol | Qué escribir en "Correo o DPI" |
|---|---|
| Administrador | `pixeladmin@pixelart.org` (contraseña `VD2026`) |
| Artista | Su correo |
| Cliente | Su DPI, solo números |

Un artista nuevo puede crear su cuenta en **Registrarse como artista**. A los clientes los agrega el
administrador.

## 3. Administrador

### 3.1 Artistas

![Artistas](img/02_admin_artistas.png)

- **Carga masiva (JSON)**: elija el archivo, por ejemplo `datos/usuarios.json`. Un aviso arriba a la
  derecha dice cuántos entraron y cuáles se rechazaron.
- **Registrar artista**, **Buscar** por ID y **Eliminar seleccionado**. Al eliminar un artista también
  salen del Marketplace sus obras.

### 3.2 Clientes

![Clientes](img/03_admin_clientes.png)

- **Carga masiva (JSON)**: por ejemplo `datos/clientes.json`.
- Las cajas de arriba muestran las métricas de la Tabla Hash. En **Clientes por cubo**, el gris es un cubo
  vacío, el verde tiene un cliente y el naranja tiene colisiones.
- Para cambiar una cuenta, haga clic en el cliente y presione **Bloquear**, **Inhabilitar** o
  **Activar**. Un cliente bloqueado o inhabilitado no puede entrar.

### 3.3 Gestión de obras

![Gestión de obras](img/05_admin_obras.png)

Haga clic en una obra, revísela con **Ver lienzo** y presione **Aceptar** o **Rechazar**. La decisión es
definitiva.

### 3.4 Marketplace

![Marketplace del administrador](img/15_admin_marketplace.png)

Muestra todas las obras a la venta con su imagen, artista, departamento de origen y precio. **Eliminar**
quita la obra del catálogo. Al final de la página está la auditoría del Árbol B.

![Auditoría del Árbol B](img/16_admin_auditoria.png)

### 3.5 Red vial

![Red vial](img/04_admin_red_vial.png)

- **Carga masiva (.txt)**: una ruta por línea con el formato `origen, destino, distancia`. Hay un
  ejemplo en `datos/rutas.txt`.
- **Agregar ruta**: escriba origen, destino y kilómetros. Las rutas son de un solo sentido; para el
  regreso agregue otra.

### 3.6 Reportes y recorridos

![Reportes](img/17_admin_reportes.png)

Cada **Generar Grafico** dibuja una estructura con los datos de ese momento.

![Árbol B](img/18_reporte_arbol_b.png)

![Tabla Hash](img/19_reporte_tabla_hash.png)

![Grafo](img/20_reporte_grafo.png)

![Lista de adyacencia](img/21_reporte_adyacencia.png)

![AVL con obras vendidas y eliminadas](img/22_reporte_avl.png)

En el AVL, verde es aceptada, rojo rechazada, azul vendida y gris eliminada por el administrador. La
pestaña **Recorridos** muestra preorden, inorden y postorden del BST y del AVL.

## 4. Artista

### 4.1 Importar una obra

Presione **Importar obra (JSON)**, elija un lienzo (hay varios en `datos/lienzos/`) y escriba el título. La
obra queda *Pendiente* hasta que el administrador la revise.

![Galería del artista](img/06_artista_galeria.png)

### 4.2 Publicar en el Marketplace

1. Haga clic en una obra con estado **Aceptado**.
2. Presione **Publicar en el Marketplace**.
3. Escriba el precio, elija el departamento desde donde la envía y presione **Aceptar**.

![Publicar una obra](img/07_artista_publicar.png)

La obra pasa a *Publicado* y los clientes ya la pueden ver. Cuando alguien la compra, cambia a *Vendido*.

### 4.3 Editar perfil

Presione **Editar perfil** para cambiar nombre, correo o contraseña. Si deja la contraseña vacía, se
conserva la actual.

![Editar perfil](img/08_artista_perfil.png)

## 5. Cliente

### 5.1 Buscar obras

![Marketplace del cliente](img/09_cliente_marketplace.png)

Las obras aparecen de la más barata a la más cara. Escriba un precio mínimo, un máximo o ambos y presione
**Buscar**. **Ver todo** quita el filtro.

![Búsqueda por rango de precios](img/10_cliente_rango.png)

### 5.2 Comprar

1. Presione **Comprar** en la obra.
2. Escriba su departamento y presione **Calcular ruta de entrega**.
3. Revise la ruta y la distancia, y presione **Confirmar compra**.

![Ruta calculada](img/12_cliente_ruta.png)

Si no hay camino hasta su departamento aparece *Fuera de cobertura*. Pruebe otra dirección u otra obra.

![Sin cobertura](img/11_cliente_sin_cobertura.png)

Al confirmar se abre el mapa con la ruta resaltada en naranja.

![Ruta de entrega](img/13_cliente_reporte_ruta.png)

### 5.3 Mis compras

Aquí están todas sus compras. Seleccione una y presione **Ver ruta de entrega** o **Ver lienzo**.

![Mis compras](img/14_cliente_compras.png)

## 6. Visor de gráficos

**Acercar +** y **Alejar −** cambian el zoom, **Descargar PNG** guarda la imagen y **Cerrar** (o la tecla
Esc) regresa a la pantalla anterior.

## 7. Mensajes frecuentes

| Mensaje | Qué hacer |
|---|---|
| *Su cuenta esta bloqueada* / *inhabilitada* | Comuníquese con el administrador |
| *No existe un cliente con ese DPI* | Revise el número; el administrador debe cargar a los clientes primero |
| *Fuera de cobertura* | No hay ruta desde el origen de la obra: use otra dirección u otra obra |
| *Fuera del radar* | Ese departamento no está en las rutas cargadas |
| *La obra ya no esta disponible* | Otro cliente la compró o el administrador la eliminó |
| *Solo se publican obras con estado Aceptado* | Espere a que el administrador la revise |
| *El administrador todavía no ha cargado las rutas* | Sin rutas no se puede elegir el departamento de origen |
| *La distancia debe ser mayor que 0* | Corrija la distancia de la ruta |
| *No se pudo ejecutar Graphviz* | Instale Graphviz, agréguelo al PATH y reinicie el programa |

![Cuenta bloqueada](img/23_cuenta_bloqueada.png)
