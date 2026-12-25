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
    return { nombre, ajustes: b[25], datos: b[26], sats: b[27], vor: u16(b, 28), fecha: u32(b, 32), crc: u32(b, 36), flash: u32(b, 40) };
  }
  // El archivo, por sectores; el de la cabecera, al final. Si se corta, la radio lo da por no cargado
  async cargaVor(dat, avance = () => {}) {
    const k = Math.ceil(dat.length / 4096);
    for (let i = 1; i <= k; i++) for (let p = 0; p < 4; p++) {
      const s = i % k, d = new Uint8Array(1027).fill(255); d.set([s, 0, p]); d.set(dat.subarray(4096 * s + 1024 * p, 4096 * s + 1024 * p + 1024), 3);
      const r = await this.orden("v", d, 4000);
      if (r[0] !== 1) throw new Error(MOTIVO[r[0]] || MOTIVO[0]);
      avance(((i - 1) * 4 + p + 1) / (4 * k));
    }
    const q = await this.quien();
    if (q.crc !== u32(dat, 12) || q.vor !== u16(dat, 6)) throw new Error("lo que ha quedado en la radio no es lo enviado: vuelve a cargarlo");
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

// ---- satélites ----
const MAX_SATS = 10;
const PRIMERO = ["ISS", "SO-50", "RS-44", "AO-123", "PO-101", "SO-124", "SO-125", "AO-91", "FO-29", "IO-117", "AO-27", "AO-73", "TO-108", "JO-97", "AO-7", "MO-122"];
function corto(n) {
  if (/\bISS\b/.test(n)) return "ISS";
  let m = n.match(/\(([A-Z]{1,3}-?\d[A-Z0-9]*)\)/); if (m) return m[1];
  m = n.match(/^([A-Z]{1,3}-\d+[A-Z]?)\b/); return m ? m[1] : n;
}
function lineaBuena(l, c) {
  if (!l || l.length < 69 || l[0] !== c || l[1] !== " ") return false;
  let s = 0; for (let i = 0; i < 68; i++) { const x = l[i]; if (x >= "0" && x <= "9") s += +x; else if (x === "-") s++; }
  return l[68] === String(s % 10);
}
const seOye = hz => hz >= 136e6 && hz <= 174e6 || hz >= 400e6 && hz <= 480e6;
// De los transmisores del satélite, el que más sirve en una portátil: repetidor FM, transpondedor, digipeater, y si no, lo que se oiga
function mejorTx(lineas) {
  let m = null;
  for (const l of lineas) {
    const f = l.split("|"); if (f.length < 9) continue;
    const up = (+f[1] + +f[2]) / 2, down = (+f[3] + +f[4]) / 2, modo = f[5]; if (!seOye(down)) continue;
    const p = up && modo === "FM" ? 5 : up && /USB|LSB|SSB/.test(modo) ? 4 : up && modo === "AFSK" ? 3 : modo === "FM" ? 2 : /CW|SSTV|AFSK/.test(modo) ? 1 : 0;
    if (!m || p > m.p) m = { p, up: Math.round(up), down: Math.round(down), modo, tono: +f[9] || 0 };
  }
  return m;
}
// El sats_all.txt de APRS LoRa+ (S| y T|) o un TLE normal de tres líneas. Fuera los que llevan una suma mal
function leeSats(texto) {
  const l = texto.split(/\r?\n/).map(s => s.trimEnd()), r = [], propio = l.some(x => x.startsWith("S|"));
  for (let i = 0; i + 2 < l.length; i++) {
    const l1 = l[i + 1], l2 = l[i + 2];
    if (!lineaBuena(l1, "1") || !lineaBuena(l2, "2") || l1.slice(2, 7) !== l2.slice(2, 7)) continue;
    let nombre = l[i].replace(/^0 /, "").trim(), tx = null, aficion = true;
    if (propio) {
      if (!l[i].startsWith("S|")) continue;
      const f = l[i].split("|"); nombre = f[2].trim(); aficion = /a/.test(f[4] || "");
      const t = []; for (let k = i + 3; k < l.length && l[k].startsWith("T|"); k++) t.push(l[k]);
      tx = mejorTx(t); if (!tx) continue;
    }
    if (!nombre || !aficion) continue;
    nombre = corto(nombre); if (r.some(x => x.nombre === nombre)) continue;
    r.push({ nombre, l1: l1.slice(0, 69), l2: l2.slice(0, 69), tx });
    i += 2;
  }
  const orden = s => { const k = PRIMERO.indexOf(s.nombre); return k >= 0 ? k : 100 - (s.tx ? s.tx.p : 0); };
  return r.sort((a, b) => orden(a) - orden(b));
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
//EXPORTA
export { Radio, Practica, leeSats, listaSats, vorDe, vorFecha, espera, MAX_SATS };
