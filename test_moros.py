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
class ConstellationTests(unittest.TestCase):
    def test_heroic_runner(self):
        from moros_core import heroic_uri
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);(p/"gog_store").mkdir()
            (p/"gog_store"/"installed.json").write_text(json.dumps({"123":{"title":"GOG title","install_path":tmp}}))
            g=heroic_games([p])[0]
            self.assertEqual(g.runner,"gog")
            self.assertEqual(heroic_uri(g),"heroic://launch?appName=123&runner=gog")
            g.external_id="a&runner=nile"
            with self.assertRaises(RuntimeError):heroic_uri(g)
    def test_gog_scan(self):
        from moros_core import gog_games
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);(p/"goggame-123.info").write_text(json.dumps({"gameId":"123","name":"Test GOG"}))
            self.assertEqual(gog_games([p])[0].id,"gog:123")
    def test_csv_and_custom_title(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);f=p/"games.csv";f.write_text("title,id\nTest,123\n")
            l=Library(p/"db.json");l.import_catalog_csv(f,"Rockstar")
            g=next(iter(l.games.values()));g.custom_title="My Game";g.favorite=True;l.preferences["reduce_motion"]=True;l.save()
            l.import_catalog_csv(f,"Rockstar");l=Library(l.path)
            self.assertEqual(len(l.games),1);self.assertEqual(l.games[g.id].custom_title,"My Game")
            self.assertTrue(l.preferences["reduce_motion"]);self.assertTrue(l.games[g.id].favorite);self.assertFalse(l.games[g.id].launch_kind)
    def test_missing_path(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);f=p/"game.apk";f.touch()
            l=Library(p/"db.json");g=l.import_file(f);l.save();f.unlink()
            self.assertEqual(l.refresh_presence(),1);self.assertFalse(g.installed)
class PackagingTests(unittest.TestCase):
    def test_steam_art_lookup(self):
        from moros_art import steam_cover
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);c=p/"appcache"/"librarycache";c.mkdir(parents=True)
            cover=c/"42_library_hero.jpg";cover.touch()
            self.assertEqual(steam_cover("42",[p]),cover)
            self.assertIsNone(steam_cover("../42",[p]))
    def test_pure_discovery(self):
        from moros_core import archive_games
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);(p/"game.wbfs").touch();(p/"other.txt").touch()
            rows=archive_games(p)
            self.assertEqual(len(rows),1);self.assertEqual(rows[0].platform,"Wii")
            self.assertEqual(set(x.name for x in p.iterdir()),{"game.wbfs","other.txt"})
class AppearanceTests(unittest.TestCase):
    def test_migrate_and_validate(self):
        from moros_core import normalize_preferences, DEFAULT_PREFERENCES
        self.assertEqual(normalize_preferences(None),DEFAULT_PREFERENCES)
        self.assertEqual(normalize_preferences({"reduce_motion":True})["card_height"],116)
        p=normalize_preferences({"card_height":220,"page_size":True,"grid_columns":99,"cover_art":False})
        self.assertEqual(p["card_height"],220);self.assertEqual(p["page_size"],24)
        self.assertEqual(p["grid_columns"],0);self.assertFalse(p["cover_art"])
    def test_persistence(self):
        with tempfile.TemporaryDirectory() as tmp:
            l=Library(Path(tmp)/"library.json")
            l.preferences.update({"grid_columns":3,"card_height":172,"quick_actions":False,"page_size":48})
            l.save();self.assertEqual(Library(l.path).preferences,l.preferences)
    def test_responsive_columns(self):
        from moros_core import grid_columns
        self.assertEqual(grid_columns(240,4),1);self.assertEqual(grid_columns(950,0),3)
        self.assertEqual(grid_columns(1900,2),2);self.assertEqual(grid_columns(1900,0),4)
if __name__=="__main__":unittest.main()
