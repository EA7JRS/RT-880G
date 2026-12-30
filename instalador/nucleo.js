// Copyright (C) 2026 Manuel - EA7JRS
// SPDX-License-Identifier: GPL-3.0-or-later
// El cable con la radio (emisora/src/enlace.h) y lo que se le carga. Sin página: lo usan index.html y prueba.mjs.
// Las tramas, y la elección de satélites, vienen del instalador de WAVE-X+.
const espera = ms => new Promise(r => setTimeout(r, ms));
const u16 = (b, o) => b[o] | b[o + 1] << 8, u32 = (b, o) => (u16(b, o) | u16(b, o + 2) << 16) >>> 0;
const MOTIVO = { 0: "la radio no ha podido escribir", 2: "ese sitio de la memoria está ocupado; no se toca", 3: "la batería está baja: cárgala antes" };

// enlace: { q: [], escribe(bytes), error }
class Radio {
  constructor(enlace, registro = () => {}) { this.e = enlace; this.reg = registro; this.turno = Promise.resolve(); this.repetidas = 0; }
  orden(c, datos = [], ms = 1500, veces = 3) { const f = () => this.#orden(c, datos, ms, veces); const r = this.turno.then(f, f); this.turno = r.catch(() => {}); return r; }
  #busca(quiere) {
    const q = this.e.q;
    for (let i = 0; i + 6 <= q.length; i++) {
      if (q[i] !== 0xAB || q[i + 1] !== 0xCD || q[i + 2] !== quiere) continue;
      const n = q[i + 3] | q[i + 4] << 8; if (n > 1100 || i + 6 + n > q.length) continue;
      let s = 0; for (let k = i + 2; k < i + 5 + n; k++) s += q[k];
      if ((s & 255) !== q[i + 5 + n]) continue;
      const r = Uint8Array.from(q.slice(i + 5, i + 5 + n)); q.splice(0, i + 6 + n); return r;
    }
    return null;
  }
  async #orden(c, datos, ms, veces) {
    const n = datos.length, f = new Uint8Array(6 + n), k = c.charCodeAt(0);
    f.set([0xAB, 0xCD, k, n & 255, n >> 8]); f.set(datos, 5);
    let s = 0; for (let i = 2; i < 5 + n; i++) s += f[i]; f[5 + n] = s & 255;
    for (let v = 0; v < veces; v++) {
      if (this.e.error) throw new Error("se ha cerrado el puerto: ¿se ha soltado el cable?");
      if (v) { this.repetidas++; this.reg("repito " + c + " (" + v + ")"); await espera(350); }        // la radio suelta una trama a medias a los 300 ms
      this.e.q.length = 0;
      if (!v || f.length <= 64) await this.e.escribe(f);
      else for (let i = 0; i < f.length; i += 16) { await this.e.escribe(f.subarray(i, i + 16)); await espera(3); }       // despacio, por si se pierden bytes
      for (const t = performance.now(); performance.now() - t < ms;) { const r = this.#busca(k | 0x80); if (r) return r; await espera(5); }
    }
    throw new Error("la radio no contesta");
  }
  async quien() {
    const b = await this.orden("I");
    let nombre = ""; for (let i = 0; i < 24 && b[i]; i++) nombre += String.fromCharCode(b[i]);
    if (!nombre.startsWith("RT-880G")) throw new Error("esta radio no es una RT-880G con nuestro firmware: contesta «" + nombre + "»");
    if (b.length < 48 || b[24] !== 1) throw new Error("el firmware de la radio y esta página son de versiones distintas");
    return { nombre, ajustes: b[25], datos: b[26], sats: b[27], vor: u16(b, 28), simb: u16(b, 30), fecha: u32(b, 32), crc: u32(b, 36), flash: u32(b, 40), simbCrc: u32(b, 44) };
  }
  // El archivo, por sectores; el de la cabecera, al final. Si se corta, la radio lo da por no cargado
  async #porSectores(orden, dat, avance) {
    const k = Math.ceil(dat.length / 4096);
    for (let i = 1; i <= k; i++) for (let p = 0; p < 4; p++) {
      const s = i % k, d = new Uint8Array(1027).fill(255); d.set([s, 0, p]); d.set(dat.subarray(4096 * s + 1024 * p, 4096 * s + 1024 * p + 1024), 3);
      const r = await this.orden(orden, d, 4000);
      if (r[0] !== 1) throw new Error(MOTIVO[r[0]] || MOTIVO[0]);
      avance(((i - 1) * 4 + p + 1) / (4 * k));
    }
    return this.quien();
  }
  async cargaVor(dat, avance = () => {}) {
    const q = await this.#porSectores("v", dat, avance);
    if (q.crc !== u32(dat, 12) || q.vor !== u16(dat, 6)) throw new Error("lo que ha quedado en la radio no es lo enviado: vuelve a cargarlo");
    return q;
  }
  async cargaSimb(dat, avance = () => {}) {        // los símbolos APRS (emisora/src/simb.h): orden 's', igual que los VOR
    const q = await this.#porSectores("s", dat, avance);
    if (q.simbCrc !== u32(dat, 12) || q.simb !== u16(dat, 6)) throw new Error("los símbolos que han quedado en la radio no son los enviados: vuelve a cargarlos");
    return q;
  }
  async cargaSats(lista) {
    const r = await this.orden("u", lista, 4000);
    if (r[0] !== 1) throw new Error(MOTIVO[r[0]] || MOTIVO[0]);
    return this.quien();
  }
}
const vorFecha = f => f ? String(f % 100).padStart(2, "0") + "-" + String(Math.floor(f / 100) % 100).padStart(2, "0") + "-" + Math.floor(f / 10000) : "";
const vorDe = dat => ({ vor: u16(dat, 6), fecha: u32(dat, 8), crc: u32(dat, 12) });
const simbDe = dat => ({ simb: u16(dat, 6), crc: u32(dat, 12) });

// ---- satélites: los que se trabajan con una portátil, con su frecuencia, tono y nota ----
// La misma lista que SatCore del instalador de WAVE-X+ (tools/flasher-template.html): se cambia allí primero
const MAX_SATS = 10;
const SAT_LISTA = [
  { nombre: "ISS", norad: 25544, alias: ["ISS"], tipo: "fm", down: 437800000, up: 145990000, tono: 670, nota: "FM rptr", si: 1, info: "repetidor de banda cruzada; apagado en paseos espaciales y atraques" },
  { nombre: "SO-50", norad: 27607, alias: ["SO-50", "SAUDISAT 1C"], tipo: "fm", down: 436795000, up: 145850000, tono: 670, nota: "74.4 arms", si: 1, info: "2 s de 74,4 Hz arman 10 minutos" },
  { nombre: "AO-91", norad: 43017, alias: ["AO-91", "RADFXSAT", "FOX-1B"], tipo: "fm", down: 145960000, up: 435250000, tono: 670, nota: "Sunlit", si: 1, info: "solo al sol, no en eclipse" },
  { nombre: "AO-123", norad: 61781, alias: ["AO-123", "ASRTU-1"], tipo: "fm", down: 435400000, up: 145850000, tono: 670, nota: "FM rptr", si: 1, info: "" },
  { nombre: "SO-131", norad: 101101, alias: ["SO-131", "UNNE-1B", "HADES-E2"], tipo: "fm", down: 436888000, up: 145925000, tono: 0, nota: "No Wed", si: 0, info: "AMSAT-EA; voz FM todos los días menos el miércoles. Aún sin órbita publicada: hace falta un archivo TLE que la tenga" },
  { nombre: "ISS APRS", norad: 25544, alias: ["ISS"], tipo: "aprs", down: 145825000, up: 145825000, tono: 0, nota: "APRS ARISS", si: 1, info: "digipetidor RS0ISS, AFSK 1200, ruta ARISS" },
  { nombre: "SONATE-2", norad: 59112, alias: ["SONATE-2"], tipo: "aprs", down: 145825000, up: 145825000, tono: 0, nota: "APRS", si: 0, info: "digipetidor DP0SNX, AFSK 1200, cuando está encendido" },
  { nombre: "NO-44", norad: 26931, alias: ["NO-44", "PCSAT"], tipo: "aprs", down: 145827000, up: 145827000, tono: 0, nota: "APRS W3ADO", si: 0, info: "PCSAT-1, AFSK 1200, solo al sol" },
  { nombre: "CAS-3H", norad: 40908, alias: ["CAS-3H", "LILACSAT-2"], tipo: "fm", down: 437200000, up: 144350000, tono: 0, nota: "No sched", si: 0, info: "LilacSat-2; sin horario fijo, baliza cuando está apagado" },
  { nombre: "RS95S", norad: 67291, alias: ["RS95S", "QMR-KWT-2"], tipo: "fm", down: 436950000, up: 145920000, tono: 670, nota: "Testing", si: 0, info: "encendido en pruebas" },
  { nombre: "PO-101", norad: 43678, alias: ["PO-101", "DIWATA-2"], tipo: "fm", down: 145900000, up: 437500000, tono: 1413, nota: "Scheduled", si: 0, info: "Diwata-2; por horario, y fallando" },
  { nombre: "IO-86", norad: 40931, alias: ["IO-86", "LAPAN-A2"], tipo: "fm", down: 435880000, up: 145880000, tono: 885, nota: "Equatorial", si: 0, info: "LAPAN-A2; solo a menos de 30° del ecuador" },
];
function lineaBuena(l, c) {
  if (!l || l.length < 69 || l[0] !== c || l[1] !== " ") return false;
  let s = 0; for (let i = 0; i < 68; i++) { const x = l[i]; if (x >= "0" && x <= "9") s += +x; else if (x === "-") s++; }
  return l[68] === String(s % 10);
}
function catnum(l1) {     // columnas 3-7, también Alpha-5 para los de más de 99999 (A1101 = 101101)
  const f = l1.slice(2, 7).trim(); if (!f) return 0;
  if (/^[A-Z]/.test(f)) { const a = "ABCDEFGHJKLMNPQRSTUVWXYZ".indexOf(f[0]); return a < 0 ? 0 : (a + 10) * 10000 + (parseInt(f.slice(1), 10) || 0); }
  return parseInt(f, 10) || 0;
}
// Órbitas de un texto: el sats_all.txt de APRS LoRa+ (S|norad|nombre|... y las dos líneas), el nasabare.txt de AMSAT
// o cualquier TLE de tres líneas. Fuera las que llevan una suma mal
function orbitas(texto) {
  const l = texto.split(/\r?\n/).map(x => x.trimEnd()), r = [];
  for (let i = 0; i + 1 < l.length; i++) {
    if (!lineaBuena(l[i], "1") || !lineaBuena(l[i + 1], "2") || l[i].slice(2, 7) !== l[i + 1].slice(2, 7)) continue;
    let n = i > 0 ? l[i - 1].trim() : "";
    if (/^[12] /.test(n) || n.startsWith("T|")) n = "";
    if (n.startsWith("S|")) n = (n.split("|")[2] || "").trim();
    r.push({ nombre: n.replace(/^0 /, "").toUpperCase(), norad: catnum(l[i]), l1: l[i].slice(0, 69), l2: l[i + 1].slice(0, 69) }); i++;
  }
  return r;
}
const palabra = (a, n) => new RegExp("(^|[^A-Z0-9])" + a.replace(/[-.]/g, "[-. ]?") + "($|[^A-Z0-9])").test(n);
const orbitaDe = (s, orb) => orb.find(o => o.norad === s.norad) || orb.find(o => o.nombre && s.alias.some(a => palabra(a.toUpperCase(), o.nombre))) || null;
// Los marcados (por nombre) con su órbita, para listaSats; los que no la tienen, aparte
function elige(nombres, orb) {
  const sats = [], faltan = [];
  for (const s of SAT_LISTA.filter(x => nombres.includes(x.nombre)).slice(0, MAX_SATS)) {
    const o = orbitaDe(s, orb); if (!o) { faltan.push(s.nombre); continue; }
    sats.push({ nombre: s.nombre, l1: o.l1, l2: o.l2, tx: { down: s.down, up: s.up, tono: s.tono, modo: s.nota } });
  }
  return { sats, faltan };
}
// La lista «WXTL» de sats.c: nombre 0-15, línea 1 16-85, línea 2 86-155, bajada 156, subida 160, tono 164 (décimas), nota 166-175
function listaSats(sats) {
  if (!sats.length || sats.length > MAX_SATS) throw new Error("elige de 1 a " + MAX_SATS + " satélites");
  const b = new Uint8Array(16 + 176 * sats.length), v = new DataView(b.buffer), pon = (o, s, n) => { for (let i = 0; i < s.length && i < n; i++) b[o + i] = s.charCodeAt(i) & 127; };
  pon(0, "WXTL", 4); v.setUint16(4, sats.length, true); b[8] = 176;
  sats.forEach((s, i) => {
    const o = 16 + 176 * i; pon(o, s.nombre, 15); pon(o + 16, s.l1, 69); pon(o + 86, s.l2, 69);
    if (s.tx) { v.setUint32(o + 156, s.tx.down, true); v.setUint32(o + 160, s.tx.up, true); v.setUint16(o + 164, s.tx.tono, true); pon(o + 166, s.tx.modo, 10); }
  });
  return b;
}

// ---- la radio de práctica: el código de la radio, compilado a WebAssembly ----
class Practica {
  static async nueva(wasm, ocupada = 0) { const p = new Practica(); p.q = []; p.x = (await WebAssembly.instantiate(wasm, {})).instance.exports; p.x.nueva(ocupada); p.ruido = null; p.pausa = 0; return p; }
  async escribe(b) {
    for (let i = 0; i < b.length; i++) { const c = this.ruido ? this.ruido(b[i], "ida") : b[i]; if (c >= 0) this.x.recibe(c); }
    if (this.pausa) await espera(b.length * this.pausa);
    const n = this.x.coge(), m = new Uint8Array(this.x.memory.buffer, this.x.salida(), n);
    for (const v of m) { const c = this.ruido ? this.ruido(v, "vuelta") : v; if (c >= 0) this.q.push(c); }
    this.x.tic(b.length > 64 ? 0 : 1);
  }
  nombres() { const r = []; for (let i = 0, p; (p = this.x.sat(i)); i++) { const m = new Uint8Array(this.x.memory.buffer, p, 16); r.push(String.fromCharCode(...m.subarray(0, m.indexOf(0)))); } return r; }
  async cierra() {}
}
// ---- VOR de un navaids.csv de OurAirports: lo mismo que tools/navaids/vor_flash.py, byte a byte ----
const LETRAS = "\0ABCDEFGHIJKLMNOPQRSTUVWXYZ -/.'", VOR_TOPE = 15 * 4096;
let CRCT = null;
function crc32(b) {
  if (!CRCT) { CRCT = new Uint32Array(256); for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ c >>> 1 : c >>> 1; CRCT[n] = c >>> 0; } }
  let c = 0xFFFFFFFF; for (const x of b) c = CRCT[(c ^ x) & 255] ^ c >>> 8; return (c ^ 0xFFFFFFFF) >>> 0;
}
const redondea = x => (Math.abs(x % 1) === 0.5 ? 2 * Math.round(x / 2) : Math.round(x));        // el round() de Python: mitades al par
function limpio(s) {
  s = s.normalize("NFKD").replace(/[^\x00-\x7f]/g, "").toUpperCase();
  s = [...s].map(c => (c !== "\0" && LETRAS.includes(c) ? c : " ")).join("").split(" ").filter(Boolean).join(" ");
  if (s.length <= 12) return s;
  let q = s.slice(0, 12);
  if (s[12] !== " " && q.slice(4).includes(" ")) q = q.slice(0, q.lastIndexOf(" "));
  q = q.replace(/[ \-\/.]+$/, "");
  while (["DE", "DEL", "LA", "DU", "OF"].includes(q.split(" ").at(-1))) q = q.slice(0, q.lastIndexOf(" "));
  return q;
}
function csvFilas(t) {      // RFC 4180: comillas, comas y saltos de línea dentro de un campo
  const r = []; let f = [], c = "", dentro = false;
  for (let i = 0; i < t.length; i++) {
    const x = t[i];
    if (dentro) { if (x === '"') { if (t[i + 1] === '"') { c += '"'; i++; } else dentro = false; } else c += x; }
    else if (x === '"') dentro = true;
    else if (x === ",") { f.push(c); c = ""; }
    else if (x === "\n" || x === "\r") { if (x === "\r" && t[i + 1] === "\n") i++; f.push(c); r.push(f); f = []; c = ""; }
    else c += x;
  }
  if (c || f.length) { f.push(c); r.push(f); }
  return r;
}
const gradosAip = s => (parseInt(s.slice(0, -7), 10) + parseInt(s.slice(-7, -5), 10) / 60 + parseFloat(s.slice(-5, -1)) / 3600) * ("NE".includes(s.at(-1)) ? 1 : -1);
function vorArma(csv, aip, fecha) {
  const es = {}, filas = new Map(), mete = f => filas.set(f.join("\u0001"), f);
  for (const l of aip.split(/\r?\n/)) {
    if (!l || l.startsWith("#")) continue;
    const [i, nom, mhz, la, lo, v] = l.split(";");
    es[i] = [Math.floor((redondea(parseFloat(mhz) * 1000) - 108000) / 50), i, limpio(nom), redondea(gradosAip(la) * 1e4), redondea(gradosAip(lo) * 1e4), parseInt(v, 10) * 10 + 512];
    mete(es[i]);
  }
  const t = csvFilas(csv.replace(/^\uFEFF/, "")), cab = t.shift() || [], col = k => cab.indexOf(k);
  const K = ["ident", "frequency_khz", "type", "iso_country", "latitude_deg", "longitude_deg", "slaved_variation_deg", "name"].map(col);
  if (K.some(k => k < 0)) throw new Error("no es el navaids.csv de OurAirports: le faltan columnas");
  for (const x of t) {
    if (x.length < cab.length) continue;
    const [i, fk, ty, pais, sla, slo, sv, nom] = K.map(k => x[k]), khz = fk ? Number(fk) : 0;
    if (!ty.startsWith("VOR") || !/^[A-Z]{2,3}$/.test(i) || pais === "ES") continue;
    if (!Number.isInteger(khz) || khz < 108000 || khz > 117950 || khz % 50) continue;
    const la = redondea(parseFloat(sla) * 1e4), lo = redondea(parseFloat(slo) * 1e4);
    if (!(Math.abs(la) <= 900000 && Math.abs(lo) <= 1800000)) continue;
    if (es[i] && Math.hypot(la - es[i][3], lo - es[i][4]) < 1e4) continue;
    const v = !sv || Math.abs(parseFloat(sv)) > 51 ? 1023 : redondea(parseFloat(sv) * 10) + 512;
    mete([(khz - 108000) / 50, i, limpio(nom), la, lo, v]);
  }
  const cmp = (a, b) => { for (let j = 0; j < 6; j++) if (a[j] !== b[j]) return a[j] < b[j] ? -1 : 1; return 0; };
  const L = [...filas.values()].sort(cmp), n = L.length, d = new Uint8Array(16 + 402 + 16 * n), dv = new DataView(d.buffer);
  if (d.length + 4 > VOR_TOPE) throw new Error(n + " VOR: no caben en la radio");
  const ind = new Array(201).fill(0);
  L.forEach(([c, i, nom, la, lo, v], j) => {
    ind[c + 1]++;
    let k = 0n; for (const q of i.padEnd(3, "\0")) k = k * 27n + BigInt(LETRAS.indexOf(q));
    let m = 0n; [...nom].forEach((q, z) => { m |= BigInt(LETRAS.indexOf(q)) << BigInt(5 * z); });
    let w = k | BigInt(la + 900000) << 15n | BigInt(lo + 1800000) << 36n | BigInt(v) << 58n | m << 68n;
    for (let b = 0; b < 16; b++) { d[418 + 16 * j + b] = Number(w & 255n); w >>= 8n; }
  });
  for (let c = 0; c < 200; c++) ind[c + 1] += ind[c];
  ind.forEach((x, c) => dv.setUint16(16 + 2 * c, x, true));
  d.set([86, 79, 82, 83], 0); dv.setUint16(4, 1, true); dv.setUint16(6, n, true); dv.setUint32(8, Number(fecha.replaceAll("-", "")), true);
  dv.setUint32(12, crc32(d.subarray(16)), true);
  const r = new Uint8Array(d.length + 4); r.set(d.subarray(0, 16)); new DataView(r.buffer).setUint32(16, crc32(d.subarray(0, 16)), true); r.set(d.subarray(16), 20);
  return r;
}

// ---- firmware: el cargador de arranque de Radtel (docs/drivers/11-arranque-carga.md), lo mismo que tools/rt880_carga.py ----
// La radio apagada; se enciende con la PTT pulsada. preparar (39 33 05 10) ×3, borrar (39 33 05 55), 246 bloques
// (57, desplazamiento de 16 bits, 1024 bytes, suma), cada uno con su 06 y 0,2 s de pausa; al final, dos 06.
// Suma: la de los bytes + 0x52 (RT-880G y RT-880), o + 0 (UV-98 y las primeras de serie menor de 300). Se averigua sola
// con el primer preparar, que no borra nada.
const BLOQUE = 1024, BLOQUES = 246, ACK = 0x06, SEMILLAS = [0x52, 0];
const TAMANO = BLOQUE * BLOQUES, APP0 = 0x08002800, RAM0 = 0x20000000, RAM1 = RAM0 + 48 * 1024;
const FABRICA = {       // tools/rt880_copia.py FACTORY
  "eaef215cc7084dcd94281bbffb7ab6e2dd1e79ce135f01c90e3dbc691dd16bfc": "1.16 (250915)",
  "59f4e40989c8d28b8573a4f2a5b16defcb589a7dbb59adb1a3c628472b22696c": "1.15 (250612)",
  "c073f3dd7fbc362520889669228a42744a84a58c0b3709daab5af8eef403db0f": "1.14 (250612), RT-880 y RT-880G",
  "225c49e8ad7c6add8671893c5b80306ae020530dd59fe520549a33f0dcbc54d9": "1.12 (250530), RT-880G",
  "13999523e1eb678e8f6f5f4b385f0c835fbdf91e87545e1b09b9b5f039bcffd2": "1.12A (250530), RT-880",
};
const hex = b => [...b].map(x => x.toString(16).padStart(2, "0")).join("");
const sha256 = async b => hex(new Uint8Array(await crypto.subtle.digest("SHA-256", b)));
// Lo mismo que imagen() de tools/verify_release.py: lista de fallos, vacía si la imagen está bien
function revisaImagen(d) {
  const f = [];
  if (d.length !== TAMANO) f.push("tamaño " + d.length + " bytes; el cargador espera " + TAMANO + " (246 bloques)");
  if (d.length < 8) return f.concat("sin tabla de vectores");
  const sp = u32(d, 0), reset = u32(d, 4), r = (reset & ~1) >>> 0, h = x => "0x" + x.toString(16).toUpperCase().padStart(8, "0");
  if (!(sp > RAM0 && sp < RAM1) || sp & 7) f.push("pila inicial " + h(sp) + " fuera de la RAM, sin alinear a 8, o en el final justo (con ella el cargador de Radtel no arranca la aplicación)");
  if (!(reset & 1)) f.push("arranque " + h(reset) + " sin el bit Thumb");
  if (r < APP0 || r - APP0 >= d.length) f.push("arranque " + h(reset) + " fuera de la imagen");
  else if (u32(d, r - APP0) === 0xFFFFFFFF) f.push("el arranque cae en flash vacía");
  if (d.subarray(0, 1024).every(x => x === 255)) f.push("el primer bloque está vacío");
  return f;
}
// La línea de SHA256SUMS de ese archivo: null si cuadra, o el motivo
function revisaSumas(texto, nombre, sha) {
  for (const l of texto.split(/\r?\n/)) {
    const p = l.trim().split(/\s+/);
    if (p.length === 2 && p[1].replace(/^\*/, "") === nombre) return p[0].toLowerCase() === sha ? null : "el SHA-256 no coincide con el de SHA256SUMS";
  }
  return nombre + " no está en SHA256SUMS";
}
// La firma SSHSIG de ssh-keygen -Y sign (Ed25519, espacio rt880g) sobre SHA256SUMS, con la clave de keys/allowed_signers
const sshCad = (b, o) => { const n = (b[o] << 24 | b[o + 1] << 16 | b[o + 2] << 8 | b[o + 3]) >>> 0; return [b.subarray(o + 4, o + 4 + n), o + 4 + n]; };
const sshMete = (...partes) => { const t = partes.reduce((a, x) => a + 4 + x.length, 0), r = new Uint8Array(t); let o = 0; for (const x of partes) { r.set([x.length >>> 24, x.length >> 16 & 255, x.length >> 8 & 255, x.length & 255], o); r.set(x, o + 4); o += 4 + x.length; } return r; };
const txt = s => new TextEncoder().encode(s), b64 = s => Uint8Array.from(atob(s.replace(/\s+/g, "")), c => c.charCodeAt(0)), igual = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);
async function revisaFirma(sumas, armada, firmantes, quien = "EA7JRS", espacio = "rt880g") {
  const clave = firmantes.split(/\r?\n/).map(l => l.trim().split(/\s+/)).find(p => p[0] === quien && p.includes("ssh-ed25519") && (!p[1].startsWith("namespaces=") || p[1].includes(espacio)));
  if (!clave) return "no hay clave pública de " + quien + " (keys/allowed_signers)";
  const pub = b64(clave[clave.indexOf("ssh-ed25519") + 1]);
  const m = /-----BEGIN SSH SIGNATURE-----([\s\S]*?)-----END SSH SIGNATURE-----/.exec(armada); if (!m) return "la firma no es de ssh-keygen";
  const b = b64(m[1]); if (new TextDecoder().decode(b.subarray(0, 6)) !== "SSHSIG") return "la firma no es de ssh-keygen";
  let o = 10, pk, es, res, alg, sig; [pk, o] = sshCad(b, o); [es, o] = sshCad(b, o); [res, o] = sshCad(b, o); [alg, o] = sshCad(b, o); [sig, o] = sshCad(b, o);
  if (!igual(pk, pub)) return "firmada con otra clave";
  if (new TextDecoder().decode(es) !== espacio) return "firma de otro espacio de nombres";
  const halg = new TextDecoder().decode(alg); if (halg !== "sha512" && halg !== "sha256") return "algoritmo " + halg + " no admitido";
  const [tipo, o2] = sshCad(sig, 0), [s64] = sshCad(sig, o2); if (new TextDecoder().decode(tipo) !== "ssh-ed25519") return "la firma no es Ed25519";
  const [, o3] = sshCad(pk, 0), [crudo] = sshCad(pk, o3);
  const h = new Uint8Array(await crypto.subtle.digest(halg === "sha512" ? "SHA-512" : "SHA-256", sumas));
  const datos = new Uint8Array([...txt("SSHSIG"), ...sshMete(es, res, alg, h)]);
  let k; try { k = await crypto.subtle.importKey("raw", crudo, { name: "Ed25519" }, false, ["verify"]); } catch { return "este navegador no comprueba firmas Ed25519: usa Chrome o Edge al día"; }
  return (await crypto.subtle.verify({ name: "Ed25519" }, k, s64, datos)) ? null : "firma no válida";
}
// Qué es la imagen y si se puede cargar: { sha, que, fallos }. sumas y firma: textos de la release, si los hay
async function queImagen(d, nombre, { sumas = "", firma = "", firmantes = "", propia = false } = {}) {
  const sha = await sha256(d), fallos = revisaImagen(d);
  if (FABRICA[sha]) return { sha, que: "imagen de fábrica " + FABRICA[sha], fallos, fabrica: true };
  if (sumas) {
    const e = revisaSumas(sumas, nombre, sha); if (e) fallos.push(e);
    if (firma) { const e2 = await revisaFirma(txt(sumas), firma, firmantes); if (e2) fallos.push(e2); else return { sha, que: "release de EA7JRS, firmada", fallos, firmada: true }; }
    else if (!propia) fallos.push("falta SHA256SUMS.sig, la firma de la release; si la has compilado tú, marca «compilada por mí»");
    return { sha, que: "release de EA7JRS" + (firma ? "" : " sin firma"), fallos };
  }
  if (propia) return { sha, que: "compilada por ti, sin firma", fallos };
  return { sha, que: "imagen desconocida", fallos: fallos.concat("no es de fábrica ni de una release: si la has compilado tú, marca «compilada por mí»") };
}
class Cargador {
  // enlace: { q: [], escribe(bytes), error }; semilla null: se averigua. pausa: ms tras cada 06 de un bloque
  constructor(enlace, { semilla = null, pausa = 200, intentos = 5, reg = () => {}, avance = () => {}, espera: e = 5000 } = {}) {
    Object.assign(this, { e: enlace, s: semilla, pausa, intentos, reg, avance, limite: e });
  }
  static trama(tipo, dir, datos, s) { const t = new Uint8Array(4 + datos.length); t.set([tipo, dir >> 8 & 255, dir & 255]); t.set(datos, 3); let x = s; for (let i = 0; i < t.length - 1; i++) x += t[i]; t[t.length - 1] = x & 255; return t; }
  async #lee(ms) {
    const q = this.e.q, t = performance.now();
    while (performance.now() - t < ms) { const i = q.indexOf(ACK); if (i >= 0 || q.length >= 64) return Uint8Array.from(q.splice(0, i >= 0 ? i + 1 : q.length)); await espera(5); }
    return Uint8Array.from(q.splice(0, q.length));
  }
  async #envia(t, que, ms = this.limite) {
    if (this.e.error) throw new Error("se ha cerrado el puerto: ¿se ha soltado el cable?");
    await this.e.escribe(t); const r = await this.#lee(ms);
    if (r.length !== 1 || r[0] !== ACK) this.reg(que + ": recibido " + (hex(r) || "nada"));
    if (r.length && r.at(-1) === ACK && r.subarray(0, -1).every(x => x === 0 || x === 255)) return;
    const e = new Error(que + ": "); e.tipo = "fallo";
    if (r.length && igual(r.subarray(0, 5), t.subarray(0, Math.min(5, r.length)))) { e.message += "vuelve nuestra propia orden: la radio no está en modo de carga, o el cable no hace contacto"; e.tipo = "eco"; throw e; }
    if (r.at(-1) === 0x87) { e.message += "la radio lo rechaza (87)"; e.tipo = "rechazo"; throw e; }
    if (que.startsWith("bloque")) { e.message += r.length ? "la radio contesta " + hex(r) + " en lugar de 06" : "la radio no contesta"; e.tipo = "rechazo"; throw e; }
    e.message += r.length ? "respuesta " + hex(r) + " en lugar de 06" : "la radio no contesta"; e.tipo = r.length ? "fallo" : "mudo"; throw e;
  }
  async #prepara() {       // el primero con cada semilla posible hasta que una conteste; luego los otros dos, como el actualizador
    for (const s of this.s === null ? SEMILLAS : [this.s]) {
      try { await this.#envia(Cargador.trama(0x39, 0x3305, [0x10], s), "preparar", 1000); this.s = s; break; }
      catch (e) { if (e.tipo !== "mudo" || s === (this.s === null ? SEMILLAS.at(-1) : this.s)) throw e; this.reg("sin respuesta con la suma 0x" + s.toString(16) + ": pruebo otra"); }
    }
    for (let k = 0; k < 2; k++) { await espera(k ? 170 : 6); await this.#envia(Cargador.trama(0x39, 0x3305, [0x10], this.s), "preparar", 1000); }
  }
  async #una(img) {
    await this.#prepara();
    await this.#envia(Cargador.trama(0x39, 0x3305, [0x55], this.s), "borrar", 15000);       // desde aquí la radio ya no tiene aplicación
    for (let n = 0; n < BLOQUES; n++) {
      await espera(this.pausa);
      await this.#envia(Cargador.trama(0x57, n * BLOQUE, img.subarray(n * BLOQUE, (n + 1) * BLOQUE), this.s), "bloque " + (n + 1) + " de " + BLOQUES);
      this.avance((n + 1) / BLOQUES);
    }
    const fin = await this.#lee(2000); return fin.length === 1 && fin[0] === ACK;       // el segundo 06: hecho
  }
  async carga(img) {
    if (img.length !== TAMANO) throw new Error("la imagen no tiene 246 bloques");
    for (let v = 1; ; v++) {
      try { return await this.#una(img); }
      catch (e) {
        if (e.tipo !== "rechazo") throw e;
        if (v === this.intentos) throw new Error(e.message + "; " + v + " intentos. Repite: la radio sigue en modo de carga");
        this.reg(e.message + ": empiezo otra vez (" + (v + 1) + " de " + this.intentos + ")"); await espera(2000); this.e.q.length = 0;
      }
    }
  }
}
// Modelos: lo que cambia es la suma de la carga (sola) y lo que el firmware sabe de la radio
const MODELOS = {
  "RT-880G": "con GPS y módem APRS. Probada en la radio de Manuel",
  "RT-880": "sin GPS ni módem APRS (misma placa base). El firmware arranca, pero sin probar en una radio: carga antes el diagnóstico y guarda su informe",
};
//EXPORTA
export { Cargador, queImagen, revisaImagen, revisaSumas, revisaFirma, sha256, FABRICA, MODELOS, TAMANO, Radio, Practica, simbDe, SAT_LISTA, orbitas, orbitaDe, elige, listaSats, catnum, vorDe, vorFecha, vorArma, espera, MAX_SATS };
