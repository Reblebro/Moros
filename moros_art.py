"""Read existing local Steam cover art. No network calls or image harvesting."""
from pathlib import Path
from functools import lru_cache
from moros_core import source_roots

def steam_cover(appid,roots=None):
    if not appid or not appid.isascii() or not appid.isdigit():return None
    for root in roots if roots is not None else source_roots("Steam"):
        cache=Path(root)/"appcache"/"librarycache"
        for name in (f"{appid}_library_hero.jpg",f"{appid}_header.jpg",f"{appid}_library_600x900.jpg",f"{appid}/library_hero.jpg",f"{appid}/header.jpg",f"{appid}/library_capsule.jpg"):
            path=cache/name
            try:
                if path.is_file() and path.stat().st_size<=20*1024*1024:return path
            except OSError:continue
        folder=cache/appid
        if folder.is_dir():
            for sub in sorted(folder.iterdir())[:32]:
                if not sub.is_dir() or sub.is_symlink():continue
                for name in ("library_hero.jpg","header.jpg","library_capsule.jpg"):
                    path=sub/name
                    try:
                        if path.is_file() and path.stat().st_size<=20*1024*1024:return path
                    except OSError:continue
    return None

@lru_cache(maxsize=48)
def thumbnail(filename,mtime,width,height):
    try:
        from PIL import Image,ImageOps
        with Image.open(filename) as im:
            if im.width*im.height>24000000:return None
            return ImageOps.fit(im.convert("RGB"),(width,height),method=Image.Resampling.LANCZOS)
    except (ImportError,OSError,ValueError,AttributeError):
        return None

def cover_photo(game,width,height):
    if game.source!="Steam" or width<16 or height<16:return None
    try:
        from PIL import ImageTk
        path=steam_cover(game.external_id)
        if path is None:return None
        image=thumbnail(str(path),path.stat().st_mtime_ns,width,height)
        return ImageTk.PhotoImage(image) if image is not None else None
    except (ImportError,OSError,ValueError):return None
