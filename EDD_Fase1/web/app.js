/*
 * PixelCanvas Pro - interfaz web.
 * Toda la lógica y las estructuras están en el servidor C++; este archivo solo
 * dibuja la interfaz y llama a la API (/api/...).
 */
"use strict";

const $ = (sel) => document.querySelector(sel);
const $$ = (sel) => document.querySelectorAll(sel);

let sesion = JSON.parse(sessionStorage.getItem("sesion") || "null");

// ---------------------------------------------------------------------------
// Utilidades
// ---------------------------------------------------------------------------

/** Llama a la API. body: objeto (se envía como JSON) o texto (se envía tal cual). */
async function api(metodo, ruta, body, comoTexto = false) {
  const opciones = { method: metodo, headers: {} };
  if (sesion) opciones.headers["X-Token"] = sesion.token;
  if (body !== undefined) {
    opciones.body = typeof body === "string" ? body : JSON.stringify(body);
    opciones.headers["Content-Type"] = "application/json";
  }
  const res = await fetch(ruta, opciones);
  if (res.status === 401 && sesion) {
    cerrarSesionLocal();
    throw new Error("La sesión terminó. Inicie sesión de nuevo.");
  }
  if (comoTexto && res.ok) return res.text();
  const datos = await res.json().catch(() => ({ ok: false, error: "Respuesta inválida del servidor." }));
  if (!res.ok || datos.ok === false) throw new Error(datos.error || "Error " + res.status);
  return datos;
}

let temporizadorAviso;
function aviso(texto, esError = false) {
  const el = $("#aviso");
  el.textContent = texto;
  el.className = "aviso" + (esError ? " error" : "");
  clearTimeout(temporizadorAviso);
  temporizadorAviso = setTimeout(() => el.classList.add("oculto"), esError ? 6000 : 3000);
}

/** Ejecuta una acción asíncrona y muestra el error si falla. */
function seguro(fn) {
  return (...args) => Promise.resolve(fn(...args)).catch((e) => aviso(e.message, true));
}

function leerArchivo(input) {
  return new Promise((resolve, reject) => {
    const archivo = input.files[0];
    input.value = ""; // permite volver a elegir el mismo archivo
    if (!archivo) return reject(new Error("No se eligió archivo."));
    const lector = new FileReader();
    lector.onload = () => resolve({ nombre: archivo.name, texto: lector.result });
    lector.onerror = () => reject(new Error("No se pudo leer el archivo."));
    lector.readAsText(archivo);
  });
}

function descargar(nombre, texto) {
  const url = URL.createObjectURL(new Blob([texto], { type: "application/json" }));
  const a = document.createElement("a");
  a.href = url;
  a.download = nombre;
  a.click();
  URL.revokeObjectURL(url);
}

function celda(fila, texto, clase) {
  const td = fila.insertCell();
  td.textContent = texto;
  if (clase) td.className = clase;
  return td;
}

/** Llena una tabla seleccionable. Devuelve la fila marcada (o null). */
function llenarTabla(tabla, elementos, columnas, idSeleccionado, alSeleccionar, textoVacio) {
  const cuerpo = tabla.tBodies[0];
  cuerpo.innerHTML = "";
  if (elementos.length === 0) {
    const td = cuerpo.insertRow().insertCell();
    td.colSpan = tabla.tHead.rows[0].cells.length;
    td.className = "vacio";
    td.textContent = textoVacio;
    return null;
  }
  let marcada = null;
  for (const el of elementos) {
    const tr = cuerpo.insertRow();
    columnas(tr, el);
    tr.addEventListener("click", () => {
      cuerpo.querySelectorAll("tr").forEach((r) => r.classList.remove("seleccionada"));
      tr.classList.add("seleccionada");
      alSeleccionar(el);
    });
    if (el.id === idSeleccionado) { tr.classList.add("seleccionada"); marcada = tr; }
  }
  return marcada;
}

/** Diálogo con campos de texto. Devuelve un objeto con los valores o null. */
function pedirDatos(titulo, campos) {
  return new Promise((resolve) => {
    const dialogo = $("#dialogo-form");
    $("#dialogo-titulo").textContent = titulo;
    $("#dialogo-mensaje").textContent = "";
    const contenedor = $("#dialogo-campos");
    contenedor.innerHTML = "";
    for (const c of campos) {
      const label = document.createElement("label");
      label.textContent = c.etiqueta;
      const input = document.createElement("input");
      input.name = c.nombre;
      input.type = c.tipo || "text";
      input.value = c.valor || "";
      if (c.placeholder) input.placeholder = c.placeholder;
      if (c.requerido) input.required = true;
      label.appendChild(input);
      contenedor.appendChild(label);
    }
    dialogo.onclose = () => {
      if (dialogo.returnValue !== "aceptar") return resolve(null);
      const datos = {};
      contenedor.querySelectorAll("input").forEach((i) => (datos[i.name] = i.value.trim()));
      resolve(datos);
    };
    dialogo.returnValue = "";
    dialogo.showModal();
    contenedor.querySelector("input")?.focus();
  });
}

// Pestañas genéricas: el botón indica qué panel mostrar
function activarPestanas(contenedor, alCambiar) {
  const botones = contenedor.querySelectorAll(":scope > .pestanas > .pestana, :scope .pestanas > .pestana");
  botones.forEach((b) =>
    b.addEventListener("click", () => {
      botones.forEach((x) => {
        x.classList.toggle("activa", x === b);
        document.getElementById(x.dataset.panel).classList.toggle("activo", x === b);
      });
      if (alCambiar) alCambiar(b.dataset.panel);
    })
  );
}

// ---------------------------------------------------------------------------
// Visor de reportes Graphviz
// ---------------------------------------------------------------------------

let zoom = 1;
let anchoNatural = 0;

function nombreArchivoReporte(tipo, params) {
  if (tipo === "lista") return "lista_de_listas";
  if (tipo === "cartera") return "cartera_" + sesion.id;
  if (tipo === "matriz") return "matriz_" + params.obra;
  return tipo;
}

const TITULOS_REPORTE = {
  bst: "Árbol Binario de Búsqueda (usuarios)",
  avl: "Árbol AVL (bitácora)",
  lista: "Lista de Listas",
  cartera: "Cartera de obras",
  matriz: "Matriz Dispersa (lienzo)",
};

async function mostrarReporte(tipo, params = {}) {
  const consulta = new URLSearchParams(params).toString();
  const svg = await api("GET", "/api/reportes/" + tipo + (consulta ? "?" + consulta : ""), undefined, true);
  const img = $("#visor-imagen");
  if (img.src) URL.revokeObjectURL(img.src);
  img.onload = () => {
    anchoNatural = img.naturalWidth;
    // Los reportes anchos se abren ajustados al ancho del visor
    const disponible = $(".visor-cuerpo").clientWidth - 24;
    zoom = anchoNatural > disponible ? disponible / anchoNatural : 1;
    img.style.width = anchoNatural * zoom + "px";
  };
  // Se muestra como imagen (no como HTML) para que ningún texto del SVG se ejecute
  img.src = URL.createObjectURL(new Blob([svg], { type: "image/svg+xml" }));
  const archivo = nombreArchivoReporte(tipo, params);
  $("#visor-png").href = "/reportes/" + archivo + ".png?t=" + Date.now();
  $("#visor-png").download = archivo + ".png";
  $("#visor-titulo").textContent = TITULOS_REPORTE[tipo] + "  ·  reportes/" + archivo + ".png";
  $("#visor").showModal();
}

function aplicarZoom(factor) {
  zoom = Math.min(6, Math.max(0.1, zoom * factor));
  $("#visor-imagen").style.width = anchoNatural * zoom + "px";
}

$("#visor-cerrar").addEventListener("click", () => $("#visor").close());
$("#visor-acercar").addEventListener("click", () => aplicarZoom(1.25));
$("#visor-alejar").addEventListener("click", () => aplicarZoom(0.8));

// Botones "Generar Grafico" sin parámetros
$$("button.grafico").forEach((b) =>
  b.addEventListener("click", seguro(() => mostrarReporte(b.dataset.reporte)))
);

// ---------------------------------------------------------------------------
// Acceso: login y registro
// ---------------------------------------------------------------------------

activarPestanas($("#vista-acceso"));

$("#panel-login").addEventListener("submit", seguro(async (e) => {
  e.preventDefault();
  const f = e.target;
  const msj = $("#mensaje-login");
  try {
    const r = await api("POST", "/api/login", { correo: f.correo.value.trim(), contrasena: f.contrasena.value });
    sesion = { token: r.token, rol: r.rol, id: r.id, nombre: r.nombre };
    sessionStorage.setItem("sesion", JSON.stringify(sesion));
    f.contrasena.value = "";
    msj.textContent = "";
    mostrarVista();
  } catch (err) {
    msj.textContent = err.message;
  }
}));

$("#panel-registro").addEventListener("submit", seguro(async (e) => {
  e.preventDefault();
  const f = e.target;
  const msj = $("#mensaje-registro");
  try {
    await api("POST", "/api/registro", {
      id: f.idUsuario.value ? Number(f.idUsuario.value) : 0,
      nombre: f.nombre.value.trim(),
      correo: f.correo.value.trim(),
      contrasena: f.contrasena.value,
    });
    msj.className = "mensaje ok";
    msj.textContent = "Registro exitoso. Ya puede iniciar sesión.";
    $("#panel-login").correo.value = f.correo.value.trim();
    f.reset();
  } catch (err) {
    msj.className = "mensaje";
    msj.textContent = err.message;
  }
}));

function cerrarSesionLocal() {
  sesion = null;
  sessionStorage.removeItem("sesion");
  mostrarVista();
}

$$("button.salir").forEach((b) =>
  b.addEventListener("click", async () => {
    await api("POST", "/api/logout").catch(() => {});
    cerrarSesionLocal();
  })
);

function mostrarVista() {
  $("#vista-acceso").classList.toggle("oculto", !!sesion);
  $("#vista-admin").classList.toggle("oculto", sesion?.rol !== "admin");
  $("#vista-artista").classList.toggle("oculto", sesion?.rol !== "artista");
  if (sesion?.rol === "admin") refrescarAdmin();
  if (sesion?.rol === "artista") {
    $("#nombre-artista").textContent = sesion.nombre;
    obraSel = null;
    seguro(cargarGaleria)();
  }
}

// ---------------------------------------------------------------------------
// Administrador
// ---------------------------------------------------------------------------

let usuarioSel = null;
let obraSelAdmin = null;

activarPestanas($("#vista-admin"), () => refrescarAdmin());

function refrescarAdmin() {
  seguro(cargarUsuarios)();
  seguro(cargarObrasAdmin)();
  seguro(cargarRecorridos)();
}

async function cargarUsuarios() {
  const { usuarios } = await api("GET", "/api/usuarios");
  if (!usuarios.some((u) => u.id === usuarioSel)) usuarioSel = null;
  llenarTabla($("#tabla-usuarios"), usuarios, (tr, u) => {
    celda(tr, u.id);
    celda(tr, u.nombre);
    celda(tr, u.correo);
    celda(tr, u.obras);
    const s = document.createElement("span");
    s.className = "semaforo";
    s.style.background = u.color;
    s.textContent = u.semaforo;
    tr.insertCell().appendChild(s);
  }, usuarioSel, (u) => (usuarioSel = u.id), "No hay usuarios. Registre uno o haga una carga masiva.");
}

$("#form-buscar").addEventListener("submit", seguro(async (e) => {
  e.preventDefault();
  const id = Number(e.target.idUsuario.value);
  const { usuario } = await api("GET", "/api/usuarios/" + id);
  usuarioSel = usuario.id;
  await cargarUsuarios();
  $("#tabla-usuarios tr.seleccionada")?.scrollIntoView({ block: "center" });
  aviso("Encontrado: " + usuario.nombre + " (" + usuario.correo + ")");
}));

$("#btn-registrar-usuario").addEventListener("click", seguro(async () => {
  const d = await pedirDatos("Registrar usuario", [
    { nombre: "id", etiqueta: "ID (opcional)", tipo: "number", placeholder: "Automático" },
    { nombre: "nombre", etiqueta: "Nombre", requerido: true },
    { nombre: "correo", etiqueta: "Correo", tipo: "email", requerido: true },
    { nombre: "contrasena", etiqueta: "Contraseña", requerido: true },
  ]);
  if (!d) return;
  await api("POST", "/api/registro", { ...d, id: d.id ? Number(d.id) : 0 });
  aviso("Usuario registrado.");
  await cargarUsuarios();
}));

$("#archivo-usuarios").addEventListener("change", seguro(async (e) => {
  const { texto } = await leerArchivo(e.target);
  const r = await api("POST", "/api/usuarios/carga", texto);
  aviso("Usuarios insertados: " + r.insertados + (r.errores ? "\n\nNo insertados:\n" + r.errores : ""), !!r.errores && r.insertados === 0);
  await cargarUsuarios();
}));

$("#btn-eliminar-usuario").addEventListener("click", seguro(async () => {
  if (usuarioSel === null) return aviso("Seleccione un usuario de la tabla.", true);
  if (!confirm("¿Eliminar al usuario " + usuarioSel + " y todas sus obras?")) return;
  await api("DELETE", "/api/usuarios/" + usuarioSel);
  aviso("Usuario eliminado.");
  usuarioSel = null;
  refrescarAdmin();
}));

async function cargarObrasAdmin() {
  const { obras } = await api("GET", "/api/obras");
  if (!obras.some((o) => o.id === obraSelAdmin)) obraSelAdmin = null;
  llenarTabla($("#tabla-obras-admin"), obras, (tr, o) => {
    celda(tr, o.codigo);
    celda(tr, o.titulo);
    celda(tr, o.artista);
    celda(tr, o.estado, "estado-" + o.estado);
    celda(tr, o.pixeles);
  }, obraSelAdmin, (o) => (obraSelAdmin = o.id), "Todavía no hay obras.");
}

async function evaluar(aprobar) {
  if (obraSelAdmin === null) return aviso("Seleccione una obra de la tabla.", true);
  await api("POST", "/api/obras/" + obraSelAdmin + "/evaluar", { aprobar });
  aviso(aprobar ? "Obra aceptada y registrada en la bitácora." : "Obra rechazada y registrada en la bitácora.");
  await cargarObrasAdmin();
}
$("#btn-aceptar").addEventListener("click", seguro(() => evaluar(true)));
$("#btn-rechazar").addEventListener("click", seguro(() => evaluar(false)));
$("#btn-ver-lienzo-admin").addEventListener("click", seguro(() => {
  if (obraSelAdmin === null) return aviso("Seleccione una obra de la tabla.", true);
  return mostrarReporte("matriz", { obra: obraSelAdmin });
}));

async function cargarRecorridos() {
  const r = await api("GET", "/api/recorridos?arbol=" + $("#select-arbol").value);
  $("#rec-preorden").textContent = r.preorden || "(vacío)";
  $("#rec-inorden").textContent = r.inorden || "(vacío)";
  $("#rec-postorden").textContent = r.postorden || "(vacío)";
}
$("#select-arbol").addEventListener("change", seguro(cargarRecorridos));

// ---------------------------------------------------------------------------
// Artista: galería
// ---------------------------------------------------------------------------

let obraSel = null; // obra seleccionada en la tabla

async function cargarGaleria() {
  const { obras, yo } = await api("GET", "/api/obras");
  $("#resumen-artista").textContent = "Obras: " + yo.obras + " · Semáforo: " + yo.semaforo;
  if (obraSel && !obras.some((o) => o.id === obraSel.id)) obraSel = null;
  llenarTabla($("#tabla-obras-artista"), obras, (tr, o) => {
    celda(tr, o.codigo);
    celda(tr, o.titulo);
    celda(tr, o.estado, "estado-" + o.estado);
    celda(tr, o.pixeles);
  }, obraSel?.id, (o) => (obraSel = o), "Aún no tiene obras. Importe un lienzo JSON.");
}

function exigirObra() {
  if (!obraSel) aviso("Seleccione una obra de la tabla.", true);
  return obraSel;
}

// Importar un lienzo JSON crea una obra nueva en la cartera del artista
$("#archivo-obra").addEventListener("change", seguro(async (e) => {
  const { nombre, texto } = await leerArchivo(e.target);
  const d = await pedirDatos("Importar obra", [
    { nombre: "titulo", etiqueta: "Título", valor: nombre.replace(/\.json$/i, ""), requerido: true },
  ]);
  if (!d) return;
  const { obra } = await api("POST", "/api/obras", { titulo: d.titulo, lienzo: texto });
  aviso("Obra importada con " + obra.pixeles + " píxeles.");
  obraSel = obra;
  await cargarGaleria();
}));

$("#btn-exportar").addEventListener("click", seguro(async () => {
  if (!exigirObra()) return;
  const texto = await api("GET", "/api/obras/" + obraSel.id + "/exportar", undefined, true);
  descargar(obraSel.titulo.replace(/[^\w\- ]+/g, "_") + ".json", texto);
}));

$("#btn-eliminar-obra").addEventListener("click", seguro(async () => {
  if (!exigirObra()) return;
  if (!confirm("¿Eliminar la obra " + obraSel.titulo + "?")) return;
  await api("DELETE", "/api/obras/" + obraSel.id);
  obraSel = null;
  await cargarGaleria();
}));

$("#btn-grafico-lienzo").addEventListener("click", seguro(() => {
  if (!exigirObra()) return;
  return mostrarReporte("matriz", { obra: obraSel.id });
}));

// ---------------------------------------------------------------------------
mostrarVista();
