#!/usr/bin/env python3
"""Check the documents for the ASD-STE100 rules that a script can find.

Usage: check_ste.py FILE.md...
This is not a full check: it does not contain the official dictionary.
"""
import re, sys

WORDS = """should may might could would shall ensure verify utilize utilise via allow allows allowed require requires
required need needs needed provide provides provided perform performs display displays press presses work works
currently however therefore thus although whilst please simply just very several various enable enables disable
disables happen happens check-out obtain begin begins commence terminate modify modifies attach placed
etc support supports supported want wants""".split()
ING = {"string", "during", "bring", "spring", "wiring", "rating", "according", "nothing", "something", "building", "setting", "settings", "ring"}
NAMES = r"(?i)steering wheel|clock domain crossing|\bmeaning\b"          # technical names, see docs/language.md
bad = 0

def report(path, n, text, why):
    global bad
    bad += 1
    print(f"{path}:{n}: {why}: {text.strip()[:90]}")

def sentences(t):
    return [s for s in re.split(r"(?<=[.!?:])\s+(?=[A-Z*`])", t) if s.strip()]

for path in sys.argv[1:]:
    code = False
    para = 0
    for n, line in enumerate(open(path), 1):
        if line.startswith("```"): code = not code; continue
        if code: continue
        if not line.strip(): para = 0; continue
        table, step = line.startswith("|"), bool(re.match(r"\s*\d+\. ", line))
        t = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", line)
        t = re.sub(r"`[^`]*`", "NAME", t)
        t = re.sub(r"Tilt 'n' Tumble|Yoshi's|\*\*[A-Z][^*:]*\*\*(?!:)", lambda m: "NAME" if len(m[0].split()) < 6 else m[0], t)
        t = re.sub(NAMES, "NAME", t)
        t = re.sub(r"^\s*(\d+\.|-|#+|\|)\s*|\*\*", "", t)
        for w in re.findall(r"[A-Za-z][A-Za-z'-]*", t):
            lw = w.lower()
            if lw in WORDS: report(path, n, line, f"incorrect word '{w}'")
            if lw.endswith("ing") and lw not in ING: report(path, n, line, f"-ing form '{w}'")
            if re.search(r"n't$|'(ll|re|ve|d|m)$|^(it|that|there)'s$", lw): report(path, n, line, f"contraction '{w}'")
        if ";" in t: report(path, n, line, "semicolon")
        cells = t.split("|") if table else [t]
        for c in cells:
            for s in sentences(c):
                k = len(s.split())
                if k > (20 if step else 25): report(path, n, line, f"{k} words")
        if step and re.search(r"\b(is|are|be) \w+(ed|en)\b", t): report(path, n, line, "passive step")
        if not table and not step and not line.startswith(("#", "-")):
            para += len(sentences(t))
            if para > 6: report(path, n, line, "more than 6 sentences in a paragraph"); para = 0
print(f"{bad} findings"); sys.exit(bool(bad))
