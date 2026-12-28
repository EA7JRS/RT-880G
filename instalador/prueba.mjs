// Copyright (C) 2026 Manuel - EA7JRS
// SPDX-License-Identifier: GPL-3.0-or-later
// El instalador contra el código de la radio: node prueba.mjs radio.wasm vor.dat
import { readFileSync } from "node:fs";
import { Radio, Practica, leeSats, listaSats, vorDe, vorArma } from "./nucleo.js";
const wasm = readFileSync(process.argv[2]), dat = new Uint8Array(readFileSync(process.argv[3]));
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
{ // satélites
  const suma = l => { let s = 0; for (const x of l) s += x >= "0" && x <= "9" ? +x : x === "-" ? 1 : 0; return l + s % 10; };
  const tle = k => [suma(`1 ${k}U 98067A   26358.73547471  .00006471  00000+0  12131-3 0  999`), suma(`2 ${k}  51.6325  76.9731 0006649 163.5751 196.5455 15.4998221260129`)];
  const t = ["# prueba", "S|25544|ISS (ZARYA)|U|ansv", ...tle(25544), "T|0|0|437800000|437800000|FSK|9600|0|TLM", "T|145990000|145990000|437800000|437800000|FM|0|0|Voice|670", "S|27607|SAUDISAT 1C (SO-50)|U|adn", ...tle(27607), "T|145850000|145850000|436795000|436795000|FM|0|0|FM|670",
    "S|44909|RS-44 & BREEZE-KM R/B|U|an", ...tle(44909), "T|145935000|145995000|435610000|435670000|USB|0|1|Transponder", "S|1|NO AFICION|U|w", ...tle(10001), "T|0|0|137100000|137100000|FM|0|0|x", "S|2|MAL (AO-99)|U|a", tle(10002)[0].replace("26358", "26359"), tle(10002)[1], "T|0|0|437100000|437100000|FM|0|0|x", "S|3|SIN RADIO (AO-98)|U|a", ...tle(10003), "T|0|0|2401000000|2401000000|FM|0|0|x"].join("\r\n");
  const s = leeSats(t); V(s.map(x => x.nombre).join() === "ISS,SO-50,RS-44", s.map(x => x.nombre).join()); V(s[0].tx.down === 437800000 && s[0].tx.up === 145990000 && s[0].tx.tono === 670 && s[2].tx.down === 435640000, "transmisor");
  const p = await Practica.nueva(wasm), r = new Radio(p); const q = await r.cargaSats(listaSats(s)); V(q.sats === 3 && p.nombres().join() === "ISS,SO-50,RS-44" && p.x.baja(1) === 436795000, p.nombres().join()); p.x.enciende_(1); V(p.nombres().length === 3, "siguen");
  const roto = listaSats(s); roto[60]++; await falla(() => r.cargaSats(roto), /no ha podido/, "lista rota"); V(p.nombres().length === 3, "queda la de antes");
  V(leeSats(["0 ISS (ZARYA)", ...tle(25544)].join("\n")).length === 1, "TLE normal"); V(leeSats("<html>").length === 0, "basura");
  let e = 0; try { listaSats(new Array(11).fill(s[0])); } catch { e = 1; } V(e, "once");
}
{ // VOR desde un navaids.csv: lo mismo que tools/navaids/vor_flash.py (prueba/vor.dat lo hace el Makefile con él)
  const aip = readFileSync(new URL("../tools/navaids/aip_es.txt", import.meta.url), "utf8"), csv = readFileSync(new URL("prueba/navaids.csv", import.meta.url), "utf8");
  const py = new Uint8Array(readFileSync(process.env.VOR_PY)), js = vorArma(csv, aip, "2026-12-28");
  V(js.length === py.length && js.every((x, i) => x === py[i]), "navaids.csv igual que en Python: " + js.length + " / " + py.length);
  V(vorDe(js).vor === 206, "206 VOR en la prueba"); V(vorArma(csv.replaceAll("\r\n", "\n"), aip, "2026-12-28").every((x, i) => x === js[i]), "saltos de línea de Unix");
  const p = await Practica.nueva(wasm), q = await new Radio(p).cargaVor(js); V(q.vor === 206 && q.crc === vorDe(js).crc, "se cargan en la radio");
  await falla(async () => vorArma("a,b,c\n1,2,3", aip, "2026-12-28"), /OurAirports/, "otro CSV");
}
if (process.argv[4]) { const s = leeSats(readFileSync(process.argv[4], "utf8")); console.log(s.length, "de aficionado:", s.slice(0, 14).map(x => x.nombre + " " + (x.tx.down / 1e6).toFixed(3) + " " + x.tx.modo).join(", ")); }
console.log("instalador:", n, "comprobaciones,", mal, "fallos"); process.exit(mal ? 1 : 0);
