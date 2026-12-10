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
class SecondLightTests(unittest.TestCase):
    def test_catalog_merge(self):
        from moros_accounts import steam_catalog
        from moros_core import Game
        with tempfile.TemporaryDirectory() as tmp:
            l=Library(Path(tmp)/"library.json")
            l.upsert(Game("steam:42","Local","Steam","PC",tmp,True,True,123,"steam","42"))
            l.merge_steam_catalog(steam_catalog({"response":{"game_count":2,"games":[{"appid":42,"name":"Updated"},{"appid":43,"name":"Remote"}]}}))
            self.assertTrue(l.games["steam:42"].installed)
            self.assertTrue(l.games["steam:42"].favorite)
            self.assertEqual(l.games["steam:42"].played,123)
            self.assertFalse(l.games["steam:43"].installed)
            self.assertEqual(len(Library(l.path).games),2)
    def test_catalog_privacy(self):
        from moros_accounts import steam_catalog
        with self.assertRaises(ValueError):steam_catalog({"response":{}})
        self.assertEqual(steam_catalog({"response":{"game_count":0}}),[])
    def test_archive_folder(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);(p/"nested").mkdir();(p/"nested"/"wii.wbfs").touch();(p/"mobile.ipa").touch();(p/"skip.txt").touch()
            l=Library(p/"library.json")
            self.assertEqual(l.import_archive_folder(p),2)
            self.assertEqual(l.import_archive_folder(p),2)
            self.assertEqual(len(l.games),2)
            self.assertTrue(all(not g.launch_kind for g in l.games.values()))
if __name__=="__main__":unittest.main()
