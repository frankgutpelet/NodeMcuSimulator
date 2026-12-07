"""Projekt finden, nodemcu-sim.json lesen, #includes auswerten und Bibliotheken zuordnen."""
import json
import os
import re
from pathlib import Path

SIM_ROOT = Path(__file__).resolve().parent.parent
CORE_DIR = SIM_ROOT / "core"
LIB_DIR = SIM_ROOT / "libraries"

# Header -> Nachbau in libraries\<Name>
SIM_LIBS = {
    "ESP8266WiFi.h": "ESP8266WiFi",
    "WiFiClient.h": "ESP8266WiFi",
    "WiFiServer.h": "ESP8266WiFi",
    "ESP8266WebServer.h": "ESP8266WebServer",
    "ESP8266mDNS.h": "ESP8266mDNS",
    "ESP_EEPROM.h": "ESP_EEPROM",
    "OneWire.h": "OneWire",
    "DallasTemperature.h": "DallasTemperature",
}

# Nachbauten, die andere Nachbauten brauchen
SIM_DEPENDS = {
    "ESP8266WebServer": ["ESP8266WiFi"],
    "ESP8266mDNS": ["ESP8266WiFi"],
    "DallasTemperature": ["OneWire"],
}

# Header -> echte Bibliothek aus dem Arduino-Sketchbook (unveraendert mitkompiliert)
REAL_LIBS = {
    "ArduinoJson.h": "ArduinoJson",
    "ArduinoJson.hpp": "ArduinoJson",
    "PubSubClient.h": "PubSubClient",
    "TimerEvent.h": "TimerEvent",
}

# Echte Bibliotheken, die Nachbauten brauchen
REAL_DEPENDS = {
    "PubSubClient": [],
}

STD_HEADERS = {
    # C
    "assert.h", "ctype.h", "errno.h", "float.h", "inttypes.h", "limits.h", "locale.h", "math.h", "setjmp.h",
    "signal.h", "stdarg.h", "stdbool.h", "stddef.h", "stdint.h", "stdio.h", "stdlib.h", "string.h", "time.h",
    "wchar.h", "wctype.h", "strings.h", "sys/time.h", "sys/types.h", "unistd.h",
    # C++
    "algorithm", "array", "atomic", "bitset", "cassert", "cctype", "cerrno", "cfloat", "chrono", "cinttypes",
    "climits", "cmath", "cstdarg", "cstdbool", "cstddef", "cstdint", "cstdio", "cstdlib", "cstring", "ctime",
    "deque", "functional", "initializer_list", "iterator", "limits", "list", "map", "memory", "new", "numeric",
    "queue", "random", "set", "sstream", "stack", "string", "tuple", "type_traits", "unordered_map",
    "unordered_set", "utility", "vector", "iostream", "ostream", "istream", "fstream", "iomanip", "mutex",
    "thread", "optional", "variant", "bitset", "complex", "valarray", "regex", "exception", "stdexcept",
}

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]', re.M)
SOURCE_EXT = (".cpp", ".c", ".hpp", ".h", ".hh", ".hxx", ".cc", ".cxx")
SKIP_DIRS = {".git", ".vscode", ".idea", "venv", ".venv", "node_modules", "build", "__pycache__", "CodeGenerator"}


class ProjectError(Exception):
    pass


class Project:
    def __init__(self, root):
        self.root = Path(root).resolve()
        if not self.root.is_dir():
            raise ProjectError("Projektordner nicht gefunden: %s" % self.root)
        self.config_file = self.root / "nodemcu-sim.json"
        self.config = {}
        if self.config_file.is_file():
            try:
                self.config = json.loads(self.config_file.read_text(encoding="utf-8-sig"))
            except json.JSONDecodeError as e:
                raise ProjectError("nodemcu-sim.json ist kein gueltiges JSON: %s" % e)
        else:
            self.config_file = None
        self.sketch_dir = self._find_sketch()
        self.ino_files = sorted(self.sketch_dir.glob("*.ino"))
        self.main_ino = self._main_ino()
        self.name = self._name()

    # ------------------------------------------------------------ Projekt finden

    def _find_sketch(self):
        if self.config.get("sketch"):
            d = (self.root / self.config["sketch"]).resolve()
            if not any(d.glob("*.ino")):
                raise ProjectError("In %s (\"sketch\" aus nodemcu-sim.json) liegt keine .ino-Datei" % d)
            return d
        candidates = []
        for dirpath, dirnames, filenames in os.walk(self.root):
            dirnames[:] = [d for d in dirnames if d not in SKIP_DIRS and not d.startswith(".")]
            if any(f.lower().endswith(".ino") for f in filenames):
                candidates.append(Path(dirpath))
        if not candidates:
            raise ProjectError("Keine .ino-Datei unter %s gefunden" % self.root)

        def rank(p):
            rel = p.relative_to(self.root).as_posix().lower()
            score = 0
            if rel.endswith("code/main"):
                score -= 20
            if p.name.lower() == "main":
                score -= 10
            if "example" in rel or "test" in rel:
                score += 50
            return (score, len(p.parts), rel)

        candidates.sort(key=rank)
        return candidates[0]

    def _main_ino(self):
        # Arduino: die .ino mit dem Namen des Ordners ist die Hauptdatei
        for p in self.ino_files:
            if p.stem.lower() == self.sketch_dir.name.lower():
                return p
        for p in self.ino_files:
            if p.stem.lower() == "main":
                return p
        return self.ino_files[0]

    def _name(self):
        name = self.root.name
        if name.lower() in ("sw", "src", "code", "software", "firmware"):
            name = self.root.parent.name
        return re.sub(r"[^\w\-]", "_", name)

    @property
    def display_name(self):
        return self.config.get("name") or self.name

    # ------------------------------------------------------------ Quelldateien

    def sources(self):
        """Alle C/C++-Dateien des Sketches (oberste Ebene und src\\ rekursiv)."""
        files = [p for p in self.sketch_dir.iterdir() if p.is_file() and p.suffix.lower() in SOURCE_EXT]
        src = self.sketch_dir / "src"
        if src.is_dir():
            files += [p for p in src.rglob("*") if p.is_file() and p.suffix.lower() in SOURCE_EXT]
        return files

    def includes(self):
        """Liefert {header: (art, datei)} fuer alle #includes in .ino und Quelldateien."""
        found = {}
        for f in list(self.ino_files) + self.sources():
            text = f.read_text(encoding="utf-8-sig", errors="replace")
            text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
            text = re.sub(r"//[^\n]*", "", text)
            for m in INCLUDE_RE.finditer(text):
                found.setdefault(m.group(2).strip(), (m.group(1), f))
        return found


# ------------------------------------------------------------ Bibliotheken

def sketchbook_dirs():
    """Moegliche libraries-Ordner des Arduino-Sketchbooks."""
    dirs = []
    home = Path.home()
    prefs = Path(os.environ.get("LOCALAPPDATA", "")) / "Arduino15" / "preferences.txt"
    if prefs.is_file():
        for line in prefs.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith("sketchbook.path="):
                dirs.append(Path(line.split("=", 1)[1].strip()) / "libraries")
    cli = home / ".arduinoIDE" / "arduino-cli.yaml"
    if cli.is_file():
        m = re.search(r"user:\s*(.+)", cli.read_text(encoding="utf-8", errors="replace"))
        if m:
            dirs.append(Path(m.group(1).strip().strip("'\"")) / "libraries")
    dirs += [
        home / "Documents" / "Arduino" / "libraries",
        home / "OneDrive" / "Dokumente" / "Arduino" / "libraries",
        home / "OneDrive" / "Documents" / "Arduino" / "libraries",
    ]
    result = []
    for d in dirs:
        if d.is_dir() and d.resolve() not in result:
            result.append(d.resolve())
    return result


def find_real_library(name, header):
    """Ordner einer echten Bibliothek: bevorzugt mit passendem Namen, sonst der erste mit dem Header."""
    best = None
    for libs in sketchbook_dirs():
        for d in sorted(libs.iterdir()):
            if not d.is_dir():
                continue
            src = d / "src" if (d / "src" / header).is_file() else d
            if not (src / header).is_file():
                continue
            if d.name.lower() == name.lower():
                return src
            if best is None:
                best = src
    return best


class LibrarySet:
    def __init__(self):
        self.sim = []        # Namen der Nachbauten
        self.real = {}       # Name -> Pfad (src-Ordner)

    def add_sim(self, name):
        if name in self.sim:
            return
        self.sim.append(name)
        for dep in SIM_DEPENDS.get(name, []):
            self.add_sim(dep)

    def include_dirs(self):
        return [LIB_DIR / n for n in self.sim] + list(self.real.values())

    def sim_sources(self):
        files = []
        for n in self.sim:
            files += sorted((LIB_DIR / n).glob("*.cpp"))
        return files

    def real_sources(self):
        files = []
        for name, path in self.real.items():
            if path.name == "src":
                cand = [p for p in path.rglob("*") if p.suffix in (".cpp", ".c")]
            else:
                cand = [p for p in path.iterdir() if p.suffix in (".cpp", ".c")]
                util = path / "utility"
                if util.is_dir():
                    cand += [p for p in util.iterdir() if p.suffix in (".cpp", ".c")]
            files += sorted(cand)
        return files


def resolve_libraries(project):
    libs = LibrarySet()
    core_headers = {p.relative_to(CORE_DIR).as_posix() for p in CORE_DIR.rglob("*.h")}
    local = {p.name for p in project.sources()} | {p.relative_to(project.sketch_dir).as_posix() for p in project.sources()}
    errors = []
    for header, (kind, src_file) in sorted(project.includes().items()):
        base = header.replace("\\", "/")
        if kind == '"' and (base in local or (src_file.parent / header).is_file()):
            continue
        if base in SIM_LIBS:
            libs.add_sim(SIM_LIBS[base])
            continue
        if base in REAL_LIBS:
            name = REAL_LIBS[base]
            if name not in libs.real:
                path = find_real_library(name, base)
                if path is None:
                    errors.append("Bibliothek %s (%s) nicht im Arduino-Sketchbook gefunden. Gesucht in: %s"
                                  % (name, base, ", ".join(str(d) for d in sketchbook_dirs()) or "-"))
                    continue
                libs.real[name] = path
                for dep in REAL_DEPENDS.get(name, []):
                    libs.add_sim(dep)
            continue
        if base in core_headers or base in STD_HEADERS:
            continue
        errors.append("Bibliothek %s wird vom Simulator noch nicht unterstuetzt (eingebunden in %s)"
                      % (base, src_file.name))
    if errors:
        raise ProjectError("\n".join(errors))
    return libs
