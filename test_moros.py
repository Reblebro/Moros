import tempfile, unittest, json
from pathlib import Path
from moros_core import Library, steam_games, heroic_games, vdf
class CoreTests(unittest.TestCase):
    def test_import_and_persistence(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);f=p/"game.apk";f.write_bytes(b"test")
            l=Library(p/"library.json");g=l.import_file(f);g.favorite=True;l.save()
            self.assertEqual(g.platform,"Android")
            self.assertEqual(len(l.games),1)
            l=Library(p/"library.json");l.import_file(f)
            self.assertTrue(l.games[g.id].favorite);self.assertEqual(len(l.games),1)
            l.remove(g.id);self.assertTrue(f.exists())
    def test_steam_scan(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);sa=p/"steamapps";(sa/"common"/"Test Game").mkdir(parents=True)
            (sa/"appmanifest_42.acf").write_text('"AppState" { "appid" "42" "name" "Test Game" "installdir" "Test Game" }')
            games=steam_games([p]);self.assertEqual(len(games),1);self.assertTrue(games[0].installed)
            self.assertEqual(games[0].external_id,"42")
    def test_heroic_scan(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);(p/"installed.json").write_text(json.dumps({"test":{"title":"Test","install_path":tmp}}))
            self.assertEqual(heroic_games([p])[0].title,"Test")
    def test_invalid_vdf(self):
        with self.assertRaises(ValueError):vdf('"AppState" { "appid" "42"')
if __name__=="__main__":unittest.main()
