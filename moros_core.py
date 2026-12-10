"""Moros portable library domain and Linux preview adapters."""
from dataclasses import dataclass, asdict
from pathlib import Path
import json, os, re, shutil, subprocess, tempfile, time, hashlib

VERSION = "0.1.0-dev.2"
SOURCES = ("Steam", "Heroic", "GOG Galaxy", "Rockstar", "Local")
FORMATS = {".apk":"Android", ".xapk":"Android", ".ipa":"iOS", ".wbfs":"Wii", ".rvz":"GameCube / Wii", ".gcm":"GameCube", ".iso":"Disc image", ".nes":"NES", ".sfc":"SNES", ".gba":"Game Boy Advance", ".n64":"Nintendo 64", ".nds":"Nintendo DS", ".chd":"Disc image", ".cue":"Disc image"}
@dataclass
class Game:
    id: str
    title: str
    source: str
    platform: str
    path: str = ""
    installed: bool = False
    favorite: bool = False
    played: float = 0
    launch_kind: str = ""
    external_id: str = ""

def local_id(path):
    return "local:" + hashlib.sha256(str(path.resolve()).encode()).hexdigest()[:24]

class Library:
    def __init__(self, path):
        self.path = Path(path)
        self.games = {}
        if self.path.exists():
            data = json.loads(self.path.read_text(encoding="utf-8"))
            if data.get("schema") != 1:
                raise ValueError("Unsupported library schema")
            self.games = {g["id"]: Game(**g) for g in data["games"]}
    def save(self):
        self.path.parent.mkdir(parents=True, exist_ok=True)
        fd, tmp = tempfile.mkstemp(prefix=".moros-", dir=self.path.parent)
        try:
            with os.fdopen(fd, "w", encoding="utf-8") as f:
                json.dump({"schema":1, "games":[asdict(g) for g in self.games.values()]}, f, indent=2)
                f.flush()
                os.fsync(f.fileno())
            os.replace(tmp, self.path)
        finally:
            if os.path.exists(tmp): os.unlink(tmp)
    def upsert(self, game):
        old = self.games.get(game.id)
        if old:
            game.favorite, game.played = old.favorite, old.played
        self.games[game.id] = game
    def import_file(self, filename, source="Local"):
        path = Path(filename).expanduser().resolve(strict=True)
        if not path.is_file(): raise ValueError("Choose a regular file.")
        ext = path.suffix.lower()
        platform = FORMATS.get(ext)
        if platform:
            g = Game(local_id(path), path.stem, source, platform, str(path), True)
        elif os.access(path, os.X_OK) and ext not in (".exe", ".msi", ".bat", ".cmd"):
            g = Game(local_id(path), path.stem, source, "Linux", str(path), True, launch_kind="local")
        else:
            g = Game(local_id(path), path.stem, source, "PC / Other", str(path), True)
        self.upsert(g)
        return g
    def scan(self, source, locations):
        if source == "Steam": results = steam_games(locations)
        elif source == "Heroic": results = heroic_games(locations)
        else: raise ValueError("This source has no automatic importer yet.")
        for game in results: self.upsert(game)
        self.save()
        return len(results)
    def merge_steam_catalog(self, records):
        # Additive sync: never erase local installs or records from other accounts.
        for game in records:
            if game.source != "Steam" or game.launch_kind != "steam":
                raise ValueError("Invalid Steam catalog record")
            old = self.games.get(game.id)
            if old:
                game.path, game.installed = old.path, old.installed
            self.upsert(game)
        self.save()
    def import_archive_folder(self, directory):
        count = 0
        root = Path(directory).resolve(strict=True)
        for folder, dirs, files in os.walk(root, followlinks=False):
            dirs[:] = [d for d in dirs if not (Path(folder)/d).is_symlink()]
            for name in files:
                p = Path(folder)/name
                if p.suffix.lower() in FORMATS and not p.is_symlink():
                    try:
                        self.import_file(p)
                        count += 1
                    except (OSError, ValueError):
                        continue
        self.save()
        return count
    def remove(self, game_id):
        self.games.pop(game_id, None)
        self.save()

# Steam ACF and libraryfolders are Valve KeyValues, not JSON.
def vdf(text):
    tokens = re.findall(r'"(?:\\.|[^"\\])*"|[{}]|//[^\n]*', text)
    tokens = [t for t in tokens if not t.startswith("//")]
    pos = 0
    def unquote(s):
        return re.sub(r'\\(["\\])', r'\1', s[1:-1])
    def parse(nested=False):
        nonlocal pos
        out = {}
        while pos < len(tokens):
            key = tokens[pos]; pos += 1
            if key == "}":
                if not nested: raise ValueError("Unexpected brace")
                return out
            if not key.startswith('"') or pos >= len(tokens): raise ValueError("Invalid KeyValues")
            val = tokens[pos]; pos += 1
            if val == "{": out[unquote(key)] = parse(True)
            elif val.startswith('"'): out[unquote(key)] = unquote(val)
            else: raise ValueError("Invalid KeyValues value")
        if nested: raise ValueError("Unclosed KeyValues block")
        return out
    return parse()

def steam_games(roots):
    libraries = set()
    for root in map(Path, roots):
        sa = root if root.name == "steamapps" else root / "steamapps"
        if not sa.is_dir(): continue
        libraries.add(sa.resolve())
        lf = sa / "libraryfolders.vdf"
        try:
            folders = vdf(lf.read_text(errors="replace")).get("libraryfolders", {})
            for k, item in folders.items():
                if k.isdigit():
                    value = item.get("path") if isinstance(item, dict) else item
                    if value: libraries.add((Path(value)/"steamapps").resolve())
        except (OSError, ValueError): pass
    games = {}
    for sa in sorted(libraries):
        for manifest in sa.glob("appmanifest_*.acf"):
            try:
                a = vdf(manifest.read_text(errors="replace"))["AppState"]
                appid = a["appid"]
                if not appid.isascii() or not appid.isdigit(): continue
                folder = sa / "common" / a.get("installdir", "")
                installed = folder.is_dir() and bool(a.get("installdir"))
                game = Game("steam:"+appid, a["name"], "Steam", "PC", str(folder), installed, launch_kind="steam", external_id=appid)
                if game.id not in games or installed: games[game.id] = game
            except (OSError, ValueError, KeyError, TypeError): continue
    return list(games.values())

def heroic_games(roots):
    games = {}
    for root in map(Path, roots):
        for manifest in (root/"legendaryConfig"/"legendary"/"installed.json", root/"gog_store"/"installed.json", root/"nile_config"/"installed.json", root/"installed.json", root.parent/"legendary"/"installed.json"):
            try:
                raw = json.loads(manifest.read_text(encoding="utf-8"))
                if isinstance(raw, dict): raw = raw.get("installed", raw.get("games", raw))
                items = raw.items() if isinstance(raw, dict) else enumerate(raw)
                for key, a in items:
                    if not isinstance(a, dict): continue
                    ident = str(a.get("app_name") or a.get("appName") or key)
                    title = a.get("title") or a.get("name") or ident
                    path = a.get("install_path") or a.get("installPath") or ""
                    if not isinstance(path, str) or not isinstance(title, str): continue
                    gid = "heroic:"+manifest.parent.name+":"+ident
                    games[gid] = Game(gid, title, "Heroic", "PC", path, bool(path and Path(path).is_dir()), external_id=ident)
            except (OSError, ValueError, TypeError): continue
    return list(games.values())

def source_roots(source):
    home = Path.home()
    if source == "Steam":
        return [home/".steam/steam", home/".local/share/Steam", home/".var/app/com.valvesoftware.Steam/.local/share/Steam"]
    if source == "Heroic":
        return [home/".config/heroic", home/".var/app/com.heroicgameslauncher.hgl/config/heroic"]
    return []

def launch(game):
    """Only explicit user-selected native executables or validated Steam IDs."""
    if game.launch_kind == "steam" and game.external_id.isascii() and game.external_id.isdigit():
        steam = shutil.which("steam")
        if steam:
            return subprocess.Popen([steam, "-applaunch", game.external_id], start_new_session=True)
        flatpak = shutil.which("flatpak")
        if flatpak:
            check = subprocess.run([flatpak, "info", "com.valvesoftware.Steam"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            if check.returncode == 0:
                return subprocess.Popen([flatpak, "run", "com.valvesoftware.Steam", "-applaunch", game.external_id], start_new_session=True)
        raise RuntimeError("Steam is not installed or detectable.")
    if game.launch_kind == "local":
        p = Path(game.path)
        if not p.is_file() or not os.access(p, os.X_OK): raise RuntimeError("Executable missing or not executable.")
        return subprocess.Popen([str(p)], cwd=p.parent, start_new_session=True)
    raise RuntimeError("No compatible runtime is connected for this title yet.")
