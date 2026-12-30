// Copyright (C) 2026 Manuel - EA7JRS
// SPDX-License-Identifier: GPL-3.0-or-later
// El instalador contra el código de la radio: node prueba.mjs radio.wasm vor.dat
import { readFileSync } from "node:fs";
import { Cargador, queImagen, revisaImagen, revisaFirma, sha256, TAMANO, Radio, Practica, simbDe, SAT_LISTA, orbitas, elige, listaSats, catnum, vorDe, vorArma } from "./nucleo.js";
const wasm = readFileSync(process.argv[2]), dat = new Uint8Array(readFileSync(process.argv[3])), simb = new Uint8Array(readFileSync(process.argv[4]));
let n = 0, mal = 0; const V = (c, t) => { n++; if (!c) { mal++; console.log("FALLO", t); } };
const falla = async (f, re, t) => { try { await f(); V(false, t); } catch (e) { V(re.test(e.message), t + ": " + e.message); } };
let az = 7; const azar = () => (az = (az * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff;
const D = vorDe(dat);
{ // carga limpia
  const p = await Practica.nueva(wasm), r = new Radio(p); let q = await r.quien();
  V(q.vor === 0 && q.ajustes === 0 && q.datos === 4 && q.sats === 0, "radio vacía " + JSON.stringify(q));
  let a = 0; q = await r.cargaVor(dat, x => { V(x > a, "avance"); a = x; }); V(a === 1 && q.vor === D.vor && q.crc === D.crc && q.fecha === D.fecha && q.datos === 0, "cargados " + JSON.stringify(q));
  V(p.x.enciende_(1) === D.vor && p.x.limpia(), "siguen tras apagar"); V(r.repetidas === 0, "sin repetir");
  await r.cargaVor(dat); V(p.x.limpia(), "otra vez encima");
}
{ // un cable malo: bytes perdidos y cambiados en los dos sentidos
  const p = await Practica.nueva(wasm), r = new Radio(p); let k = 0;
  p.ruido = b => { if (azar() < 1 / 9000) { k++; return azar() < .5 ? -1 : b ^ 1 << (az & 7); } return b; };
  const o = r.orden.bind(r); r.orden = (c, d, ms, v) => o(c, d, 60, 12);
  // el tic de la radio, mientras la página espera para repetir
  const e = p.escribe.bind(p); p.escribe = async b => { if (b.length === 16 && b[0] === 0xAB && b[1] === 0xCD) p.x.tic(400); return e(b); };
  const q = await r.cargaVor(dat); V(q.vor === D.vor && k > 3 && r.repetidas > 0 && p.x.limpia(), "cable malo: " + k + " errores, " + r.repetidas + " repeticiones"); console.log("cable malo:", k, "bytes estropeados,", r.repetidas, "repeticiones");
}
for (let i = 0; i < 12; i++) { // se va la corriente a mitad
  const p = await Practica.nueva(wasm), r = new Radio(p), o = r.orden.bind(r); r.orden = (c, d, ms, v) => o(c, d, 15, 1);
  if (i & 1) await r.cargaVor(dat);
  p.x.corta(1 + Math.floor(azar() * 110000)); let entera = true; try { await r.cargaVor(dat); } catch { entera = false; }
  const h = p.x.enciende_(1); V(h === 0 || h === D.vor, "corte " + i + ": " + h); if (entera) V(h === D.vor, "entera"); V(p.x.limpia(), "fuera de la zona");
  const q = await r.cargaVor(dat); V(q.vor === D.vor, "se repite después del corte");
}
{ // zona ocupada, batería baja, otra radio, nadie
  let p = await Practica.nueva(wasm, 1), r = new Radio(p); V((await r.quien()).datos === 5, "ocupada"); await falla(() => r.cargaVor(dat), /ocupado/, "ocupada"); V(p.x.limpia(), "sin tocar");
  p = await Practica.nueva(wasm); p.x.enciende_(0); await falla(() => new Radio(p).cargaVor(dat), /batería/, "batería");
  const otra = { q: [], async escribe() { const t = [0xAB, 0xCD, 0xC9, 40, 0, ...new TextEncoder().encode("WAVEX DM-32 2.1.16"), ...new Array(22).fill(0)]; this.q.push(...t, t.slice(2).reduce((a, b) => a + b, 0) & 255); } };
  await falla(() => new Radio(otra).quien(), /no es una RT-880G/, "otra radio");
  const nadie = { q: [], async escribe() {} }, rn = new Radio(nadie), o = rn.orden.bind(rn); rn.orden = c => o(c, [], 10, 2); await falla(() => rn.quien(), /no contesta/, "nadie");
  const eco = { q: [], async escribe(b) { this.q.push(...b); } }, re = new Radio(eco), oe = re.orden.bind(re); re.orden = c => oe(c, [], 10, 1); await falla(() => re.quien(), /no contesta/, "solo eco");
}
{ // símbolos APRS: junto a los VOR, sin pisarlos; y tras un corte, se repite
  const p = await Practica.nueva(wasm), r = new Radio(p), S = simbDe(simb); await r.cargaVor(dat);
  let q = await r.quien(); V(q.simb === 0, "sin símbolos al empezar");
  let a = 0; q = await r.cargaSimb(simb, x => { a = x; }); V(a === 1 && q.simb === 74 && q.simbCrc === S.crc && q.vor === D.vor, "símbolos cargados " + JSON.stringify(q));
  V(p.x.enciende_(1) === D.vor && p.x.simbolos() === 74 && p.x.limpia(), "siguen tras apagar, y los VOR también");
  const o = r.orden.bind(r); r.orden = (c, d, ms, v) => o(c, d, 15, 1);
  p.x.corta(1 + Math.floor(azar() * 20000)); let entera = true; try { await r.cargaSimb(simb); } catch { entera = false; }
  p.x.enciende_(1); V(p.x.simbolos() === 0 || p.x.simbolos() === 74, "corte: todos o ninguno"); if (entera) V(p.x.simbolos() === 74, "entera"); V(p.x.limpia(), "fuera de la zona");
  q = await r.cargaSimb(simb); V(q.simb === 74 && p.x.limpia(), "se repite después del corte");
}
{ // satélites: la lista de WAVE-X+ con su frecuencia, y las órbitas de la base de APRS LoRa+, de AMSAT o de un TLE
  const suma = l => { let s = 0; for (const x of l) s += x >= "0" && x <= "9" ? +x : x === "-" ? 1 : 0; return l + s % 10; };
  const tle = k => [suma(`1 ${k}U 98067A   26358.73547471  .00006471  00000+0  12131-3 0  999`), suma(`2 ${k}  51.6325  76.9731 0006649 163.5751 196.5455 15.4998221260129`)];
  const base = ["S|25544|ISS (ZARYA)|U|ansv", ...tle(25544), "T|145990000|145990000|437800000|437800000|FM|0|0|Voice|670", "S|27607|SAUDISAT 1C (SO-50)|U|adn", ...tle(27607), "T|1|1|1|1|FM|0|0|x"].join("\r\n");
  const amsat = ["AO-91", ...tle(43017), "MAL", tle(61781)[0].replace("26358", "26359"), tle(61781)[1]].join("\n");
  V(catnum(" ".repeat(2) + "A1101") === 101101 && catnum("1 25544U") === 25544, "número de catálogo y Alpha-5");
  const orb = orbitas(base).concat(orbitas(amsat)); V(orb.map(o => o.norad).join() === "25544,27607,43017", "órbitas: " + orb.map(o => o.nombre + " " + o.norad).join());
  const sel = SAT_LISTA.filter(x => x.si).map(x => x.nombre); V(sel.join() === "ISS,SO-50,AO-91,AO-123,ISS APRS", "marcados de serie: " + sel.join());
  const { sats, faltan } = elige(sel, orb); V(sats.map(x => x.nombre).join() === "ISS,SO-50,AO-91,ISS APRS" && faltan.join() === "AO-123", "sin órbita buena: AO-123");
  V(sats[1].tx.down === 436795000 && sats[1].tx.up === 145850000 && sats[1].tx.tono === 670 && sats[1].tx.modo === "74.4 arms", "frecuencias de la lista, no de la base");
  V(sats[3].l1 === sats[0].l1, "ISS APRS con la órbita de la ISS");
  const p = await Practica.nueva(wasm), r = new Radio(p); const q = await r.cargaSats(listaSats(sats)); V(q.sats === 4 && p.nombres().join() === "ISS,SO-50,AO-91,ISS APRS" && p.x.baja(1) === 436795000, p.nombres().join()); p.x.enciende_(1); V(p.nombres().length === 4, "siguen");
  const roto = listaSats(sats); roto[60]++; await falla(() => r.cargaSats(roto), /no ha podido/, "lista rota"); V(p.nombres().length === 4, "queda la de antes");
  V(orbitas("<html>").length === 0, "basura"); V(elige(SAT_LISTA.map(x => x.nombre), orbitas(["SO-131 HADES", ...tle("A1101")].join("\n"))).sats.map(x => x.nombre).join() === "SO-131", "SO-131 por su número Alpha-5");
  let e = 0; try { listaSats(new Array(11).fill(sats[0])); } catch { e = 1; } V(e, "once");
}
{ // firmware: el cargador de arranque de Radtel, simulado con las reglas de docs/drivers/11-arranque-carga.md
  class Arranque {       // semilla: 0x52 o 0; rechaza: bloque que contesta 87 una vez; muda: no contesta nada
    constructor(semilla = 0x52, rechaza = -1) { Object.assign(this, { semilla, rechaza, q: [], ent: [], flash: new Uint8Array(TAMANO).fill(0xAA), borrada: false, preparada: 0, fin: 0, tramas: 0 }); }
    async escribe(b) {
      this.ent.push(...b);
      for (;;) {
        const t = this.ent[0] === 0x39 ? 5 : this.ent[0] === 0x57 ? 1028 : 0;
        if (!t) { this.ent.length = 0; return; }
        if (this.ent.length < t) return;
        const f = this.ent.splice(0, t); this.tramas++;
        let x = this.semilla; for (let i = 0; i < t - 1; i++) x += f[i];
        if ((x & 255) !== f[t - 1]) continue;                        // suma mala: callada
        if (f[0] === 0x39 && f[3] === 0x10) { this.preparada++; this.q.push(6); }
        else if (f[0] === 0x39 && f[3] === 0x55) { if (this.preparada < 3) { this.q.push(0x87); continue; } this.borrada = true; this.bloque = 0; this.flash.fill(255); this.q.push(6); }
        else if (f[0] === 0x57) {
          const n = this.bloque++;                                          // el desplazamiento es de 16 bits: da la vuelta cada 64 bloques
          if ((f[1] << 8 | f[2]) !== (n * 1024 & 0xFFFF)) { this.q.push(0x87); continue; }
          if (!this.borrada) { this.q.push(0x87); continue; }
          if (n === this.rechaza) { this.rechaza = -1; this.preparada = 0; this.borrada = false; this.q.push(0x87); continue; }
          this.flash.set(f.slice(3, 1027), n * 1024); this.q.push(6); if (n === 245) this.q.push(6);
        }
      }
    }
  }
  const img = new Uint8Array(TAMANO).fill(255); for (let i = 0; i < 40000; i++) img[i] = (i * 7 + 3) & 255;
  new DataView(img.buffer).setUint32(0, 0x2000BFF8, true); new DataView(img.buffer).setUint32(4, 0x08002800 + 0x101, true);
  V(revisaImagen(img).length === 0, "imagen buena: " + revisaImagen(img));
  const mala = img.slice(); new DataView(mala.buffer).setUint32(0, 0x2000C000, true); V(/pila/.test(revisaImagen(mala)), "pila en el final justo");
  V(/tamaño/.test(revisaImagen(img.subarray(0, 1000))), "tamaño");
  let a = 0, r = new Arranque(), c = new Cargador(r, { pausa: 0, avance: x => { a = x; } });
  V(await c.carga(img) && r.flash.every((x, i) => x === img[i]) && a === 1 && c.s === 0x52, "carga entera, suma 0x52");
  r = new Arranque(0); c = new Cargador(r, { pausa: 0 }); V(await c.carga(img) && c.s === 0 && r.flash.every((x, i) => x === img[i]), "UV-98 o serie < 300: suma 0, averiguada sola");
  r = new Arranque(0x52, 100); const log = []; c = new Cargador(r, { pausa: 0, reg: t => log.push(t) });
  const t0 = performance.now(); V(await c.carga(img) && r.flash.every((x, i) => x === img[i]) && log.some(t => /empiezo otra vez/.test(t)), "un 87 a mitad: empieza otra vez y acaba");
  await falla(() => new Cargador({ q: [], async escribe() {} }, { pausa: 0 }).carga(img), /no contesta/, "radio apagada");
  await falla(() => new Cargador({ q: [], async escribe(b) { this.q.push(...b); } }, { pausa: 0 }).carga(img), /propia orden/, "solo eco: no está en modo de carga");
  r = new Arranque(); c = new Cargador(r, { pausa: 0 }); await falla(() => c.carga(img.subarray(1)), /246 bloques/, "imagen corta"); V(r.tramas === 0, "no envía nada");
  // qué imagen es: de fábrica, release con sumas y firma, compilada por uno, desconocida
  const sha = await sha256(img), sumas = sha + "  rt880g-radio-0.0.2.bin\n";
  let q = await queImagen(img, "x.bin"); V(q.fallos.some(f => /desconocida|compilado/.test(f)), "desconocida: no se carga");
  q = await queImagen(img, "x.bin", { propia: true }); V(!q.fallos.length && /compilada/.test(q.que), "compilada por mí");
  q = await queImagen(img, "rt880g-radio-0.0.2.bin", { sumas, propia: true }); V(!q.fallos.length, "release sin firma, marcada como propia");
  q = await queImagen(img, "rt880g-radio-0.0.2.bin", { sumas: sumas.replace(/^./, "0") }); V(q.fallos.some(f => /no coincide/.test(f)), "SHA-256 distinto");
  if (process.env.FIRMA) {         // de ssh-keygen -Y sign (lo prepara el Makefile)
    const [sm, sg, fs] = process.env.FIRMA.split(",").map(f => readFileSync(f, "utf8"));
    V(await revisaFirma(new TextEncoder().encode(sm), sg, fs) === null, "firma de ssh-keygen buena");
    V(await revisaFirma(new TextEncoder().encode(sm + " "), sg, fs) === "firma no válida", "SHA256SUMS cambiado");
    V(/otra clave/.test(await revisaFirma(new TextEncoder().encode(sm), sg, fs.replace(/AAAA\S+/, "AAAAC3NzaC1lZDI1NTE5AAAAIOhgNMRrUW9OT1fDsuNAlKXMxoyhYuqYUoJ4+FUzLxU0"))), "otra clave");
    q = await queImagen(new TextEncoder().encode("x"), "a", { sumas: sm, firma: sg, firmantes: fs }); V(q.fallos.length, "firmada pero la imagen no es la de las sumas");
  } else console.log("sin FIRMA: no se prueba la firma");
}
if (process.argv[5]) { const o = orbitas(readFileSync(process.argv[5], "utf8")), e = elige(SAT_LISTA.map(x => x.nombre), o); console.log(o.length, "órbitas; con órbita:", e.sats.map(x => x.nombre).join(", "), "· sin ella:", e.faltan.join(", ")); }
console.log("instalador:", n, "comprobaciones,", mal, "fallos"); process.exit(mal ? 1 : 0);
