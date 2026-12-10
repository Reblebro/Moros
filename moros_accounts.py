"""Opt-in official Steam catalog retrieval. Never persist or log the API key."""
import json, re
from urllib.request import Request, build_opener, HTTPRedirectHandler
from urllib.parse import urlencode
from urllib.error import HTTPError, URLError
from moros_core import Game

class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None

def steam_catalog(payload):
    if not isinstance(payload, dict) or not isinstance(payload.get("response"), dict):
        raise ValueError("Steam returned an unexpected catalog response.")
    response = payload["response"]
    if "games" not in response and response.get("game_count") != 0:
        raise ValueError("Steam did not expose this library. Check game-details visibility and API access.")
    games = response.get("games", [])
    if not isinstance(games, list):
        raise ValueError("Steam returned an invalid game list.")
    output = {}
    for entry in games:
        if not isinstance(entry, dict):
            continue
        appid = str(entry.get("appid", ""))
        if not re.fullmatch(r"[1-9][0-9]{0,9}", appid):
            continue
        name = entry.get("name")
        if not isinstance(name, str) or not name.strip():
            name = "Steam app " + appid
        output[appid] = Game("steam:"+appid, name, "Steam", "PC", launch_kind="steam", external_id=appid)
    return list(output.values())

def fetch_steam_catalog(steamid, api_key):
    if not re.fullmatch(r"[0-9]{17}", steamid):
        raise ValueError("Enter the 17-digit SteamID64.")
    if not re.fullmatch(r"[A-Fa-f0-9]{32}", api_key):
        raise ValueError("Enter a valid 32-character Steam Web API key.")
    query = urlencode({"steamid":steamid, "key":api_key, "include_appinfo":1, "include_played_free_games":1, "format":"json"})
    req = Request("https://api.steampowered.com/IPlayerService/GetOwnedGames/v1/?"+query, headers={"Accept":"application/json","User-Agent":"Moros/0.1"})
    try:
        with build_opener(NoRedirect()).open(req, timeout=15) as res:
            raw = res.read(16*1024*1024+1)
        if len(raw)>16*1024*1024:
            raise ValueError("Steam catalog exceeded the response limit.")
        return steam_catalog(json.loads(raw))
    except HTTPError as e:
        raise RuntimeError("Steam request failed (HTTP "+str(e.code)+").") from None
    except (URLError, TimeoutError, OSError):
        raise RuntimeError("Steam connection failed or timed out.") from None
