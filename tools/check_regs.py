#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compara diag/src/regs.h con el SVD de Artery (no incluido en el repositorio).
Uso: check_regs.py AT32F423xx_v2.svd"""
import re, sys
import xml.etree.ElementTree as ET
from pathlib import Path

NAMES = {"GPIO": "GPIOA", "ADC1": "ADC1", "ADCCOM": "ADCCOM", "CRM": "CRM", "WDT": "WDT", "USART": "USART6"}
svd = {p.findtext("name"): p for p in ET.parse(sys.argv[1]).getroot().iter("peripheral")}

def reg(per, name):
    src = svd[per] if svd[per].find("registers") is not None else svd[svd[per].get("derivedFrom")]
    for r in src.find("registers").iter("register"):
        if r.findtext("name") == name:
            return int(svd[per].findtext("baseAddress"), 16), int(r.findtext("addressOffset"), 16)

text = (Path(__file__).parent.parent / "diag/src/regs.h").read_text()
bad = n = 0
for name, expr in re.findall(r"#define (\w+)(?:\(\w\))?\s+REG\(([^\n]*?)\)(?:\s*/\*.*)?$", text, re.M):
    per, _, r = name.partition("_")
    if per not in NAMES or name == "ADC1_MISC":
        continue
    found = reg(NAMES[per], r)
    value = int(re.findall(r"0x([0-9A-F]+)u", expr)[-1], 16)
    want = None if not found else found[1] if "BASE" in expr or "(b)" in expr else sum(found)
    n += 1
    if value != want:
        bad += 1
        print(f"{name}: regs.h {value:#x}, SVD {want if want is None else hex(want)}")
for base, per in (("USART2_BASE", "USART2"), ("USART6_BASE", "USART6")):
    n += 1
    if int(re.search(base + r" 0x(\w+)u", text)[1], 16) != int(svd[per].findtext("baseAddress"), 16):
        bad += 1; print(base, "no coincide")
for i, per in ((0, "A"), (1, "B"), (2, "C"), (3, "D"), (5, "F")):
    n += 1
    if 0x40020000 + 0x400 * i != int(svd["GPIO" + per].findtext("baseAddress"), 16):
        bad += 1; print("GPIO" + per, "no coincide")
print(f"registros: {n} comprobados, {bad} distintos")
sys.exit(bad != 0)
