"""Moros desktop preview. Native Voramnia frontend will replace this host adapter."""
import tkinter as tk
from tkinter import filedialog, messagebox, simpledialog
from pathlib import Path
import math, random, time, os, threading, queue
from moros_accounts import fetch_steam_catalog
from moros_core import Library, SOURCES, FORMATS, VERSION, source_roots, launch

BG="#080b17"; PANEL="#101629"; CARD="#171f36"; TEXT="#eef2ff"; MUTED="#9caac9"; ACC="#9c8cff"; CYAN="#80d9e9"
FONT="DejaVu Sans"
def roundrect(c,x1,y1,x2,y2,r,**kw):
    points=[x1+r,y1,x2-r,y1,x2,y1,x2,y1+r,x2,y2-r,x2,y2,x2-r,y2,x1+r,y2,x1,y2,x1,y2-r,x1,y1+r,x1,y1]
    return c.create_polygon(points,smooth=True,splinesteps=20,**kw)
class Pill(tk.Canvas):
    def __init__(self,parent,label,action,width=152,primary=False,background=PANEL):
        super().__init__(parent,width=width,height=38,bg=background,highlightthickness=0,takefocus=1,cursor="hand2")
        self.label=label;self.action=action;self.w=width;self.primary=primary;self.hover=False
        for event, state in (("<Enter>",True),("<Leave>",False),("<FocusIn>",True),("<FocusOut>",False)):
            self.bind(event,lambda e,s=state:self.paint(s))
        self.bind("<Button-1>",lambda e:self.action())
        self.bind("<Return>",lambda e:self.action())
        self.bind("<space>",lambda e:self.action())
        self.paint(False)
    def paint(self,hover):
        self.delete("all")
        fill=("#c0b4ff" if hover else ACC) if self.primary else ("#303b5b" if hover else CARD)
        roundrect(self,1,1,self.w-1,37,16,fill=fill,outline=CYAN if hover else "#414a6c")
        self.create_text(self.w/2,19,text=self.label,fill=BG if self.primary else TEXT,font=(FONT,10,"bold"))
def label(parent,text,size=11,color=TEXT,**kw):
    return tk.Label(parent,text=text,font=(FONT,size),bg=parent.cget("bg"),fg=color,**kw)

class Moros:
    def __init__(self,root,library):
        self.root=root; self.lib=library; self.page="Home";self.filter="All";self.detail_id=None;self.jobs=[];self.reduce=False;self.syncing=False;self.sync_results=queue.Queue()
        root.title("Moros • Omnivareth");root.geometry("1120x740");root.minsize(800,570);root.configure(bg=BG)
        root.grid_columnconfigure(1,weight=1);root.grid_rowconfigure(0,weight=1)
        self.nav=tk.Frame(root,bg=PANEL,width=208);self.nav.grid(row=0,column=0,sticky="ns");self.nav.grid_propagate(False)
        brand=tk.Canvas(self.nav,bg=PANEL,height=112,width=208,highlightthickness=0);brand.pack(fill="x")
        brand.create_oval(22,21,60,59,outline=ACC,width=2);brand.create_arc(12,28,70,53,start=20,extent=320,style="arc",outline=CYAN,width=2)
        brand.create_text(77,39,text="MOROS",font=(FONT,19,"bold"),fill=TEXT,anchor="w");brand.create_text(24,82,text="OMNIVARETH  /  GAME HUB",font=(FONT,8),fill=MUTED,anchor="w")
        self.navitems={}
        for page in ("Home","Library","Accounts","Emulation","Downloads","Settings"):
            b=Pill(self.nav,page,lambda p=page:self.navigate(p),width=178)
            b.pack(padx=14,pady=4);self.navitems[page]=b
        label(self.nav,"HOST PREVIEW\n"+VERSION,9,MUTED,justify="left").pack(side="bottom",anchor="w",padx=20,pady=22)
        main=tk.Frame(root,bg=BG);main.grid(row=0,column=1,sticky="nsew");main.grid_rowconfigure(2,weight=1);main.grid_columnconfigure(0,weight=1)
        self.hero=tk.Canvas(main,bg=BG,height=142,highlightthickness=0);self.hero.grid(row=0,column=0,sticky="ew");self.hero.bind("<Configure>",lambda e:self.paint_hero())
        bar=tk.Frame(main,bg=BG);bar.grid(row=1,column=0,sticky="ew",padx=24,pady=(6,12));bar.grid_columnconfigure(0,weight=1)
        self.query=tk.StringVar(); self.entry=tk.Entry(bar,textvariable=self.query,font=(FONT,12),bg=CARD,fg=TEXT,insertbackground=TEXT,relief="flat")
        self.entry.grid(row=0,column=0,sticky="ew",ipady=9,padx=(0,12))
        self.query.trace_add("write",lambda *_:self.render() if self.page in ("Library","Home","Emulation") else None)
        Pill(bar,"Import files",self.import_files,132,True,BG).grid(row=0,column=1)
        self.canvas=tk.Canvas(main,bg=BG,highlightthickness=0); self.canvas.grid(row=2,column=0,sticky="nsew",padx=(24,6))
        self.scroll=tk.Scrollbar(main,orient="vertical",command=self.canvas.yview);self.scroll.grid(row=2,column=1,sticky="ns")
        self.canvas.configure(yscrollcommand=self.scroll.set)
        self.body=tk.Frame(self.canvas,bg=BG);self.window=self.canvas.create_window((0,0),window=self.body,anchor="nw")
        self.body.bind("<Configure>",lambda e:self.canvas.configure(scrollregion=self.canvas.bbox("all")))
        self.canvas.bind("<Configure>",lambda e:self.canvas.itemconfigure(self.window,width=e.width))
        root.bind("<Button-4>",lambda e:self.canvas.yview_scroll(-3,"units"));root.bind("<Button-5>",lambda e:self.canvas.yview_scroll(3,"units"))
        self.status=tk.StringVar(value="Ready • Your library stays on this device.")
        label(main,"",9,MUTED,textvariable=self.status,anchor="w").grid(row=3,column=0,sticky="ew",padx=24,pady=8)
        self.tick=0;self.render();self.animate();self.root.after(150,self.poll_sync)
    def paint_hero(self):
        c=self.hero;w=c.winfo_width();h=142;c.delete("all")
        for y in range(0,h,4):
            k=y/h; c.create_rectangle(0,y,w,y+4,fill="#%02x%02x%02x"%(int(11+9*k),int(14+8*k),int(34+23*k)),outline="")
        rng=random.Random(81)
        for _ in range(95):
            x=rng.random()*w;y=rng.random()*h;size=rng.choice((1,1,2));x=(x+(0 if self.reduce else self.tick*.16))%max(1,w)
            c.create_oval(x,y,x+size,y+size,fill=rng.choice(("#586389","#8494b9","#d3d9f6")),outline="")
        cx=w-130;cy=78
        for r,col in ((94,"#252448"),(77,"#39305c"),(60,"#514478")):
            c.create_oval(cx-r,cy-r,cx+r,cy+r,outline=col,width=1)
        c.create_oval(cx-42,cy-42,cx+42,cy+42,fill="#29274c",outline=ACC,width=2)
        c.create_arc(cx-72,cy-25,cx+72,cy+25,start=190,extent=185,outline=CYAN,style="arc",width=2)
        c.create_text(24,35,text="O M N I V A R E T H   /   M O R O S",anchor="w",fill=CYAN,font=(FONT,9))
        c.create_text(22,77,text=self.page,anchor="w",fill=TEXT,font=(FONT,29,"bold"))
        c.create_text(24,112,text={"Home":"Your collection, one orbit.","Library":"Every world in one place.","Accounts":"Dock your game sources.","Emulation":"Your archive beyond platforms.","Downloads":"Local launch activity.","Settings":"Make Moros yours."}[self.page],anchor="w",fill=MUTED,font=(FONT,11))
    def animate(self):
        self.tick+=1
        if not self.reduce:self.paint_hero()
        self.root.after(180,self.animate)
    def navigate(self,page):
        self.page=page;self.filter="All";self.query.set("");self.detail_id=None
        self.canvas.yview_moveto(0);self.paint_hero();self.render()
    def notice(self,txt): self.status.set(txt)
    def import_files(self,source="Local"):
        paths=filedialog.askopenfilenames(title="Import games or packages")
        if not paths:return
        count=0;errors=[]
        for path in paths:
            try:self.lib.import_file(path,source);count+=1
            except (OSError,ValueError) as e:errors.append(str(e))
        try:self.lib.save()
        except OSError as e:messagebox.showerror("Save failed",str(e));return
        self.notice(f"Imported {count} file(s)."+(f" {len(errors)} failed." if errors else ""))
        if errors:messagebox.showwarning("Some imports failed","\n".join(errors))
        self.navigate("Library")
    def import_archive_folder(self):
        folder=filedialog.askdirectory(title="Choose a folder containing console or mobile packages")
        if not folder:return
        try:
            count=self.lib.import_archive_folder(folder)
            self.notice(f"Archive scan: {count} package records found.")
            self.render()
        except (OSError,ValueError) as e:messagebox.showerror("Archive import failed",str(e))
    def sync_steam(self):
        if self.syncing:return
        steamid=simpledialog.askstring("Steam catalog","SteamID64 (17 digits):",parent=self.root)
        if not steamid:return
        key=simpledialog.askstring("Steam catalog","Steam Web API key (sent only to Steam; never saved):",parent=self.root,show="*")
        if not key:return
        self.syncing=True;self.notice("Requesting owned games from Steam…")
        def worker():
            try:self.sync_results.put((True,fetch_steam_catalog(steamid.strip(),key.strip())))
            except (RuntimeError,ValueError) as e:self.sync_results.put((False,str(e)))
            except Exception:self.sync_results.put((False,"Steam catalog request could not be completed."))
        threading.Thread(target=worker,daemon=True).start()
        self.render()
    def poll_sync(self):
        try:ok,result=self.sync_results.get_nowait()
        except queue.Empty:pass
        else:
            self.syncing=False
            if ok:
                try:
                    self.lib.merge_steam_catalog(result)
                    self.notice(f"Steam catalog: {len(result)} owned game records received.")
                except (OSError,ValueError) as e:messagebox.showerror("Save failed",str(e))
            else:
                self.notice("Steam catalog sync failed.")
                messagebox.showerror("Steam catalog",result)
            self.render()
        self.root.after(150,self.poll_sync)
    def scan(self,source,custom=False):
        roots=source_roots(source)
        if custom:
            folder=filedialog.askdirectory(title=f"Choose {source} data folder")
            if not folder:return
            roots=[Path(folder)]
        try:
            count=self.lib.scan(source,roots);self.notice(f"{source}: {count} local game records discovered.")
            self.render()
        except (OSError,ValueError) as e:messagebox.showerror("Scan failed",str(e))
    def heading(self,text,sub=""):
        label(self.body,text,16).pack(anchor="w",pady=(14,4))
        if sub:label(self.body,sub,10,MUTED,wraplength=620,justify="left").pack(anchor="w",pady=(0,10))
    def render(self):
        for child in self.body.winfo_children():child.destroy()
        for p,b in self.navitems.items():b.primary=(p==self.page);b.paint(False)
        if self.page=="Accounts":self.accounts();return
        if self.page=="Downloads":
            self.heading("Activity","Moros records launches started in this session. Store downloads are not managed yet.")
            if not self.jobs:label(self.body,"No launch activity yet.",12,MUTED).pack(anchor="w",pady=20)
            for title,proc in self.jobs:
                code=proc.poll();label(self.body,f"{title}  •  "+("Process active" if code is None else f"Process exited ({code})"),12).pack(anchor="w",pady=5)
            Pill(self.body,"Refresh activity",self.render,160,False,BG).pack(anchor="w",pady=12);return
        if self.page=="Settings":
            self.heading("Appearance","Ambient stars move slowly. Disable motion for a calmer, lower-power interface.")
            Pill(self.body,"Motion: "+("off" if self.reduce else "on"),self.toggle_motion,164,False,BG).pack(anchor="w")
            self.heading("Storage",str(self.lib.path))
            self.heading("Native integration","Linux host preview. Voramnia graphics, process, storage and account adapters are pending.")
            return
        games=list(self.lib.games.values())
        if self.page=="Emulation":
            self.heading("Emulation archive","Import Wii, Android, iOS and other packages now. Emulators are not installed or bundled.")
            Pill(self.body,"Scan archive folder",self.import_archive_folder,180,True,BG).pack(anchor="w",pady=8)
            games=[g for g in games if g.platform in FORMATS.values()]
        elif self.page=="Home":
            self.heading(f"{len(games)} games in your orbit",f"{sum(g.installed for g in games)} local records  •  {sum(g.favorite for g in games)} favorites")
            self.heading("Recently played & collected")
            games.sort(key=lambda g:(-g.played,g.title.casefold()))
        else:
            filters=tk.Frame(self.body,bg=BG);filters.pack(fill="x",pady=7)
            for name in ("All","Installed","Owned / remote","Favorites"):
                Pill(filters,name,lambda n=name:self.set_filter(n),136,self.filter==name,BG).pack(side="left",padx=(0,8))
            if self.filter=="Installed":games=[g for g in games if g.installed]
            if self.filter=="Owned / remote":games=[g for g in games if not g.installed]
            if self.filter=="Favorites":games=[g for g in games if g.favorite]
            games.sort(key=lambda g:g.title.casefold())
        q=self.query.get().strip().casefold()
        if q:games=[g for g in games if q in (g.title+" "+g.source+" "+g.platform).casefold()]
        if not games:
            self.heading("The orbit is clear","Import your games or scan a connected local launcher from Accounts.")
            Pill(self.body,"Find my games",lambda:self.navigate("Accounts"),165,True,BG).pack(anchor="w",pady=12)
            return
        if self.detail_id and self.detail_id in self.lib.games:self.details(self.lib.games[self.detail_id])
        grid=tk.Frame(self.body,bg=BG);grid.pack(fill="x",pady=8)
        for col in range(2):grid.grid_columnconfigure(col,weight=1,uniform="g")
        for i,g in enumerate(games):
            tile=tk.Frame(grid,bg=PANEL,padx=12,pady=10);tile.grid(row=i//2,column=i%2,sticky="nsew",padx=(0,10),pady=(0,10))
            art=tk.Canvas(tile,height=75,bg=PANEL,highlightthickness=0,cursor="hand2",takefocus=1);art.pack(fill="x")
            def draw(e=None,c=art,game=g):
                w=c.winfo_width();c.delete("all");roundrect(c,1,1,w-1,73,12,fill=CARD,outline="#384460")
                c.create_oval(w-90,-19,w-12,59,outline=ACC,width=2);c.create_arc(w-114,10,w+6,48,start=170,extent=200,outline=CYAN,style="arc")
                c.create_text(14,20,text=game.source.upper(),fill=CYAN,font=(FONT,8,"bold"),anchor="w")
                c.create_text(14,48,text=game.title[:32]+("…" if len(game.title)>32 else ""),fill=TEXT,font=(FONT,12,"bold"),anchor="w")
            art.bind("<Configure>",draw);art.bind("<Button-1>",lambda e,gid=g.id:self.select(gid));art.bind("<Return>",lambda e,gid=g.id:self.select(gid))
            label(tile,g.platform+"  •  "+("Local record" if g.installed else "Not installed"),9,MUTED).pack(anchor="w",pady=6)
            Pill(tile,"Open details",lambda gid=g.id:self.select(gid),125).pack(anchor="w")
    def select(self,gid):
        self.detail_id=gid;self.render();self.canvas.yview_moveto(0)
    def set_filter(self,f):self.filter=f;self.render()
    def toggle_motion(self):self.reduce=not self.reduce;self.paint_hero();self.render()
    def details(self,g):
        f=tk.Frame(self.body,bg=PANEL,padx=14,pady=14);f.pack(fill="x",pady=8)
        label(f,g.title,19).pack(anchor="w")
        label(f,g.source+"  /  "+g.platform,10,CYAN).pack(anchor="w",pady=4)
        label(f,g.path or "No local path",9,MUTED,wraplength=620,justify="left").pack(anchor="w")
        row=tk.Frame(f,bg=PANEL);row.pack(fill="x",pady=8)
        if g.launch_kind:Pill(row,"Play" if g.installed else "Open in Steam",lambda:self.play(g),138,True).pack(side="left",padx=(0,8))
        else:label(row,"Runtime unavailable",10,MUTED).pack(side="left",padx=(0,8))
        Pill(row,"Unfavorite" if g.favorite else "Favorite",lambda:self.favorite(g),115).pack(side="left",padx=(0,8))
        Pill(row,"Remove",lambda:self.remove(g),90).pack(side="left")
    def favorite(self,g):g.favorite=not g.favorite;self.lib.save();self.render()
    def remove(self,g):
        if messagebox.askyesno("Remove record",f"Remove {g.title} from Moros? Game files will not be deleted."):
            self.lib.remove(g.id);self.detail_id=None;self.render()
    def play(self,g):
        try:
            p=launch(g);self.jobs.append((g.title,p));g.played=time.time();self.lib.save();self.notice("Launch requested: "+g.title);self.render()
        except (OSError,RuntimeError) as e:messagebox.showerror("Launch unavailable",str(e))
    def accounts(self):
        self.heading("Source docking","Steam owned-game sync and local Steam/Heroic discovery. Steam API keys are never stored; other services use local imports.")
        for source in SOURCES[:-1]:
            f=tk.Frame(self.body,bg=PANEL,padx=15,pady=12);f.pack(fill="x",pady=5)
            label(f,source,15).pack(anchor="w")
            n=sum(g.source==source for g in self.lib.games.values())
            label(f,f"{n} library records  •  "+("Local import supported" if source in ("Steam","Heroic") else "Manual import only"),10,MUTED).pack(anchor="w",pady=5)
            row=tk.Frame(f,bg=PANEL);row.pack(anchor="w")
            if source in ("Steam","Heroic"):
                Pill(row,"Scan local data",lambda s=source:self.scan(s),146,True).pack(side="left",padx=(0,8))
                Pill(row,"Choose folder",lambda s=source:self.scan(s,True),140).pack(side="left",padx=(0,8))
                if source=="Steam":Pill(row,"Syncing…" if self.syncing else "Sync owned games",self.sync_steam,166).pack(side="left")
            else:Pill(row,"Import files",lambda s=source:self.import_files(s),140).pack(side="left")
def main():
    data=Path(os.environ.get("XDG_DATA_HOME",Path.home()/".local/share"))/"moros"/"library.json"
    root=tk.Tk()
    try:lib=Library(data)
    except (OSError,ValueError,TypeError,KeyError) as e:
        messagebox.showerror("Library could not be read",str(e));root.destroy();return
    Moros(root,lib);root.mainloop()
if __name__=="__main__":main()
