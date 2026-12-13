"""Embed owner-supplied approved icon files, with source SHA-256 provenance.
Build-time only: no network, source modifications or substitute artwork."""
from pathlib import Path
import hashlib
import json
FILES = {
    "naroth": "naroth-emblem-64.png",
    "aether": "aether-original.webp",
    "moros": "moros-64.webp",
}
def build_header(directory):
    from PIL import Image
    directory=Path(directory)
    lines=["/* Owner-supplied icons. */","#ifndef MOROS_OWNER_ICONS_H","#define MOROS_OWNER_ICONS_H","#define MOROS_OWNER_ICONS 1"]
    manifest={}
    for name,filename in FILES.items():
        path=directory/filename
        if not path.is_file():raise FileNotFoundError(f"Approved icon missing: {path}")
        data=path.read_bytes()
        with Image.open(path) as src:
            if src.width>8192 or src.height>8192:raise ValueError("Unexpected icon size")
            rgba=src.convert("RGBA")
            size=24 if name=="moros" else 48
            rgba.thumbnail((size,size),Image.Resampling.LANCZOS)
            canvas=Image.new("RGBA",(size,size))
            canvas.paste(rgba,((size-rgba.width)//2,(size-rgba.height)//2))
            vals=[f"0x{a:02x}{r:02x}{g:02x}{b:02x}u" for r,g,b,a in canvas.getdata()]
            lines.append(f"static const uint32_t owner_{name}[{size*size}]={{")
            lines.extend(",".join(vals[i:i+12])+"," for i in range(0,len(vals),12))
            lines.append("};")
        manifest[name]={"source":filename,"sha256":hashlib.sha256(data).hexdigest(),"render_size":size}
    lines.append("#endif")
    return "\n".join(lines)+"\n",json.dumps(manifest,indent=2)+"\n"
