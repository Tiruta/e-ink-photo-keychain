#!/usr/bin/env python3
"""Structural lint for SPEC.md files (Spec-Driven Prototyping). Stdlib only."""
import re, sys
from collections import Counter
from pathlib import Path

DEF = re.compile(r"^\s*- \*{0,2}(C\d+|US-\d+|D-\d+|AC-\d+|NG-\d+|Q\d+|A\d+)(?=[.\s*:)/])")
GROW = re.compile(r"^\|\s*\*{0,2}(G\d+)\*{0,2}\s*\|")
HEDGE = re.compile(r"\b(fast|quick(?:ly)?|robust|user-friendly|intuitive|easy|easily|etc\.|TBD|TODO|as needed|"
                   r"appropriate(?:ly)?|reasonabl[ey]|good enough|works? well|efficient(?:ly)?|seamless(?:ly)?|"
                   r"performant|scalable|flexible|optimal)\b", re.I)
TYPES = ("code", "review", "calculation", "design", "decision", "document")


def refs(text, own=None):
    out = set()
    for m in re.finditer(r"\b(US|AC|NG|D)-(\d+(?:/\d+)*)", text):
        out |= {f"{m.group(1)}-{n}" for n in m.group(2).split("/")}
    for m in re.finditer(r"\b(C|Q|G)(\d+)(?![\d-])", text):
        out.add(m.group(1) + m.group(2))
    out.discard(own)
    return out


def main(path):
    L = Path(path).read_text(encoding="utf-8").splitlines()
    full = "\n".join(L)
    msgs = []
    add = lambda lvl, m: msgs.append((lvl, m))
    hdr = "\n".join(L[:8])
    get = lambda k: (re.search(rf"{k}:\s*\**([^*·\n]+)", hdr) or [None, ""])[1].strip()
    ver, status, level, deliv = get("Spec version"), get("Status"), get("Level").lower(), get("Deliverable").lower()
    for k, v in (("Spec version", ver), ("Status", status)):
        if not v:
            add("ERROR", f"Header is missing '{k}:'.")
    if deliv not in TYPES:
        add("ERROR", f"Header 'Deliverable:' missing or not one of {', '.join(TYPES)} (got '{deliv}').")
    if level not in ("full", "lite"):
        add("WARN", "Header 'Level:' missing or not Full/Lite.")
    ver = (re.match(r"[\d.]+", ver) or [""])[0]
    known = deliv in TYPES
    code = deliv == "code"
    ready = re.search(r"\bready\b", status, re.I) and not re.search(r"not ready", status, re.I)
    defs, dups, seen, sec_of = {}, [], [], {}
    sec, sub, group, cur = None, "", "", None
    for n, line in enumerate(L, 1):
        h = re.match(r"^(#{2,3})\s+(.*)", line)
        if h:
            cur, t = None, h.group(2)
            if len(h.group(1)) == 2:
                m = re.match(r"(\d)\.\s", t)
                sec = int(m.group(1)) if m else ("A" if t.lower().startswith("appendix") else None)
                if m:
                    seen.append(sec)
                sub = group = ""
            else:
                sub = t
            sec_of[n] = sec
            continue
        sec_of[n] = sec
        g = re.match(r"^\*\*([^*]+)\*\*", line)
        if g or line.strip() == "---":
            cur = None
            group = g.group(1).strip() if g else group
            continue
        if sec is None:
            continue
        m = DEF.match(line) or GROW.match(line)
        if m:
            i = m.group(1)
            if i in defs:
                dups.append((i, n))
            defs[i] = dict(line=n, sec=sec, sub=sub, group=group, text=line)
            cur = None if GROW.match(line) else i
        elif cur and (line.startswith(" ") or not line.strip()):
            defs[cur]["text"] += "\n" + line
        elif cur and line.startswith("- "):
            cur = None
    for s in range(1, 8):
        if s not in seen:
            add("ERROR", f"Section {s} is missing.")
    for i, n in dups:
        add("ERROR", f"{i} is defined more than once (line {n}).")
    pre = Counter(re.match(r"[A-Z]+", i).group(0) for i in defs)
    s1 = [l for n, l in enumerate(L, 1) if sec_of.get(n) == 1 and not l.startswith("#")]
    s1t = " ".join(s1)
    if not re.search(r"\*\*Decision:?\*\*", s1t):
        add("ERROR", "Problem Statement has no '**Decision:**' line.")
    elif re.search(r"none pending", s1t, re.I) and not re.search(r"timebox", s1t, re.I):
        add("WARN", "Exploratory decision line has no timebox.")
    body = re.sub(r"\*\*Decision:?\*\*.*", "", "\n".join(s1), flags=re.S)
    body = re.sub(r"\*\*|`", "", " ".join(body.split())).strip()
    if body and len(re.split(r"(?<=[.!?])\s+(?=[A-Z])", body)) > 3:
        add("NOTE", "Problem Statement is longer than three sentences.")
    for n, line in enumerate(L, 1):
        if sec_of.get(n) is None and n > 8:
            continue
        for r in sorted(refs(line)):
            if r not in defs:
                add("ERROR", f"Line {n}: reference to {r}, which is not defined.")
    fam = ("US-" if code else "D-") if known else ("US-" if pre["US"] else "D-")
    items = [i for i in defs if i.startswith(fam)]
    covered = set()
    for a in (i for i in defs if i.startswith("AC-")):
        r = refs(defs[a]["text"], own=a)
        covered |= r
        if not any(x[0] in "UCDN" for x in r):
            add("NOTE", f"{a} names no story, deliverable, constraint or non-goal.")
    for i in items:
        if i not in covered:
            add("WARN", f"{i} has no acceptance criterion referencing it.")
    untagged = [i for i in items if not re.search(r"\[(must|should)\]", defs[i]["text"], re.I)]
    if untagged:
        add("WARN", f"No [must]/[should] tag on: {', '.join(untagged)}.")
    if len(items) > 2 and all(re.search(r"\[must\]", defs[i]["text"], re.I) for i in items):
        add("NOTE", "Every item is [must].")
    for i, d in defs.items():
        if i.startswith("C") and re.match(r"method", d["group"], re.I) and not re.search(r"\[(mandated|suggested)", d["text"], re.I):
            add("WARN", f"{i} is a Method item without a tag.")
    s7 = [l for n, l in enumerate(L, 1) if sec_of.get(n) == 7 and l.strip() and not l.startswith("#")]
    if s7:
        if not re.search(r"\bstop\b", " ".join(s7), re.I):
            add("WARN", "Builder Instructions have no stop condition.")
        if len(s7) > 15:
            add("NOTE", f"Builder Instructions are {len(s7)} lines.")
    if code:
        if not re.search(r"repository layout|git-?ignored", full, re.I):
            add("WARN", "Code spec does not say where code and outputs live.")
        if level == "full" and "changelog" not in full.lower():
            add("NOTE", "Full spec without a Changelog.")
    if re.search(r"\btun(e|ing)\b", full, re.I) and not re.search(r"tuning set", full, re.I):
        add("NOTE", "Mentions tuning but names no tuning set.")
    for q, d in defs.items():
        if q.startswith("Q") and "answer" in d["text"].lower() and "→" not in d["text"] and "->" not in d["text"]:
            add("NOTE", f"{q} is answered but has no '→ IDs'.")
    openq = [q for q, d in defs.items() if q.startswith("Q") and re.match(r"open questions", d["sub"], re.I)]
    if ready and openq:
        add("ERROR", f"Status says ready but open questions remain: {', '.join(openq)}.")
    unconf = [a for a, d in defs.items() if re.fullmatch(r"A\d+", a)
              and "✅" not in d["text"] and "onfirmed" not in d["text"].replace("nconfirmed", "")]
    if unconf:
        add("WARN" if ready else "NOTE", f"Assumptions not confirmed: {', '.join(unconf)}.")
    k = 0
    for n, line in enumerate(L, 1):
        if sec_of.get(n) in (2, 3, 4, 5) and k < 12:
            m = HEDGE.search(line)
            if m:
                add("NOTE", f"Line {n}: vague '{m.group(0)}'.")
                k += 1
    print(f"{path}: v{ver or '?'} · level {level or '?'} · deliverable {deliv or '?'} · status: {status or '?'}")
    print("Defined: " + ", ".join(f"{a} {b}" for a, b in sorted(pre.items())))
    rank = {"ERROR": 0, "WARN": 1, "NOTE": 2}
    for lvl, m in sorted(msgs, key=lambda x: rank[x[0]]):
        print(f"{lvl:<5} {m}")
    c = Counter(l for l, _ in msgs)
    print(f"{c['ERROR']} error(s), {c['WARN']} warning(s), {c['NOTE']} note(s).")
    return 1 if c["ERROR"] else 0

if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
