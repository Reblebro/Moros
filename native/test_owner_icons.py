import hashlib
import json
import tempfile
import unittest
from pathlib import Path
from PIL import Image
from owner_icons import FILES, build_header

class IconIntake(unittest.TestCase):
    def test_exact_files_and_provenance(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            with self.assertRaises(FileNotFoundError): build_header(root)
            for filename in FILES.values():
                Image.new("RGBA",(64,64),(17,34,51,255)).save(root/filename,lossless=True)
            header,manifest=build_header(root)
            manifest=json.loads(manifest)
            for name,filename in FILES.items():
                self.assertEqual(manifest[name]["sha256"],hashlib.sha256((root/filename).read_bytes()).hexdigest())
                self.assertIn(f"owner_{name}[",header)
            self.assertIn("0xff112233u",header)
            (root/FILES["aether"]).unlink()
            with self.assertRaises(FileNotFoundError):build_header(root)
if __name__=="__main__":unittest.main()
