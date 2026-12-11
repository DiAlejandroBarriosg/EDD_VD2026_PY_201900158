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
  const texto = await archivo.text();
  return { nombre: archivo.name, texto: texto };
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
    const input = document.createElement("input");
    input.name = campo.nombre;
    input.type = "text";
    if (campo.tipo) input.type = campo.tipo;
    input.value = "";
    if (campo.valor) input.value = campo.valor;
    if (campo.placeholder) input.placeholder = campo.placeholder;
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
  const inputs = elemento("#dialogo-campos").querySelectorAll("input");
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
  // En el panel del administrador, cada cambio de pestaña refresca los datos
  if (sesion !== null && sesion.rol === "admin") {
    refrescarAdmin();
  }
}

// ---------------------------------------------------------------------------
// Visor de reportes Graphviz
// ---------------------------------------------------------------------------

function nombreArchivoReporte(tipo, idObra) {
  if (tipo === "lista") return "lista_de_listas";
  if (tipo === "cartera") return "cartera_" + sesion.id;
  if (tipo === "matriz") return "matriz_" + idObra;
  return tipo;
}

function tituloReporte(tipo) {
  if (tipo === "bst") return "Árbol Binario de Búsqueda (usuarios)";
  if (tipo === "avl") return "Árbol AVL (bitácora)";
  if (tipo === "lista") return "Lista de Listas";
  if (tipo === "cartera") return "Cartera de obras";
  if (tipo === "matriz") return "Matriz Dispersa (lienzo)";
  return tipo;
}

/** Pide el reporte al servidor y lo muestra en el visor. idObra solo se usa para "matriz". */
async function mostrarReporte(tipo, idObra) {
  let ruta = "/api/reportes/" + tipo;
  if (tipo === "matriz") {
    ruta += "?obra=" + idObra;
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
      correo: formulario.correo.value.trim(),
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
    elemento("#panel-login").correo.value = formulario.correo.value.trim();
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

/** Muestra la vista que corresponde: acceso, administrador o artista. */
function mostrarVista() {
  let rol = "";
  if (sesion !== null) {
    rol = sesion.rol;
  }
  elemento("#vista-acceso").classList.toggle("oculto", sesion !== null);
  elemento("#vista-admin").classList.toggle("oculto", rol !== "admin");
  elemento("#vista-artista").classList.toggle("oculto", rol !== "artista");

  if (rol === "admin") {
    refrescarAdmin();
  }
  if (rol === "artista") {
    elemento("#nombre-artista").textContent = sesion.nombre;
    obraSel = null;
    cargarGaleriaSeguro();
  }
}

// ---------------------------------------------------------------------------
// Administrador
// ---------------------------------------------------------------------------

function refrescarAdmin() {
  cargarUsuariosSeguro();
  cargarObrasAdminSeguro();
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
    const datos = await pedirDatos("Registrar usuario", [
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
    let texto = "Usuarios insertados: " + r.insertados;
    if (r.errores !== "") {
      texto += "\n\nNo insertados:\n" + r.errores;
    }
    // Se muestra como error solo si no se insertó ninguno
    aviso(texto, r.errores !== "" && r.insertados === 0);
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
// Artista: galería
// ---------------------------------------------------------------------------

function llenarFilaObraArtista(tr, obra) {
  agregarCelda(tr, obra.codigo);
  agregarCelda(tr, obra.titulo);
  agregarCelda(tr, obra.estado, "estado-" + obra.estado);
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
    if (existeId(obras, obraSel.id)) {
      idSeleccionado = obraSel.id;
    } else {
      obraSel = null; // La obra ya no existe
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
  elemento("#btn-aceptar").addEventListener("click", alAceptarObra);
  elemento("#btn-rechazar").addEventListener("click", alRechazarObra);
  elemento("#btn-ver-lienzo-admin").addEventListener("click", alVerLienzoAdmin);
  elemento("#select-arbol").addEventListener("change", cargarRecorridosSeguro);

  // Artista
  elemento("#archivo-obra").addEventListener("change", alImportarObra);
  elemento("#btn-exportar").addEventListener("click", alExportarObra);
  elemento("#btn-eliminar-obra").addEventListener("click", alEliminarObra);
  elemento("#btn-grafico-lienzo").addEventListener("click", alVerLienzoArtista);
}

conectarEventos();
mostrarVista();
