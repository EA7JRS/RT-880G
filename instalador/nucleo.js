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
//EXPORTA
export { Radio, Practica, simbDe, SAT_LISTA, orbitas, orbitaDe, elige, listaSats, catnum, vorDe, vorFecha, vorArma, espera, MAX_SATS };
