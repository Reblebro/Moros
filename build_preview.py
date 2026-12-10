"""Build an executable Python zipapp without bundling tests or personal data."""
from pathlib import Path
import tempfile, shutil, zipapp, hashlib
from moros_core import VERSION

def build():
    here=Path(__file__).resolve().parent
    output=here/"dist"
    output.mkdir(exist_ok=True)
    target=output/f"moros-{VERSION}.pyz"
    with tempfile.TemporaryDirectory() as d:
        stage=Path(d)
        for name in ("moros.py","moros_core.py","moros_accounts.py","moros_art.py"):
            shutil.copyfile(here/name,stage/name)
        (stage/"assets").mkdir()
        shutil.copyfile(here/"assets"/"moros.svg",stage/"assets"/"moros.svg")
        zipapp.create_archive(stage,target,interpreter="/usr/bin/env python3",main="moros:main",compressed=True)
    checksum=hashlib.sha256(target.read_bytes()).hexdigest()
    (output/(target.name+".sha256")).write_text(f"{checksum}  {target.name}\n")
    print(target)
    return target

if __name__=="__main__":build()
