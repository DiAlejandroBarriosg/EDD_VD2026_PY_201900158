/*
 * PixelCanvas Pro - interfaz web.
 * Toda la lógica y las estructuras están en el servidor C++; este archivo solo
 * dibuja la interfaz y llama a la API (/api/...).
 *
 * Estilo: funciones con nombre, ciclos for e if/else explícitos (sin funciones
 * flecha, ternarios ni atajos), para que sea fácil de leer y modificar.
 */
"use strict";

// ---------------------------------------------------------------------------
// Estado de la página
// ---------------------------------------------------------------------------

let sesion = leerSesionGuardada(); // { token, rol, id, nombre } o null

let usuarioSel = null;   // ID del usuario seleccionado (administrador)
let obraSelAdmin = null; // ID de la obra seleccionada (administrador)
let obraSel = null;      // Obra seleccionada en la galería (artista)
let clienteSel = null;   // DPI del cliente seleccionado (administrador)
let compraSel = null;    // Compra seleccionada (cliente)
let obraPorComprar = null; // Obra del diálogo de compra (cliente)

let temporizadorAviso = null;
let zoom = 1;
let anchoNatural = 0;
let resolverDialogo = null; // Función que entrega el resultado del diálogo

// ---------------------------------------------------------------------------
// Utilidades
// ---------------------------------------------------------------------------

/** Devuelve el primer elemento que coincide con el selector CSS. */
function elemento(selector) {
  return document.querySelector(selector);
}

/** Devuelve todos los elementos que coinciden con el selector CSS. */
function elementos(selector) {
  return document.querySelectorAll(selector);
}

function leerSesionGuardada() {
  const texto = sessionStorage.getItem("sesion");
  if (texto === null) {
    return null;
  }
  return JSON.parse(texto);
}

/**
 * Llama a la API del servidor.
 * cuerpo: objeto (se envía como JSON), texto (se envía tal cual) o undefined.
 * comoTexto: true si la respuesta no es JSON (SVG o lienzo exportado).
 */
async function api(metodo, ruta, cuerpo, comoTexto) {
  const opciones = { method: metodo, headers: {} };
  if (sesion !== null) {
    opciones.headers["X-Token"] = sesion.token;
  }
  if (cuerpo !== undefined) {
    if (typeof cuerpo === "string") {
      opciones.body = cuerpo;
    } else {
      opciones.body = JSON.stringify(cuerpo);
    }
    opciones.headers["Content-Type"] = "application/json";
  }

  const respuesta = await fetch(ruta, opciones);

  if (respuesta.status === 401 && sesion !== null) {
    cerrarSesionLocal();
    throw new Error("La sesión terminó. Inicie sesión de nuevo.");
  }
  if (comoTexto === true && respuesta.ok) {
    return await respuesta.text();
  }

  let datos;
  try {
    datos = await respuesta.json();
  } catch (error) {
    datos = { ok: false, error: "Respuesta inválida del servidor." };
  }
  if (!respuesta.ok || datos.ok === false) {
    let mensaje = "Error " + respuesta.status;
    if (datos.error) {
      mensaje = datos.error;
    }
    throw new Error(mensaje);
  }
  return datos;
}

/** Muestra un mensaje abajo de la pantalla. Los errores duran más. */
function aviso(texto, esError) {
  const caja = elemento("#aviso");
  caja.textContent = texto;
  let duracion = 3000;
  if (esError === true) {
    caja.className = "aviso error";
    duracion = 6000;
  } else {
    caja.className = "aviso";
  }
  clearTimeout(temporizadorAviso);
  temporizadorAviso = setTimeout(ocultarAviso, duracion);
}

function ocultarAviso() {
  elemento("#aviso").classList.add("oculto");
}

function mostrarError(error) {
  aviso(error.message, true);
}

/** Lee el archivo elegido en un <input type="file">. Devuelve { nombre, texto }. */
async function leerArchivo(input) {
  const archivo = input.files[0];
  input.value = ""; // Permite volver a elegir el mismo archivo
  if (!archivo) {
    throw new Error("No se eligió archivo.");
  }
  const texto = decodificarTexto(await archivo.arrayBuffer());
  return { nombre: archivo.name, texto: texto };
}

/** Lee el archivo como UTF-8. Si no lo es (Bloc de notas en ANSI), usa la codificación de Windows. */
function decodificarTexto(datos) {
  try {
    return new TextDecoder("utf-8", { fatal: true }).decode(datos);
  } catch (error) {
    return new TextDecoder("windows-1252").decode(datos);
  }
}

/** 25 -> "$25.00" */
function textoPrecio(precio) {
  return "$" + precio.toFixed(2);
}

/** Muestra cuántos registros entraron en una carga masiva y cuáles se rechazaron. */
function avisoCargaMasiva(nombre, respuesta) {
  let texto = nombre + ": " + respuesta.insertados;
  if (respuesta.errores !== "") {
    texto += "\n\nNo insertados:\n" + respuesta.errores;
  }
  // Se muestra como error solo si no se insertó ninguno
  aviso(texto, respuesta.errores !== "" && respuesta.insertados === 0);
}

/** Crea un elemento con texto y clase y lo agrega dentro de "padre". */
function agregarElemento(padre, etiqueta, texto, clase) {
  const nuevo = document.createElement(etiqueta);
  nuevo.textContent = texto;
  if (clase) {
    nuevo.className = clase;
  }
  padre.appendChild(nuevo);
  return nuevo;
}

/** Llena una fila de métricas. datos: lista de { nombre, valor }. */
function mostrarMetricas(contenedor, datos) {
  contenedor.innerHTML = "";
  for (let i = 0; i < datos.length; i++) {
    const caja = agregarElemento(contenedor, "div", "", "metrica");
    agregarElemento(caja, "strong", datos[i].valor);
    agregarElemento(caja, "span", datos[i].nombre);
  }
}

function descargar(nombre, texto) {
  const url = URL.createObjectURL(new Blob([texto], { type: "application/json" }));
  const enlace = document.createElement("a");
  enlace.href = url;
  enlace.download = nombre;
  enlace.click();
  URL.revokeObjectURL(url);
}

/** Cambia por "_" los caracteres que no sirven en un nombre de archivo. */
function nombreDeArchivoSeguro(texto) {
  let resultado = "";
  for (let i = 0; i < texto.length; i++) {
    const c = texto[i];
    const esLetra = (c >= "a" && c <= "z") || (c >= "A" && c <= "Z");
    const esDigito = c >= "0" && c <= "9";
    if (esLetra || esDigito || c === "-" || c === "_" || c === " ") {
      resultado += c;
    } else {
      resultado += "_";
    }
  }
  return resultado;
}

/** Quita la extensión .json del nombre de un archivo, si la tiene. */
function quitarExtensionJson(nombre) {
  if (nombre.toLowerCase().endsWith(".json")) {
    return nombre.substring(0, nombre.length - 5);
  }
  return nombre;
}

function agregarCelda(fila, texto, clase) {
  const td = fila.insertCell();
  td.textContent = texto;
  if (clase) {
    td.className = clase;
  }
  return td;
}

// ---------------------------------------------------------------------------
// Tablas seleccionables
// ---------------------------------------------------------------------------

/**
 * Llena una tabla.
 * - llenarFila(tr, elemento): agrega las celdas de cada fila.
 * - idSeleccionado: ID del elemento que debe quedar marcado.
 * - alSeleccionar(elemento): se llama al hacer clic en una fila.
 */
function llenarTabla(tabla, lista, llenarFila, idSeleccionado, alSeleccionar, textoVacio) {
  const cuerpo = tabla.tBodies[0];
  cuerpo.innerHTML = "";

  if (lista.length === 0) {
    const td = cuerpo.insertRow().insertCell();
    td.colSpan = tabla.tHead.rows[0].cells.length;
    td.className = "vacio";
    td.textContent = textoVacio;
    return;
  }

  // La tabla guarda sus datos para que el clic sepa qué elemento se eligió
  tabla.listaElementos = lista;
  tabla.alSeleccionar = alSeleccionar;

  for (let i = 0; i < lista.length; i++) {
    const tr = cuerpo.insertRow();
    tr.dataset.indice = i;
    llenarFila(tr, lista[i]);
    tr.addEventListener("click", alHacerClicEnFila);
    if (lista[i].id === idSeleccionado) {
      tr.classList.add("seleccionada");
    }
  }
}

function alHacerClicEnFila(evento) {
  const fila = evento.currentTarget;
  const cuerpo = fila.parentElement;
  const tabla = cuerpo.parentElement;

  const filas = cuerpo.querySelectorAll("tr");
  for (let i = 0; i < filas.length; i++) {
    filas[i].classList.remove("seleccionada");
  }
  fila.classList.add("seleccionada");

  const indice = Number(fila.dataset.indice);
  tabla.alSeleccionar(tabla.listaElementos[indice]);
}

/** Devuelve true si algún elemento de la lista tiene ese ID. */
function existeId(lista, id) {
  for (let i = 0; i < lista.length; i++) {
    if (lista[i].id === id) {
      return true;
    }
  }
  return false;
}

// ---------------------------------------------------------------------------
// Diálogo con campos de texto
// ---------------------------------------------------------------------------

/**
 * Abre el diálogo con los campos indicados y espera a que se cierre.
 * Devuelve un objeto { nombreCampo: valor } o null si se canceló.
 */
function pedirDatos(titulo, campos) {
  const dialogo = elemento("#dialogo-form");
  elemento("#dialogo-titulo").textContent = titulo;
  elemento("#dialogo-mensaje").textContent = "";
  const contenedor = elemento("#dialogo-campos");
  contenedor.innerHTML = "";

  for (let i = 0; i < campos.length; i++) {
    const campo = campos[i];
    const etiqueta = document.createElement("label");
    etiqueta.textContent = campo.etiqueta;
    let input;
    if (campo.opciones) { // Lista desplegable
      input = document.createElement("select");
      for (let j = 0; j < campo.opciones.length; j++) {
        agregarElemento(input, "option", campo.opciones[j]);
      }
    } else {
      input = document.createElement("input");
      input.type = "text";
      if (campo.tipo) input.type = campo.tipo;
      if (campo.placeholder) input.placeholder = campo.placeholder;
      if (campo.paso) input.step = campo.paso;
      if (campo.minimo) input.min = campo.minimo;
      if (campo.valor) input.value = campo.valor;
    }
    input.name = campo.nombre;
    if (campo.requerido) input.required = true;
    etiqueta.appendChild(input);
    contenedor.appendChild(etiqueta);
  }

  dialogo.onclose = alCerrarDialogo;
  dialogo.returnValue = "";
  dialogo.showModal();
  const primerCampo = contenedor.querySelector("input");
  if (primerCampo !== null) {
    primerCampo.focus();
  }
  // La promesa se resuelve en alCerrarDialogo
  return new Promise(guardarResolverDialogo);
}

function guardarResolverDialogo(resolver) {
  resolverDialogo = resolver;
}

function alCerrarDialogo() {
  const dialogo = elemento("#dialogo-form");
  if (dialogo.returnValue !== "aceptar") {
    resolverDialogo(null);
    return;
  }
  const datos = {};
  const inputs = elemento("#dialogo-campos").querySelectorAll("input, select");
  for (let i = 0; i < inputs.length; i++) {
    datos[inputs[i].name] = inputs[i].value.trim();
  }
  resolverDialogo(datos);
}

// ---------------------------------------------------------------------------
// Pestañas: cada botón indica qué panel mostrar (data-panel)
// ---------------------------------------------------------------------------

function activarPestanas(contenedor) {
  const botones = contenedor.querySelectorAll(".pestanas > .pestana");
  for (let i = 0; i < botones.length; i++) {
    botones[i].addEventListener("click", alHacerClicEnPestana);
  }
}

function alHacerClicEnPestana(evento) {
  const elegido = evento.currentTarget;
  const botones = elegido.parentElement.querySelectorAll(".pestana");
  for (let i = 0; i < botones.length; i++) {
    const esElegido = botones[i] === elegido;
    botones[i].classList.toggle("activa", esElegido);
    document.getElementById(botones[i].dataset.panel).classList.toggle("activo", esElegido);
  }
  // Cada cambio de pestaña refresca los datos del panel
  refrescarPanel();
}

/** Vuelve a pedir los datos del panel que corresponde al rol. */
function refrescarPanel() {
  if (sesion === null) {
    return;
  }
  if (sesion.rol === "admin") {
    refrescarAdmin();
  } else if (sesion.rol === "artista") {
    cargarGaleriaSeguro();
    cargarCatalogoSeguro(elemento("#artista-catalogo"));
  } else {
    cargarComprasSeguro();
    cargarCatalogoSeguro(elemento("#cliente-catalogo"));
    cargarDepartamentosSeguro();
  }
}

// ---------------------------------------------------------------------------
// Visor de reportes Graphviz
// ---------------------------------------------------------------------------

function nombreArchivoReporte(tipo, idObra) {
  if (tipo === "hash") return "tabla_hash";
  if (tipo === "arbolb") return "arbol_b";
  if (tipo === "adyacencia") return "lista_adyacencia";
  if (tipo === "ruta") return "ruta_" + idObra;
  if (tipo === "lista") return "lista_de_listas";
  if (tipo === "cartera") return "cartera_" + sesion.id;
  if (tipo === "matriz") return "matriz_" + idObra;
  return tipo;
}

function tituloReporte(tipo) {
  if (tipo === "bst") return "Árbol Binario de Búsqueda (artistas)";
  if (tipo === "hash") return "Tabla Hash (clientes)";
  if (tipo === "arbolb") return "Árbol B (Marketplace)";
  if (tipo === "grafo") return "Grafo Dirigido (red vial)";
  if (tipo === "adyacencia") return "Lista de Adyacencia (red vial)";
  if (tipo === "ruta") return "Ruta de entrega (Dijkstra)";
  if (tipo === "avl") return "Árbol AVL (bitácora)";
  if (tipo === "lista") return "Lista de Listas";
  if (tipo === "cartera") return "Cartera de obras";
  if (tipo === "matriz") return "Matriz Dispersa (lienzo)";
  return tipo;
}

/** Pide el reporte y lo muestra en el visor. idObra: obra ("matriz") o compra ("ruta"). */
async function mostrarReporte(tipo, idObra) {
  let ruta = "/api/reportes/" + tipo;
  if (tipo === "matriz") {
    ruta += "?obra=" + idObra;
  }
  if (tipo === "ruta") {
    ruta += "?compra=" + idObra;
  }
  const svg = await api("GET", ruta, undefined, true);

  const imagen = elemento("#visor-imagen");
  if (imagen.src) {
    URL.revokeObjectURL(imagen.src);
  }
  imagen.onload = ajustarImagenAlVisor;
  // Se muestra como imagen (no como HTML) para que ningún texto del SVG se ejecute
  imagen.src = URL.createObjectURL(new Blob([svg], { type: "image/svg+xml" }));

  const archivo = nombreArchivoReporte(tipo, idObra);
  elemento("#visor-png").href = "/reportes/" + archivo + ".png?t=" + Date.now();
  elemento("#visor-png").download = archivo + ".png";
  elemento("#visor-titulo").textContent = tituloReporte(tipo) + "  ·  reportes/" + archivo + ".png";
  elemento("#visor").showModal();
}

/** Los reportes anchos se abren ajustados al ancho del visor. */
function ajustarImagenAlVisor() {
  const imagen = elemento("#visor-imagen");
  anchoNatural = imagen.naturalWidth;
  const disponible = elemento(".visor-cuerpo").clientWidth - 24;
  if (anchoNatural > disponible) {
    zoom = disponible / anchoNatural;
  } else {
    zoom = 1;
  }
  imagen.style.width = anchoNatural * zoom + "px";
}

function aplicarZoom(factor) {
  zoom = zoom * factor;
  if (zoom > 6) zoom = 6;
  if (zoom < 0.1) zoom = 0.1;
  elemento("#visor-imagen").style.width = anchoNatural * zoom + "px";
}

function alCerrarVisor() {
  elemento("#visor").close();
}

function alAcercar() {
  aplicarZoom(1.25);
}

function alAlejar() {
  aplicarZoom(0.8);
}

/** Botones "Generar Grafico" sin parámetros: el tipo va en data-reporte. */
async function alGenerarGrafico(evento) {
  try {
    await mostrarReporte(evento.currentTarget.dataset.reporte, 0);
  } catch (error) {
    mostrarError(error);
  }
}

// ---------------------------------------------------------------------------
// Acceso: login, registro y cierre de sesión
// ---------------------------------------------------------------------------

async function alIniciarSesion(evento) {
  evento.preventDefault();
  const formulario = evento.target;
  const mensaje = elemento("#mensaje-login");
  try {
    const r = await api("POST", "/api/login", {
      identificador: formulario.identificador.value.trim(),
      contrasena: formulario.contrasena.value,
    });
    sesion = { token: r.token, rol: r.rol, id: r.id, nombre: r.nombre };
    sessionStorage.setItem("sesion", JSON.stringify(sesion));
    formulario.contrasena.value = "";
    mensaje.textContent = "";
    mostrarVista();
  } catch (error) {
    mensaje.textContent = error.message;
  }
}

async function alRegistrarse(evento) {
  evento.preventDefault();
  const formulario = evento.target;
  const mensaje = elemento("#mensaje-registro");

  let id = 0; // 0 = el sistema asigna el siguiente ID libre
  if (formulario.idUsuario.value !== "") {
    id = Number(formulario.idUsuario.value);
  }

  try {
    await api("POST", "/api/registro", {
      id: id,
      nombre: formulario.nombre.value.trim(),
      correo: formulario.correo.value.trim(),
      contrasena: formulario.contrasena.value,
    });
    mensaje.className = "mensaje ok";
    mensaje.textContent = "Registro exitoso. Ya puede iniciar sesión.";
    elemento("#panel-login").identificador.value = formulario.correo.value.trim();
    formulario.reset();
  } catch (error) {
    mensaje.className = "mensaje";
    mensaje.textContent = error.message;
  }
}

function cerrarSesionLocal() {
  sesion = null;
  sessionStorage.removeItem("sesion");
  mostrarVista();
}

async function alCerrarSesion() {
  try {
    await api("POST", "/api/logout");
  } catch (error) {
    // Si el servidor ya no tenía la sesión, igual se cierra en la página
  }
  cerrarSesionLocal();
}

/** Muestra la vista que corresponde: acceso, administrador, artista o cliente. */
function mostrarVista() {
  let rol = "";
  if (sesion !== null) {
    rol = sesion.rol;
  }
  elemento("#vista-acceso").classList.toggle("oculto", sesion !== null);
  elemento("#vista-admin").classList.toggle("oculto", rol !== "admin");
  elemento("#vista-artista").classList.toggle("oculto", rol !== "artista");
  elemento("#vista-cliente").classList.toggle("oculto", rol !== "cliente");

  obraSel = null;
  compraSel = null;
  if (rol === "artista") {
    elemento("#nombre-artista").textContent = sesion.nombre;
  }
  if (rol === "cliente") {
    elemento("#nombre-cliente").textContent = sesion.nombre;
  }
  refrescarPanel();
}

// ---------------------------------------------------------------------------
// Administrador
// ---------------------------------------------------------------------------

function refrescarAdmin() {
  cargarUsuariosSeguro();
  cargarClientesSeguro();
  cargarObrasAdminSeguro();
  cargarCatalogoSeguro(elemento("#admin-catalogo"));
  cargarAuditoriaSeguro();
  cargarRutasSeguro();
  cargarRecorridosSeguro();
}

// --- Usuarios (BST) ---

function llenarFilaUsuario(tr, usuario) {
  agregarCelda(tr, usuario.id);
  agregarCelda(tr, usuario.nombre);
  agregarCelda(tr, usuario.correo);
  agregarCelda(tr, usuario.obras);
  const semaforo = document.createElement("span");
  semaforo.className = "semaforo";
  semaforo.style.background = usuario.color;
  semaforo.textContent = usuario.semaforo;
  tr.insertCell().appendChild(semaforo);
}

function seleccionarUsuario(usuario) {
  usuarioSel = usuario.id;
}

async function cargarUsuarios() {
  const respuesta = await api("GET", "/api/usuarios");
  const usuarios = respuesta.usuarios;
  if (!existeId(usuarios, usuarioSel)) {
    usuarioSel = null;
  }
  llenarTabla(elemento("#tabla-usuarios"), usuarios, llenarFilaUsuario, usuarioSel, seleccionarUsuario,
    "No hay usuarios. Registre uno o haga una carga masiva.");
}

async function cargarUsuariosSeguro() {
  try {
    await cargarUsuarios();
  } catch (error) {
    mostrarError(error);
  }
}

async function alBuscarUsuario(evento) {
  evento.preventDefault();
  try {
    const id = Number(evento.target.idUsuario.value);
    const respuesta = await api("GET", "/api/usuarios/" + id);
    const usuario = respuesta.usuario;
    usuarioSel = usuario.id;
    await cargarUsuarios();
    const fila = elemento("#tabla-usuarios tr.seleccionada");
    if (fila !== null) {
      fila.scrollIntoView({ block: "center" });
    }
    aviso("Encontrado: " + usuario.nombre + " (" + usuario.correo + ")");
  } catch (error) {
    mostrarError(error);
  }
}

async function alRegistrarUsuario() {
  try {
    const datos = await pedirDatos("Registrar artista", [
      { nombre: "id", etiqueta: "ID (opcional)", tipo: "number", placeholder: "Automático" },
      { nombre: "nombre", etiqueta: "Nombre", requerido: true },
      { nombre: "correo", etiqueta: "Correo", tipo: "email", requerido: true },
      { nombre: "contrasena", etiqueta: "Contraseña", requerido: true },
    ]);
    if (datos === null) {
      return; // Se canceló
    }
    let id = 0;
    if (datos.id !== "") {
      id = Number(datos.id);
    }
    await api("POST", "/api/registro", {
      id: id,
      nombre: datos.nombre,
      correo: datos.correo,
      contrasena: datos.contrasena,
    });
    aviso("Usuario registrado.");
    await cargarUsuarios();
  } catch (error) {
    mostrarError(error);
  }
}

async function alCargarUsuarios(evento) {
  try {
    const archivo = await leerArchivo(evento.target);
    const r = await api("POST", "/api/usuarios/carga", archivo.texto);
    avisoCargaMasiva("Artistas insertados", r);
    await cargarUsuarios();
  } catch (error) {
    mostrarError(error);
  }
}

async function alEliminarUsuario() {
  try {
    if (usuarioSel === null) {
      aviso("Seleccione un usuario de la tabla.", true);
      return;
    }
    if (!confirm("¿Eliminar al usuario " + usuarioSel + " y todas sus obras?")) {
      return;
    }
    await api("DELETE", "/api/usuarios/" + usuarioSel);
    aviso("Usuario eliminado.");
    usuarioSel = null;
    refrescarAdmin();
  } catch (error) {
    mostrarError(error);
  }
}

// --- Clientes (Tabla Hash) ---

function llenarFilaCliente(tr, cliente) {
  agregarCelda(tr, cliente.cubo);
  agregarCelda(tr, cliente.id);
  agregarCelda(tr, cliente.nombre);
  agregarCelda(tr, cliente.compras);
  agregarCelda(tr, cliente.estado, "estado-" + cliente.estado);
}

function seleccionarCliente(cliente) {
  clienteSel = cliente.id;
}

/** Una caja por cubo: gris vacío, verde con un cliente, naranja con colisión. */
function mostrarDistribucion(distribucion) {
  const contenedor = elemento("#distribucion-hash");
  contenedor.innerHTML = "";
  for (let i = 0; i < distribucion.length; i++) {
    let clase = "cubo";
    if (distribucion[i] === 1) {
      clase = "cubo ocupado";
    } else if (distribucion[i] > 1) {
      clase = "cubo colision";
    }
    const caja = agregarElemento(contenedor, "div", distribucion[i], clase);
    agregarElemento(caja, "small", "[" + i + "]");
  }
}

async function cargarClientes() {
  const r = await api("GET", "/api/clientes");
  if (!existeId(r.clientes, clienteSel)) {
    clienteSel = null;
  }
  mostrarMetricas(elemento("#metricas-hash"), [
    { nombre: "Clientes (N)", valor: r.metricas.n },
    { nombre: "Cubos (M)", valor: r.metricas.m },
    { nombre: "Factor de carga (N / M)", valor: r.metricas.carga },
    { nombre: "Colisiones", valor: r.metricas.colisiones },
    { nombre: "Cubos ocupados", valor: r.metricas.ocupados },
    { nombre: "Cadena más larga", valor: r.metricas.cadena },
    { nombre: "Rehash realizados", valor: r.metricas.rehash },
  ]);
  mostrarDistribucion(r.distribucion);
  llenarTabla(elemento("#tabla-clientes"), r.clientes, llenarFilaCliente, clienteSel, seleccionarCliente,
    "No hay clientes. Haga una carga masiva.");
}

async function cargarClientesSeguro() {
  try {
    await cargarClientes();
  } catch (error) {
    mostrarError(error);
  }
}

async function alCargarClientes(evento) {
  try {
    const archivo = await leerArchivo(evento.target);
    const r = await api("POST", "/api/clientes/carga", archivo.texto);
    avisoCargaMasiva("Clientes insertados", r);
    await cargarClientes();
  } catch (error) {
    mostrarError(error);
  }
}

async function alRegistrarCliente() {
  try {
    const datos = await pedirDatos("Registrar cliente", [
      { nombre: "dpi", etiqueta: "DPI", requerido: true },
      { nombre: "nombre", etiqueta: "Nombre", requerido: true },
      { nombre: "contrasena", etiqueta: "Contraseña", requerido: true },
    ]);
    if (datos === null) {
      return; // Se canceló
    }
    await api("POST", "/api/clientes", datos);
    aviso("Cliente registrado.");
    await cargarClientes();
  } catch (error) {
    mostrarError(error);
  }
}

/** Botones Bloquear, Inhabilitar y Activar: el estado va en data-estado. */
async function alCambiarEstadoCliente(evento) {
  try {
    const estado = evento.currentTarget.dataset.estado;
    if (clienteSel === null) {
      aviso("Seleccione un cliente de la tabla.", true);
      return;
    }
    await api("POST", "/api/clientes/" + clienteSel + "/estado", { estado: estado });
    aviso("Cuenta " + clienteSel + ": " + estado + ".");
    await cargarClientes();
  } catch (error) {
    mostrarError(error);
  }
}

// --- Auditoría del Árbol B ---

async function cargarAuditoria() {
  const r = await api("GET", "/api/auditoria");
  let revision = "Correcta";
  if (r.problema !== "") {
    revision = r.problema;
  }
  mostrarMetricas(elemento("#metricas-arbolb"), [
    { nombre: "Orden", valor: 5 },
    { nombre: "Obras (claves)", valor: r.obras },
    { nombre: "Nodos", valor: r.nodos },
    { nombre: "Altura", valor: r.altura },
    { nombre: "Revisión de reglas", valor: revision },
  ]);
  elemento("#niveles-arbolb").textContent = textoOVacio(r.niveles);
}

async function cargarAuditoriaSeguro() {
  try {
    await cargarAuditoria();
  } catch (error) {
    mostrarError(error);
  }
}

// --- Red vial (Grafo) ---

function llenarFilaRuta(tr, ruta) {
  agregarCelda(tr, ruta.origen);
  agregarCelda(tr, ruta.destino);
  agregarCelda(tr, ruta.distancia);
}

function noSeleccionar() {
  // La tabla de rutas solo se consulta
}

/** Llena las sugerencias de departamentos y devuelve la respuesta completa. */
async function cargarDepartamentos() {
  const r = await api("GET", "/api/rutas");
  const lista = elemento("#lista-departamentos");
  lista.innerHTML = "";
  for (let i = 0; i < r.departamentos.length; i++) {
    const opcion = document.createElement("option");
    opcion.value = r.departamentos[i];
    lista.appendChild(opcion);
  }
  return r;
}

async function cargarDepartamentosSeguro() {
  try {
    await cargarDepartamentos();
  } catch (error) {
    mostrarError(error);
  }
}

async function cargarRutas() {
  const r = await cargarDepartamentos();
  elemento("#resumen-rutas").textContent =
    "Departamentos: " + r.departamentos.length + " · Rutas dirigidas: " + r.rutas.length;
  llenarTabla(elemento("#tabla-rutas"), r.rutas, llenarFilaRuta, null, noSeleccionar,
    "No hay rutas. Cargue un archivo .txt o agregue una ruta.");
}

async function cargarRutasSeguro() {
  try {
    await cargarRutas();
  } catch (error) {
    mostrarError(error);
  }
}

async function alCargarRutas(evento) {
  try {
    const archivo = await leerArchivo(evento.target);
    const r = await api("POST", "/api/rutas/carga", archivo.texto);
    avisoCargaMasiva("Rutas cargadas", r);
    await cargarRutas();
  } catch (error) {
    mostrarError(error);
  }
}

async function alAgregarRuta(evento) {
  evento.preventDefault();
  const formulario = evento.target;
  try {
    await api("POST", "/api/rutas", {
      origen: formulario.origen.value,
      destino: formulario.destino.value,
      distancia: formulario.distancia.value,
    });
    aviso("Ruta agregada.");
    formulario.reset();
    await cargarRutas();
  } catch (error) {
    mostrarError(error);
  }
}

// --- Obras de todos los artistas (Lista de Listas) ---

function llenarFilaObraAdmin(tr, obra) {
  agregarCelda(tr, obra.codigo);
  agregarCelda(tr, obra.titulo);
  agregarCelda(tr, obra.artista);
  agregarCelda(tr, obra.estado, "estado-" + obra.estado);
  agregarCelda(tr, obra.pixeles);
}

function seleccionarObraAdmin(obra) {
  obraSelAdmin = obra.id;
}

async function cargarObrasAdmin() {
  const respuesta = await api("GET", "/api/obras");
  const obras = respuesta.obras;
  if (!existeId(obras, obraSelAdmin)) {
    obraSelAdmin = null;
  }
  llenarTabla(elemento("#tabla-obras-admin"), obras, llenarFilaObraAdmin, obraSelAdmin, seleccionarObraAdmin,
    "Todavía no hay obras.");
}

async function cargarObrasAdminSeguro() {
  try {
    await cargarObrasAdmin();
  } catch (error) {
    mostrarError(error);
  }
}

// --- Evaluación (AVL) ---

async function evaluar(aprobar) {
  try {
    if (obraSelAdmin === null) {
      aviso("Seleccione una obra de la tabla.", true);
      return;
    }
    await api("POST", "/api/obras/" + obraSelAdmin + "/evaluar", { aprobar: aprobar });
    if (aprobar) {
      aviso("Obra aceptada y registrada en la bitácora.");
    } else {
      aviso("Obra rechazada y registrada en la bitácora.");
    }
    await cargarObrasAdmin();
  } catch (error) {
    mostrarError(error);
  }
}

function alAceptarObra() {
  evaluar(true);
}

function alRechazarObra() {
  evaluar(false);
}

async function alVerLienzoAdmin() {
  try {
    if (obraSelAdmin === null) {
      aviso("Seleccione una obra de la tabla.", true);
      return;
    }
    await mostrarReporte("matriz", obraSelAdmin);
  } catch (error) {
    mostrarError(error);
  }
}

// --- Recorridos ---

function textoOVacio(texto) {
  if (texto === "") {
    return "(vacío)";
  }
  return texto;
}

async function cargarRecorridos() {
  const r = await api("GET", "/api/recorridos?arbol=" + elemento("#select-arbol").value);
  elemento("#rec-preorden").textContent = textoOVacio(r.preorden);
  elemento("#rec-inorden").textContent = textoOVacio(r.inorden);
  elemento("#rec-postorden").textContent = textoOVacio(r.postorden);
}

async function cargarRecorridosSeguro() {
  try {
    await cargarRecorridos();
  } catch (error) {
    mostrarError(error);
  }
}

// ---------------------------------------------------------------------------
// Marketplace (los tres roles usan las mismas funciones)
// ---------------------------------------------------------------------------

/**
 * Pide las obras del rango de precios escrito en el filtro y dibuja las tarjetas.
 * seccion: el panel .catalogo del rol que está conectado.
 */
async function cargarCatalogo(seccion) {
  const filtro = seccion.querySelector(".filtro-precio");
  const minimo = encodeURIComponent(filtro.min.value);
  const maximo = encodeURIComponent(filtro.max.value);
  const r = await api("GET", "/api/marketplace?min=" + minimo + "&max=" + maximo);

  seccion.querySelector(".resumen-catalogo").textContent =
    "Obras: " + r.obras.length + " de " + r.total + " · Nodos visitados del Árbol B: " + r.visitados + " de " + r.nodos;

  const contenedor = seccion.querySelector(".tarjetas");
  contenedor.innerHTML = "";
  if (r.obras.length === 0) {
    let texto = "Todavía no hay obras publicadas.";
    if (r.total > 0) {
      texto = "No hay obras en ese rango de precios.";
    }
    agregarElemento(contenedor, "p", texto, "nota");
  }
  for (let i = 0; i < r.obras.length; i++) {
    contenedor.appendChild(crearTarjeta(r.obras[i]));
  }
}

async function cargarCatalogoSeguro(seccion) {
  try {
    await cargarCatalogo(seccion);
  } catch (error) {
    mostrarError(error);
  }
}

function alFiltrarCatalogo(evento) {
  evento.preventDefault();
  cargarCatalogoSeguro(evento.target.closest(".catalogo"));
}

function alLimpiarFiltro(evento) {
  // El navegador borra los campos después de este evento: se espera a que termine
  setTimeout(cargarCatalogoSeguro, 0, evento.target.closest(".catalogo"));
}

/** Tarjeta de una obra. El botón de la derecha depende del rol. */
function crearTarjeta(obra) {
  const tarjeta = document.createElement("article");
  tarjeta.className = "tarjeta-obra";

  const imagen = document.createElement("img");
  imagen.alt = "Pixel art: " + obra.titulo;
  tarjeta.appendChild(imagen);
  cargarMiniatura(imagen, obra.id);

  const datos = agregarElemento(tarjeta, "div", "", "datos");
  agregarElemento(datos, "div", obra.titulo, "titulo");
  agregarElemento(datos, "div", obra.codigo + " · " + obra.artista, "detalle");
  agregarElemento(datos, "div", "Envía desde " + obra.departamento, "detalle");
  agregarElemento(datos, "div", textoPrecio(obra.precio), "precio");

  const acciones = agregarElemento(tarjeta, "div", "", "acciones");
  agregarBotonTarjeta(acciones, "Ver lienzo", "", obra, alVerLienzoTarjeta);
  if (sesion.rol === "cliente") {
    agregarBotonTarjeta(acciones, "Comprar", "primario", obra, alAbrirCompra);
  }
  if (sesion.rol === "admin") {
    agregarBotonTarjeta(acciones, "Eliminar", "peligro", obra, alEliminarPublicacion);
  }
  return tarjeta;
}

/** El botón guarda su obra para que la función sepa cuál se eligió. */
function agregarBotonTarjeta(acciones, texto, clase, obra, alHacerClic) {
  const boton = agregarElemento(acciones, "button", texto, clase);
  boton.obra = obra;
  boton.addEventListener("click", alHacerClic);
}

async function cargarMiniatura(imagen, idObra) {
  const respuesta = await fetch("/api/obras/" + idObra + "/miniatura", { headers: { "X-Token": sesion.token } });
  if (!respuesta.ok) {
    return; // La tarjeta se queda sin imagen
  }
  const url = URL.createObjectURL(await respuesta.blob());
  imagen.onload = liberarMiniatura;
  imagen.src = url;
}

function liberarMiniatura(evento) {
  URL.revokeObjectURL(evento.target.src);
}

async function alVerLienzoTarjeta(evento) {
  try {
    await mostrarReporte("matriz", evento.currentTarget.obra.id);
  } catch (error) {
    mostrarError(error);
  }
}

async function alEliminarPublicacion(evento) {
  const obra = evento.currentTarget.obra;
  try {
    if (!confirm("¿Eliminar \"" + obra.titulo + "\" del Marketplace?")) {
      return;
    }
    await api("DELETE", "/api/marketplace/" + obra.id);
    aviso("Publicación eliminada y registrada en la bitácora.");
    refrescarAdmin();
  } catch (error) {
    mostrarError(error);
  }
}

// ---------------------------------------------------------------------------
// Cliente: compra y ruta de entrega
// ---------------------------------------------------------------------------

function alAbrirCompra(evento) {
  obraPorComprar = evento.currentTarget.obra;
  elemento("#compra-obra").textContent =
    obraPorComprar.titulo + ", de " + obraPorComprar.artista + ". Precio: " + textoPrecio(obraPorComprar.precio) +
    ". Se envía desde " + obraPorComprar.departamento + ".";
  elemento("#form-compra").reset();
  alCambiarDestino();
  elemento("#dialogo-compra").showModal();
}

/** Si cambia el destino, la ruta anterior ya no sirve: hay que calcular otra vez. */
function alCambiarDestino() {
  elemento("#compra-resultado").textContent = "";
  elemento("#btn-confirmar-compra").disabled = true;
}

function alCancelarCompra() {
  elemento("#dialogo-compra").close();
}

/** Pide la ruta óptima (Dijkstra). Solo si hay cobertura se puede confirmar. */
async function alCalcularRuta(evento) {
  evento.preventDefault();
  const resultado = elemento("#compra-resultado");
  try {
    const destino = encodeURIComponent(elemento("#form-compra").destino.value);
    const r = await api("GET", "/api/marketplace/" + obraPorComprar.id + "/envio?destino=" + destino);
    resultado.className = "mensaje ok";
    resultado.textContent = "Ruta óptima: " + r.ruta + "\nDistancia: " + r.distancia + " km";
    elemento("#btn-confirmar-compra").disabled = false;
  } catch (error) {
    resultado.className = "mensaje";
    resultado.textContent = error.message;
    elemento("#btn-confirmar-compra").disabled = true;
  }
}

async function alConfirmarCompra() {
  try {
    const r = await api("POST", "/api/compras", {
      obra: obraPorComprar.id,
      destino: elemento("#form-compra").destino.value,
    });
    elemento("#dialogo-compra").close();
    aviso("Compra realizada: " + r.compra.titulo + ".");
    refrescarPanel();
    await mostrarReporte("ruta", r.compra.id);
  } catch (error) {
    elemento("#dialogo-compra").close();
    mostrarError(error);
    refrescarPanel();
  }
}

function llenarFilaCompra(tr, compra) {
  agregarCelda(tr, compra.codigo);
  agregarCelda(tr, compra.titulo);
  agregarCelda(tr, compra.artista);
  agregarCelda(tr, textoPrecio(compra.precio));
  agregarCelda(tr, compra.ruta);
  agregarCelda(tr, compra.distancia);
}

function seleccionarCompra(compra) {
  compraSel = compra;
}

async function cargarCompras() {
  const r = await api("GET", "/api/compras");
  let idSeleccionado = null;
  if (compraSel !== null) {
    idSeleccionado = compraSel.id;
  }
  llenarTabla(elemento("#tabla-compras"), r.compras, llenarFilaCompra, idSeleccionado, seleccionarCompra,
    "Todavía no ha comprado obras.");
}

async function cargarComprasSeguro() {
  try {
    await cargarCompras();
  } catch (error) {
    mostrarError(error);
  }
}

async function alVerRuta() {
  try {
    if (compraSel === null) {
      aviso("Seleccione una compra de la tabla.", true);
      return;
    }
    await mostrarReporte("ruta", compraSel.id);
  } catch (error) {
    mostrarError(error);
  }
}

async function alVerCompra() {
  try {
    if (compraSel === null) {
      aviso("Seleccione una compra de la tabla.", true);
      return;
    }
    await mostrarReporte("matriz", compraSel.idObra);
  } catch (error) {
    mostrarError(error);
  }
}

// ---------------------------------------------------------------------------
// Artista: galería
// ---------------------------------------------------------------------------

function llenarFilaObraArtista(tr, obra) {
  agregarCelda(tr, obra.codigo);
  agregarCelda(tr, obra.titulo);
  agregarCelda(tr, obra.estado, "estado-" + obra.estado);
  let precio = "";
  if (obra.precio !== null) {
    precio = textoPrecio(obra.precio);
  }
  agregarCelda(tr, precio);
  agregarCelda(tr, obra.pixeles);
}

function seleccionarObra(obra) {
  obraSel = obra;
}

async function cargarGaleria() {
  const respuesta = await api("GET", "/api/obras");
  const obras = respuesta.obras;
  const yo = respuesta.yo;
  elemento("#resumen-artista").textContent = "Obras: " + yo.obras + " · Semáforo: " + yo.semaforo;

  let idSeleccionado = null;
  if (obraSel !== null) {
    // Se toma la obra recién leída: su estado pudo cambiar (aceptada, vendida...)
    const idAnterior = obraSel.id;
    obraSel = null;
    for (let i = 0; i < obras.length; i++) {
      if (obras[i].id === idAnterior) {
        obraSel = obras[i];
        idSeleccionado = idAnterior;
      }
    }
  }
  llenarTabla(elemento("#tabla-obras-artista"), obras, llenarFilaObraArtista, idSeleccionado, seleccionarObra,
    "Aún no tiene obras. Importe un lienzo JSON.");
}

async function cargarGaleriaSeguro() {
  try {
    await cargarGaleria();
  } catch (error) {
    mostrarError(error);
  }
}

/** Devuelve true si hay una obra seleccionada; si no, muestra un aviso. */
function hayObraSeleccionada() {
  if (obraSel === null) {
    aviso("Seleccione una obra de la tabla.", true);
    return false;
  }
  return true;
}

/** Importar un lienzo JSON crea una obra nueva en la cartera del artista. */
async function alImportarObra(evento) {
  try {
    const archivo = await leerArchivo(evento.target);
    const datos = await pedirDatos("Importar obra", [
      { nombre: "titulo", etiqueta: "Título", valor: quitarExtensionJson(archivo.nombre), requerido: true },
    ]);
    if (datos === null) {
      return; // Se canceló
    }
    const respuesta = await api("POST", "/api/obras", { titulo: datos.titulo, lienzo: archivo.texto });
    aviso("Obra importada con " + respuesta.obra.pixeles + " píxeles.");
    obraSel = respuesta.obra;
    await cargarGaleria();
  } catch (error) {
    mostrarError(error);
  }
}

/** Pide el precio y el departamento de origen y publica la obra seleccionada. */
async function alPublicarObra() {
  try {
    if (!hayObraSeleccionada()) {
      return;
    }
    if (obraSel.estado !== "Aceptado") {
      aviso("Solo se publican obras con estado Aceptado. Esta obra está en estado " + obraSel.estado + ".", true);
      return;
    }
    const r = await cargarDepartamentos();
    if (r.departamentos.length === 0) {
      aviso("El administrador todavía no ha cargado las rutas de departamentos.", true);
      return;
    }
    const datos = await pedirDatos("Publicar " + obraSel.titulo, [
      { nombre: "precio", etiqueta: "Precio (USD)", tipo: "number", paso: "0.01", minimo: "0.01", requerido: true },
      { nombre: "departamento", etiqueta: "Departamento de origen", opciones: r.departamentos, requerido: true },
    ]);
    if (datos === null) {
      return; // Se canceló
    }
    await api("POST", "/api/obras/" + obraSel.id + "/publicar", datos);
    aviso("Obra publicada en el Marketplace.");
    refrescarPanel();
  } catch (error) {
    mostrarError(error);
  }
}

async function alEditarPerfil() {
  try {
    const actual = await api("GET", "/api/perfil");
    const datos = await pedirDatos("Editar perfil", [
      { nombre: "nombre", etiqueta: "Nombre", valor: actual.perfil.nombre, requerido: true },
      { nombre: "correo", etiqueta: "Correo", tipo: "email", valor: actual.perfil.correo, requerido: true },
      { nombre: "contrasena", etiqueta: "Contraseña nueva (opcional)", tipo: "password" },
    ]);
    if (datos === null) {
      return; // Se canceló
    }
    const r = await api("POST", "/api/perfil", datos);
    sesion.nombre = r.perfil.nombre;
    sessionStorage.setItem("sesion", JSON.stringify(sesion));
    elemento("#nombre-artista").textContent = sesion.nombre;
    aviso("Perfil actualizado.");
    refrescarPanel();
  } catch (error) {
    mostrarError(error);
  }
}

async function alExportarObra() {
  try {
    if (!hayObraSeleccionada()) {
      return;
    }
    const texto = await api("GET", "/api/obras/" + obraSel.id + "/exportar", undefined, true);
    descargar(nombreDeArchivoSeguro(obraSel.titulo) + ".json", texto);
  } catch (error) {
    mostrarError(error);
  }
}

async function alEliminarObra() {
  try {
    if (!hayObraSeleccionada()) {
      return;
    }
    if (!confirm("¿Eliminar la obra " + obraSel.titulo + "?")) {
      return;
    }
    await api("DELETE", "/api/obras/" + obraSel.id);
    obraSel = null;
    await cargarGaleria();
  } catch (error) {
    mostrarError(error);
  }
}

async function alVerLienzoArtista() {
  try {
    if (!hayObraSeleccionada()) {
      return;
    }
    await mostrarReporte("matriz", obraSel.id);
  } catch (error) {
    mostrarError(error);
  }
}

// ---------------------------------------------------------------------------
// Conexión de los botones con sus funciones
// ---------------------------------------------------------------------------

function conectarEventos() {
  activarPestanas(elemento("#vista-acceso"));
  activarPestanas(elemento("#vista-admin"));
  activarPestanas(elemento("#vista-artista"));
  activarPestanas(elemento("#vista-cliente"));

  elemento("#panel-login").addEventListener("submit", alIniciarSesion);
  elemento("#panel-registro").addEventListener("submit", alRegistrarse);

  const botonesSalir = elementos("button.salir");
  for (let i = 0; i < botonesSalir.length; i++) {
    botonesSalir[i].addEventListener("click", alCerrarSesion);
  }

  const botonesGrafico = elementos("button.grafico");
  for (let i = 0; i < botonesGrafico.length; i++) {
    botonesGrafico[i].addEventListener("click", alGenerarGrafico);
  }

  elemento("#visor-cerrar").addEventListener("click", alCerrarVisor);
  elemento("#visor-acercar").addEventListener("click", alAcercar);
  elemento("#visor-alejar").addEventListener("click", alAlejar);

  // Administrador
  elemento("#form-buscar").addEventListener("submit", alBuscarUsuario);
  elemento("#btn-registrar-usuario").addEventListener("click", alRegistrarUsuario);
  elemento("#archivo-usuarios").addEventListener("change", alCargarUsuarios);
  elemento("#btn-eliminar-usuario").addEventListener("click", alEliminarUsuario);
  elemento("#archivo-clientes").addEventListener("change", alCargarClientes);
  elemento("#btn-registrar-cliente").addEventListener("click", alRegistrarCliente);
  const botonesEstado = elementos(".btn-estado-cliente");
  for (let i = 0; i < botonesEstado.length; i++) {
    botonesEstado[i].addEventListener("click", alCambiarEstadoCliente);
  }
  elemento("#archivo-rutas").addEventListener("change", alCargarRutas);
  elemento("#form-ruta").addEventListener("submit", alAgregarRuta);
  elemento("#btn-aceptar").addEventListener("click", alAceptarObra);
  elemento("#btn-rechazar").addEventListener("click", alRechazarObra);
  elemento("#btn-ver-lienzo-admin").addEventListener("click", alVerLienzoAdmin);
  elemento("#select-arbol").addEventListener("change", cargarRecorridosSeguro);

  // Artista
  elemento("#archivo-obra").addEventListener("change", alImportarObra);
  elemento("#btn-publicar").addEventListener("click", alPublicarObra);
  elemento("#btn-perfil").addEventListener("click", alEditarPerfil);
  elemento("#btn-exportar").addEventListener("click", alExportarObra);
  elemento("#btn-eliminar-obra").addEventListener("click", alEliminarObra);
  elemento("#btn-grafico-lienzo").addEventListener("click", alVerLienzoArtista);

  // Marketplace (administrador, artista y cliente)
  const filtros = elementos(".filtro-precio");
  for (let i = 0; i < filtros.length; i++) {
    filtros[i].addEventListener("submit", alFiltrarCatalogo);
    filtros[i].addEventListener("reset", alLimpiarFiltro);
  }

  // Cliente
  elemento("#form-compra").addEventListener("submit", alCalcularRuta);
  elemento("#form-compra").destino.addEventListener("input", alCambiarDestino);
  elemento("#btn-confirmar-compra").addEventListener("click", alConfirmarCompra);
  elemento("#btn-cancelar-compra").addEventListener("click", alCancelarCompra);
  elemento("#btn-ver-ruta").addEventListener("click", alVerRuta);
  elemento("#btn-ver-compra").addEventListener("click", alVerCompra);
}

conectarEventos();
mostrarVista();
