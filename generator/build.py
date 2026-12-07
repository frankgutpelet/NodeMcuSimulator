"""Build-Verzeichnis vorbereiten und sketch.exe mit g++ bauen."""
import hashlib
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from . import ino2cpp
from .project import CORE_DIR, SIM_ROOT, resolve_libraries

DEFINES = [
    "-DARDUINO=10819",
    "-DESP8266",
    "-DARDUINO_ARCH_ESP8266",
    "-DARDUINO_ESP8266_NODEMCU",
    "-DNODEMCU_SIM=1",
    "-DF_CPU=80000000L",
]
CXX_FLAGS = ["-std=gnu++17", "-O1", "-fno-strict-aliasing", "-fdiagnostics-color=always"]
C_FLAGS = ["-std=gnu11", "-O1", "-fdiagnostics-color=always"]
LINK_FLAGS = ["-static", "-pthread", "-lws2_32", "-lwinmm"]


class BuildError(Exception):
    pass


def find_compiler():
    """g++ aus dem PATH oder aus den ueblichen Installationsorten."""
    gxx = shutil.which("g++")
    if gxx:
        return Path(gxx)
    local = Path(os.environ.get("LOCALAPPDATA", ""))
    patterns = [
        (local / "Microsoft" / "WinGet" / "Packages", "BrechtSanders.WinLibs*/mingw64/bin/g++.exe"),
        (Path("C:/msys64"), "ucrt64/bin/g++.exe"),
        (Path("C:/msys64"), "mingw64/bin/g++.exe"),
        (Path("C:/"), "mingw64/bin/g++.exe"),
        (Path("C:/"), "winlibs*/mingw64/bin/g++.exe"),
    ]
    for base, pattern in patterns:
        if base.is_dir():
            hits = sorted(base.glob(pattern))
            if hits:
                return hits[-1]
    raise BuildError(
        "g++ nicht gefunden. MinGW-w64 installieren, z.B.:\n"
        "  winget install BrechtSanders.WinLibs.POSIX.UCRT\n"
        "und danach ein neues Terminal oeffnen (siehe README, Voraussetzungen)."
    )


def cache_dir():
    # bewusst unter %TEMP%: das Python aus dem Microsoft Store leitet Schreibzugriffe auf
    # andere Ordner in %LOCALAPPDATA% in einen privaten Ordner um, den g++ nicht sieht
    d = Path(os.environ.get("TEMP", Path.home())) / "nodemcu-sim" / "_cache"
    d.mkdir(parents=True, exist_ok=True)
    return d


def _write_if_changed(path, text):
    path = Path(path)
    if path.is_file() and path.read_text(encoding="utf-8", errors="replace") == text:
        return
    path.write_text(text, encoding="utf-8", newline="\n")


def prepare(project, build_dir):
    """Sketch-Dateien in das Build-Verzeichnis kopieren und main.ino umwandeln."""
    src_dir = build_dir / "sketch"
    src_dir.mkdir(parents=True, exist_ok=True)
    wanted = set()
    for f in project.sources():
        rel = f.relative_to(project.sketch_dir)
        dst = src_dir / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        if not dst.is_file() or dst.read_bytes() != f.read_bytes():
            shutil.copy2(f, dst)
        wanted.add(dst.resolve())
    sketch_main = src_dir / "sketch_main.cpp"
    _write_if_changed(sketch_main, ino2cpp.convert(project.ino_files, project.main_ino))
    wanted.add(sketch_main.resolve())
    # Dateien entfernen, die es im Projekt nicht mehr gibt
    for f in list(src_dir.rglob("*")):
        if f.is_file() and f.resolve() not in wanted:
            f.unlink()

    # Oberflaeche einbetten
    html = (SIM_ROOT / "ui" / "index.html").read_text(encoding="utf-8")
    delim = "NODEMCUSIMUI"
    if (")" + delim + '"') in html:
        raise BuildError("ui/index.html enthaelt das Raw-String-Ende )%s\"" % delim)
    ui_cpp = build_dir / "ui_html.cpp"
    _write_if_changed(ui_cpp, 'extern const char* const NODEMCU_SIM_UI_HTML;\n'
                              'const char* const NODEMCU_SIM_UI_HTML = R"%s(%s)%s";\n' % (delim, html, delim))
    return src_dir, ui_cpp


def _deps_newer(obj, dep_file):
    """True, wenn eine Abhaengigkeit aus der .d-Datei neuer als das Objekt ist."""
    if not dep_file.is_file():
        return True
    t = obj.stat().st_mtime
    text = dep_file.read_text(encoding="utf-8", errors="replace").replace("\\\n", " ")
    # "ziel.o: dep1 dep2 ..." - nicht am Doppelpunkt des Laufwerksbuchstabens trennen
    m = re.search(r":\s", text)
    if not m:
        return True
    deps = text[m.end():]
    # Pfade mit Leerzeichen sind mit "\ " maskiert
    tokens = deps.replace("\\ ", "\0").split()
    for tok in tokens:
        p = Path(tok.replace("\0", " "))
        try:
            if p.stat().st_mtime > t:
                return True
        except OSError:
            return True
    return False


class Unit:
    def __init__(self, src, obj, flags, quiet):
        self.src = Path(src)
        self.obj = Path(obj)
        self.flags = flags
        self.quiet = quiet

    def needs_build(self):
        if not self.obj.is_file():
            return True
        if self.src.stat().st_mtime > self.obj.stat().st_mtime:
            return True
        return _deps_newer(self.obj, self.obj.with_suffix(".d"))


def build(project, build_dir, verbose=False):
    gxx = find_compiler()
    gcc = gxx.with_name("gcc.exe") if gxx.with_name("gcc.exe").is_file() else gxx
    env = dict(os.environ)
    env["PATH"] = str(gxx.parent) + os.pathsep + env.get("PATH", "")

    libs = resolve_libraries(project)
    build_dir.mkdir(parents=True, exist_ok=True)
    src_dir, ui_cpp = prepare(project, build_dir)

    include_dirs = [src_dir, CORE_DIR] + libs.include_dirs()
    inc_flags = ["-I" + str(d) for d in include_dirs]

    obj_dir = build_dir / "obj"
    obj_dir.mkdir(exist_ok=True)
    shared = cache_dir() / "obj"
    shared.mkdir(exist_ok=True)

    units = []
    sketch_files = [p for p in src_dir.rglob("*") if p.suffix.lower() in (".cpp", ".c", ".cc", ".cxx")]
    for f in sketch_files:
        rel = f.relative_to(src_dir).as_posix().replace("/", "__")
        units.append(Unit(f, obj_dir / (rel + ".o"), inc_flags, False))
    units.append(Unit(ui_cpp, obj_dir / "ui_html.o", [], True))

    # Simulator-Kern, Nachbauten und echte Bibliotheken: Objekte im Cache wiederverwenden
    shared_files = sorted(CORE_DIR.glob("*.cpp")) + libs.sim_sources() + libs.real_sources()
    flag_key = " ".join(DEFINES + CXX_FLAGS + [str(d) for d in [CORE_DIR] + libs.include_dirs()])
    for f in shared_files:
        h = hashlib.sha1((str(f.resolve()) + "|" + flag_key).encode("utf-8")).hexdigest()[:12]
        units.append(Unit(f, shared / ("%s_%s.o" % (f.stem, h)), ["-I" + str(CORE_DIR)] + ["-I" + str(d) for d in libs.include_dirs()], True))

    todo = [u for u in units if u.needs_build()]
    if libs.sim or libs.real:
        print("  Nachbauten: %s" % (", ".join(libs.sim) or "-"))
        print("  echte Bibliotheken: %s" % (", ".join("%s (%s)" % (n, p) for n, p in libs.real.items()) or "-"))
    print("  kompiliere %d von %d Dateien mit %s" % (len(todo), len(units), gxx))

    def compile_unit(u):
        is_c = u.src.suffix.lower() == ".c"
        cmd = [str(gcc if is_c else gxx)] + (C_FLAGS if is_c else CXX_FLAGS) + DEFINES + u.flags
        if u.quiet:
            cmd.append("-w")
        cmd += ["-MMD", "-MF", str(u.obj.with_suffix(".d")), "-c", str(u.src), "-o", str(u.obj)]
        if verbose:
            print(" ".join(cmd))
        r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", env=env)
        return u, r

    failed = []
    if todo:
        workers = max(1, min(len(todo), os.cpu_count() or 4))
        with ThreadPoolExecutor(max_workers=workers) as pool:
            for u, r in pool.map(compile_unit, todo):
                out = (r.stdout + r.stderr).strip()
                if out:
                    sys.stdout.write(out + "\n")
                if r.returncode != 0:
                    failed.append(u)
                    try:
                        u.obj.unlink()
                    except OSError:
                        pass
    if failed:
        raise BuildError("Kompilieren fehlgeschlagen: %s" % ", ".join(u.src.name for u in failed))

    exe = build_dir / "sketch.exe"
    newest = max(u.obj.stat().st_mtime for u in units)
    if todo or not exe.is_file() or exe.stat().st_mtime < newest:
        cmd = [str(gxx)] + [str(u.obj) for u in units] + ["-o", str(exe)] + LINK_FLAGS
        if verbose:
            print(" ".join(cmd))
        r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", env=env)
        out = (r.stdout + r.stderr).strip()
        if out:
            sys.stdout.write(out + "\n")
        if r.returncode != 0:
            raise BuildError("Linken fehlgeschlagen")
    return exe
