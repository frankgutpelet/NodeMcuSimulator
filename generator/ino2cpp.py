"""Wandelt .ino-Dateien in gueltiges C++ um, wie es die Arduino IDE vor dem Kompilieren tut.

1. #include <Arduino.h> an den Anfang
2. Prototypen fuer alle Funktionen vor der ersten Funktionsdefinition
3. #line-Direktiven, damit Compilerfehler auf die Zeilen der .ino zeigen
"""
import re
from pathlib import Path

KEYWORDS_NO_FUNC = {"if", "while", "for", "switch", "catch", "return", "sizeof", "else", "do"}
TYPE_STARTERS = ("struct", "class", "enum", "union", "namespace", "typedef", "template")

_FUNC_RE = re.compile(
    r"^(?P<ret>[A-Za-z_][\w\s\*&:<>,\[\]]*?[\s\*&>])\s*(?P<name>[A-Za-z_]\w*)\s*\((?P<args>[^()]*)\)\s*(?P<const>const)?\s*$",
    re.S,
)


def _blank(text):
    """Kommentare, Strings, Zeichen und Praeprozessor-Zeilen durch Leerzeichen ersetzen (Zeilen bleiben erhalten)."""
    out = []
    i = 0
    n = len(text)
    line_start = True
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if c == "/" and nxt == "/":
            while i < n and text[i] != "\n":
                out.append(" ")
                i += 1
            continue
        if c == "/" and nxt == "*":
            out.append("  ")
            i += 2
            while i < n and not (text[i] == "*" and i + 1 < n and text[i + 1] == "/"):
                out.append("\n" if text[i] == "\n" else " ")
                i += 1
            out.append("  ")
            i += 2
            continue
        if c == "R" and nxt == '"':
            # Raw-String R"delim( ... )delim"
            m = re.match(r'R"([^(\s]*)\(', text[i:])
            if m:
                end_tag = ")" + m.group(1) + '"'
                end = text.find(end_tag, i + m.end())
                end = n if end < 0 else end + len(end_tag)
                for ch in text[i:end]:
                    out.append("\n" if ch == "\n" else " ")
                i = end
                continue
        if c in "\"'":
            quote = c
            out.append(" ")
            i += 1
            while i < n and text[i] != quote and text[i] != "\n":
                if text[i] == "\\" and i + 1 < n:
                    out.append("  ")
                    i += 2
                    continue
                out.append(" ")
                i += 1
            out.append(" ")
            i += 1
            continue
        if c == "#" and line_start:
            # Praeprozessor-Zeile inkl. Fortsetzungszeilen
            while i < n:
                if text[i] == "\\" and i + 1 < n and text[i + 1] == "\n":
                    out.append(" \n")
                    i += 2
                    continue
                if text[i] == "\n":
                    break
                out.append(" ")
                i += 1
            continue
        if c == "\n":
            line_start = True
        elif not c.isspace():
            line_start = False
        out.append(c)
        i += 1
    return "".join(out)


def find_functions(text):
    """Liefert (prototypen, offset_der_ersten_funktion) fuer Funktionen auf oberster Ebene."""
    clean = _blank(text)
    protos = []
    first_offset = None
    depth = 0
    paren = 0
    stmt_start = 0
    i = 0
    n = len(clean)
    while i < n:
        c = clean[i]
        if c == "(":
            paren += 1
        elif c == ")":
            paren -= 1
        elif c == "{":
            if depth == 0 and paren == 0:
                header = clean[stmt_start:i]
                proto = _match_function(header)
                if proto:
                    protos.append(proto)
                    if first_offset is None:
                        lead = len(header) - len(header.lstrip())
                        first_offset = stmt_start + lead
            depth += 1
            if depth == 1:
                pass
        elif c == "}":
            depth -= 1
            if depth == 0:
                stmt_start = i + 1
        elif c == ";" and depth == 0 and paren == 0:
            stmt_start = i + 1
        i += 1
    return protos, first_offset


def _match_function(header):
    h = " ".join(header.split())
    if not h or "=" in h.split("(")[0]:
        return None
    first = h.split(" ")[0]
    if first in TYPE_STARTERS or first.startswith("template") or first == "extern":
        return None
    m = _FUNC_RE.match(h)
    if not m:
        return None
    name = m.group("name")
    ret = m.group("ret").strip()
    if name in KEYWORDS_NO_FUNC or ret in KEYWORDS_NO_FUNC or "::" in name or "::" in h.split("(")[0].split(" ")[-1]:
        return None
    if ret.split(" ")[-1] in ("new", "delete", "return", "else"):
        return None
    args = m.group("args")
    if "=" in args:
        # Default-Argumente: kein Prototyp (sonst doppelte Default-Werte)
        return None
    return h + ";"


def convert(ino_files, main_ino):
    """ino_files: Liste von Path, main_ino zuerst. Liefert den Inhalt von sketch_main.cpp."""
    ordered = [main_ino] + sorted([p for p in ino_files if p != main_ino], key=lambda p: p.name.lower())
    parts = []
    all_protos = []
    for p in ordered:
        text = p.read_text(encoding="utf-8-sig", errors="replace").replace("\r\n", "\n")
        parts.append((p, text))
        protos, _ = find_functions(text)
        all_protos += protos

    out = ["#include <Arduino.h>\n"]
    for idx, (p, text) in enumerate(parts):
        path = p.as_posix()
        if idx == 0:
            _, first = find_functions(text)
            if first is None:
                first = len(text)
            # Zeilenanfang der ersten Funktion
            first = text.rfind("\n", 0, first) + 1
            before = text[:first]
            after = text[first:]
            line_after = before.count("\n") + 1
            out.append('#line 1 "%s"\n' % path)
            out.append(before)
            if before and not before.endswith("\n"):
                out.append("\n")
            if all_protos:
                out.append("// --- Prototypen (NodeMCU-Simulator) ---\n")
                for proto in dict.fromkeys(all_protos):
                    out.append(proto + "\n")
            out.append('#line %d "%s"\n' % (line_after, path))
            out.append(after)
        else:
            out.append('\n#line 1 "%s"\n' % path)
            out.append(text)
        if not out[-1].endswith("\n"):
            out.append("\n")
    return "".join(out)


if __name__ == "__main__":
    import sys
    f = Path(sys.argv[1])
    sys.stdout.write(convert([f], f))
