"""Beschriftungen fuer die NodeMCU-Oberflaeche aus den Kommentaren an den pinMode()-Aufrufen.

Beispiele, die erkannt werden:

    // Endlage zu
    pinMode(stopClosePin, INPUT_PULLUP);

    pinMode(stopOpenPin, INPUT_PULLUP);   // Endlage offen

Ein Kommentar am Ende der Zeile hat Vorrang. Sonst zaehlen die Kommentarzeilen direkt
ueber dem Aufruf (ohne Leerzeile dazwischen). sketch.exe kennt die Aufrufstelle jedes
pinMode() (Datei + Zeile) und ordnet die Beschriftung damit dem richtigen Pin zu.
"""
import re

PINMODE_RE = re.compile(r"\bpinMode\s*\(")
PIN_NAME_RE = re.compile(r"^(D\d{1,2}|GPIO\s*\d{1,2}|A0|RX|TX)(\s*@.*)?$", re.I)


def _read(path):
    data = path.read_bytes()
    try:
        return data.decode("utf-8-sig")
    except UnicodeDecodeError:
        return data.decode("cp1252", errors="replace")


def _split_comment(line):
    """(Code, Kommentar) einer Zeile; beachtet Strings, damit "http://..." kein Kommentar ist."""
    in_str = None
    i = 0
    while i < len(line):
        c = line[i]
        if in_str:
            if c == "\\":
                i += 1
            elif c == in_str:
                in_str = None
        elif c in "\"'":
            in_str = c
        elif line.startswith("//", i):
            return line[:i], line[i + 2:]
        elif line.startswith("/*", i):
            end = line.find("*/", i + 2)
            if end < 0:
                return line[:i], line[i + 2:]
            return line[:i] + line[end + 2:], line[i + 2:end]
        i += 1
    return line, ""


def _clean(text):
    text = text.strip().strip("/*!<").strip()
    text = re.sub(r"\s+", " ", text)
    if not text or PIN_NAME_RE.match(text):
        return ""     # nur "D7" o.ae. ist keine brauchbare Beschriftung
    return text[:60]


def _comment_above(lines, idx):
    """Kommentarzeilen direkt ueber lines[idx], zusammengefasst."""
    parts = []
    j = idx - 1
    while j >= 0:
        code, comment = _split_comment(lines[j])
        stripped = lines[j].strip()
        if code.strip() or not stripped:
            break
        if stripped.startswith("*") and not stripped.startswith("*/"):
            break   # Mitte eines mehrzeiligen Blockkommentars: nicht auswerten
        if comment.strip():
            parts.insert(0, comment.strip())
        j -= 1
    return _clean(" ".join(parts))


def find_labels(files):
    """Liefert [(dateiname, zeile, text)] fuer alle pinMode()-Aufrufe mit Kommentar."""
    result = []
    for f in files:
        try:
            lines = _read(f).splitlines()
        except OSError:
            continue
        in_block = False
        for idx, line in enumerate(lines):
            if in_block:
                if "*/" in line:
                    in_block = False
                continue
            code, comment = _split_comment(line)
            if "/*" in line and "*/" not in line[line.find("/*"):] and "/*" not in code:
                in_block = True
            if not PINMODE_RE.search(code):
                continue
            if code.lstrip().startswith("#"):
                continue
            text = _clean(comment) or _comment_above(lines, idx)
            if text:
                result.append((f.name, idx + 1, text))
    return result


def write_labels_file(files, path):
    entries = find_labels(files)
    path.write_text("".join("%s\t%d\t%s\n" % e for e in entries), encoding="utf-8")
    return entries
