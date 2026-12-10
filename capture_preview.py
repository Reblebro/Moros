"""Capture the real desktop preview with an isolated illustrative library."""
from pathlib import Path
import tempfile
import tkinter as tk
from PIL import ImageGrab
from moros import Moros
from moros_core import Library, Game

def capture():
    out=Path("screenshots")
    out.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as temp:
        lib=Library(Path(temp)/"library.json")
        examples=[
            Game("steam:620","Portal 2","Steam","PC",installed=True,favorite=True,launch_kind="steam",external_id="620"),
            Game("steam:413150","Stardew Valley","Steam","PC",installed=True,launch_kind="steam",external_id="413150"),
            Game("heroic:legendary:example","Hades","Heroic","PC",installed=True,launch_kind="heroic",external_id="example",runner="legendary"),
            Game("gog:example","The Witcher 3","GOG Galaxy","PC",installed=False),
            Game("catalog:rockstar:example","Red Dead Redemption 2","Rockstar","PC"),
            Game("local:wii","Mario Kart Wii","Local","Wii",installed=True),
            Game("local:apk","Example Android package","Local","Android",installed=True),
            Game("local:ipa","Example iOS package","Local","iOS",installed=True),
        ]
        for g in examples:lib.upsert(g)
        root=tk.Tk()
        root.geometry("1120x740+20+20")
        app=Moros(root,lib)
        root.geometry("1120x740+20+20")
        for page in ("Home","Library","Accounts","Emulation","Settings"):
            app.navigate(page)
            root.update_idletasks()
            root.update()
            root.after(250)
            root.update()
            x,y=root.winfo_rootx(),root.winfo_rooty()
            ImageGrab.grab(bbox=(x,y,x+root.winfo_width(),y+root.winfo_height())).save(out/(page.lower()+".png"))
        root.destroy()
    (out/"README.txt").write_text("Actual Moros Linux/Tk preview captured under Xvfb. Sample library records only; no games or accounts are connected. Not Voramnia.\n")

if __name__=="__main__":capture()
