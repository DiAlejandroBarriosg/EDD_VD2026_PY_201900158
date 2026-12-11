# Archivos JSON de prueba

Todos siguen el formato del enunciado (sección "Carga Masiva de Usuarios" y "Creación y Edición de Pixel Art").
Se probaron contra el lector del código (`Sistema::cargarUsuariosJson` y `Sistema::cargarLienzoJson`).

## Usuarios (carga masiva del Administrador)

| Archivo | Contenido | Resultado esperado |
|---|---|---|
| `usuarios_carga_masiva.json` | 20 usuarios válidos | 20 insertados en el BST, sin errores |
| `usuarios_19.json` | Los primeros 19 usuarios del archivo anterior (cantidad pedida para carné par) | 19 insertados en el BST, sin errores |
| `usuarios_con_errores.json` | 10 registros, 8 con error a propósito | 2 insertados (1001 y 1008), 8 errores reportados |

Errores incluidos en `usuarios_con_errores.json`: ID duplicado (reg. 2), correo duplicado (3), correo sin `@` (4),
correo sin punto en el dominio (5), falta `contrasena` (6), nombre vacío (7), `id` como texto (8),
correo del administrador (10). El registro 9 tiene la contraseña como número (`12345`) y se acepta.

Credenciales de prueba: la contraseña de cada usuario es las 3 primeras letras del nombre + su ID,
por ejemplo `jens.pablo@example.com` / `jen500`.

## Lienzos (importar obra del Artista)

| Archivo | Contenido | Resultado esperado |
|---|---|---|
| `ArchivoCapas_1.json` | Archivo de prueba del estudiante: corazón de 1 capa, 48 entradas; (2,2), (2,3) y (3,2) se repiten en `#FF9999` | 45 píxeles; las celdas repetidas quedan en `#FF9999` (gana la última) |
| `ArchivoCapas_2.json` | Archivo de prueba del curso: 160×160, 1 capa, 16 290 píxeles, 5 colores | Carga sin errores; el reporte tarda unos 14 s |
| `ArchivoCapas_3.json` | Archivo de prueba del curso: 160×160, 1 capa, 25 600 píxeles (lienzo lleno), 48 colores | Carga sin errores; el reporte tarda unos 14 s |
| `lienzo_minimo.json` | Exactamente el ejemplo del enunciado: 1 capa, 1 píxel en (0,2) | Carga sin errores |
| `lienzo_carita.json` | Carita 16x16 en 3 capas: relleno, borde, ojos y boca (180 + 40 + 20 píxeles) | Carga sin errores; el borde y los ojos tapan el relleno |
| `lienzo_capas_superpuestas.json` | Capas en desorden (3, 1, 2) sobre la misma zona | (0,0) rojo, (1,1) verde, (2,2) azul |
| `lienzo_disperso.json` | 5 píxeles en las esquinas y el centro de un área 50x50 | Matriz con muy pocos nodos; útil para el reporte Graphviz |
| `lienzo_error_coordenada_negativa.json` | Un píxel con `fila: -1` | Error "Coordenadas negativas no permitidas." |
| `lienzo_error_sin_pixeles.json` | Capa sin arreglo `pixeles` | Error "Una capa no tiene arreglo \"pixeles\"." |

## Supuestos (no los define el enunciado)

- **[SUPUESTO] Orden de capas:** si dos capas pintan la misma celda, gana la de `id_capa` mayor, sin importar el orden en el archivo. Es lo que hace el código actual.
- **[SUPUESTO] Coordenadas:** empiezan en 0 (el ejemplo del enunciado usa `fila: 0`) y no pueden ser negativas. El máximo es 299 por eje (lienzo de 300×300), para que el reporte de Graphviz no se congele.
- **[SUPUESTO] Color:** texto hexadecimal `#RRGGBB` en mayúsculas, como en el ejemplo. El código rechaza cualquier color que no tenga ese formato (mayúsculas o minúsculas).
- **[SUPUESTO] Validación de correo:** debe tener `@` y un punto después de la `@`. Es la regla del código, el enunciado no la define.
- **[SUPUESTO] Contraseña numérica:** el lector acepta `"contrasena": 12345` sin comillas; el enunciado usa texto.
- **[SUPUESTO] Nombres sin tildes:** se evitaron acentos y la `ñ` para no depender de la codificación del archivo.
- **[SUPUESTO] El campo es `contrasena`** (sin ñ), igual que en el ejemplo del enunciado.
