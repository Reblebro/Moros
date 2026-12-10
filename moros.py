"""Moros desktop preview. Native Voramnia frontend will replace this host adapter."""
import tkinter as tk
from tkinter import filedialog, messagebox, simpledialog
from pathlib import Path
import math, random, time, os, threading, queue, hashlib
from tkinter import ttk, font as tkfont
from moros_accounts import fetch_steam_catalog
from moros_core import Library, SOURCES, FORMATS, VERSION, source_roots, launch, discover_games, archive_games, DEFAULT_PREFERENCES, grid_columns
from moros_art import cover_photo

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
        self.root=root; self.lib=library; self.page="Home";self.filter="All";self.detail_id=None;self.jobs=[];self.reduce=library.preferences["reduce_motion"];self.page_index=0;self.page_size=library.preferences["page_size"];self.source_filter=tk.StringVar(value="All sources");self.syncing=False;self.sync_results=queue.Queue();self.scan_results=queue.Queue();self.scanning=False;self.search_timer=None;self.resize_timer=None;self.rendered_columns=0
        root.title("Moros • Omnivareth");root.geometry("1120x740");root.minsize(800,570);root.configure(bg=BG)
        style=ttk.Style(root)
        if "clam" in style.theme_names():style.theme_use("clam")
        style.configure("Moros.TCombobox",fieldbackground=CARD,background=PANEL,foreground=TEXT,arrowcolor=CYAN,bordercolor=CARD)
        style.map("Moros.TCombobox",fieldbackground=[("readonly",CARD)],foreground=[("readonly",TEXT)])
        root.option_add("*TCombobox*Listbox.background",CARD)
        root.option_add("*TCombobox*Listbox.foreground",TEXT)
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
        self.query.trace_add("write",lambda *_:self.search_changed())
        root.bind("<Control-f>",lambda e:self.entry.focus_set())
        Pill(bar,"Import files",self.import_files,132,True,BG).grid(row=0,column=1)
        self.canvas=tk.Canvas(main,bg=BG,highlightthickness=0); self.canvas.grid(row=2,column=0,sticky="nsew",padx=(24,6))
        self.scroll=tk.Scrollbar(main,orient="vertical",command=self.canvas.yview);self.scroll.grid(row=2,column=1,sticky="ns")
        self.canvas.configure(yscrollcommand=self.scroll.set)
        self.body=tk.Frame(self.canvas,bg=BG);self.window=self.canvas.create_window((0,0),window=self.body,anchor="nw")
        self.body.bind("<Configure>",lambda e:self.canvas.configure(scrollregion=self.canvas.bbox("all")))
        self.canvas.bind("<Configure>",self.resize_canvas)
        root.bind("<Button-4>",lambda e:self.canvas.yview_scroll(-3,"units"));root.bind("<Button-5>",lambda e:self.canvas.yview_scroll(3,"units"))
        self.status=tk.StringVar(value="Ready • Your library stays on this device.")
        label(main,"",9,MUTED,textvariable=self.status,anchor="w").grid(row=3,column=0,sticky="ew",padx=24,pady=8)
        self.tick=0;self.render();self.animate();self.root.after(150,self.poll_sync);self.root.after(150,self.poll_scan)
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
        if not self.reduce and self.root.state()=="normal":self.paint_hero()
        self.root.after(180,self.animate)
    def navigate(self,page):
        self.page=page;self.filter="All";self.page_index=0;self.source_filter.set("All sources");self.query.set("");self.detail_id=None
        if self.search_timer is not None:self.root.after_cancel(self.search_timer);self.search_timer=None
        self.canvas.yview_moveto(0);self.paint_hero();self.render()
    def resize_canvas(self,event):
        self.canvas.itemconfigure(self.window,width=event.width)
        if self.page not in ("Library","Home","Emulation"):return
        cols=grid_columns(event.width,self.lib.preferences["grid_columns"])
        if cols!=self.rendered_columns:
            if self.resize_timer is not None:self.root.after_cancel(self.resize_timer)
            self.resize_timer=self.root.after(120,self.render_resize)
    def render_resize(self):
        self.resize_timer=None
        if self.page in ("Library","Home","Emulation"):self.render()
    def set_preference(self,key,value):
        old=self.lib.preferences.copy()
        self.lib.preferences[key]=value
        try:self.lib.save()
        except OSError as e:
            self.lib.preferences=old
            messagebox.showerror("Preferences could not be saved",str(e));return
        self.apply_preferences()
    def apply_preferences(self):
        self.reduce=self.lib.preferences["reduce_motion"]
        self.page_size=self.lib.preferences["page_size"]
        self.page_index=0
        self.paint_hero();self.render()
    def reset_appearance(self):
        old=self.lib.preferences.copy()
        self.lib.preferences=dict(DEFAULT_PREFERENCES)
        try:self.lib.save()
        except OSError as e:
            self.lib.preferences=old
            messagebox.showerror("Preferences could not be saved",str(e));return
        self.apply_preferences()
    def preference_row(self,title,key,choices):
        label(self.body,title,11,MUTED).pack(anchor="w",pady=(12,4))
        row=tk.Frame(self.body,bg=BG);row.pack(anchor="w",fill="x")
        for text,value in choices:
            Pill(row,text,lambda k=key,v=value:self.set_preference(k,v),98,self.lib.preferences[key]==value,BG).pack(side="left",padx=(0,6))
    def search_changed(self):
        self.page_index=0
        if self.search_timer is not None:self.root.after_cancel(self.search_timer)
        if self.page in ("Library","Home","Emulation"):self.search_timer=self.root.after(100,self.run_search)
    def run_search(self):
        self.search_timer=None
        if self.page in ("Library","Home","Emulation"):self.render()
    def change_page(self,delta):
        self.page_index=max(0,self.page_index+delta);self.render();self.canvas.yview_moveto(0)
    def import_catalog(self,source):
        path=filedialog.askopenfilename(title="Import owned-game CSV (title,id)",filetypes=[("CSV catalog","*.csv")])
        if not path:return
        try:
            n=self.lib.import_catalog_csv(path,source)
            self.notice(f"{source}: {n} catalog records imported (not account authentication).")
            self.render()
        except (OSError,ValueError) as e:messagebox.showerror("Catalog import failed",str(e))
    def refresh_presence(self):
        n=self.lib.refresh_presence()
        self.notice(f"{n} unavailable local paths marked not installed.")
        self.render()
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
        if self.scanning:return
        folder=filedialog.askdirectory(title="Choose a folder containing console or mobile packages")
        if folder:self.start_scan("Archive",lambda:archive_games(folder))
    def start_scan(self,source,work):
        if self.scanning:return
        self.scanning=True
        self.notice(source+": scanning local files…")
        def worker():
            try:self.scan_results.put((source,True,work()))
            except (OSError,ValueError,RuntimeError) as e:self.scan_results.put((source,False,str(e)))
            except Exception:self.scan_results.put((source,False,"Discovery failed."))
        threading.Thread(target=worker,daemon=True).start()
    def poll_scan(self):
        try:source,ok,result=self.scan_results.get_nowait()
        except queue.Empty:pass
        else:
            self.scanning=False
            if ok:
                try:
                    for game in result:self.lib.upsert(game)
                    self.lib.save()
                    self.notice(f"{source}: {len(result)} local records discovered.")
                    self.render()
                except (OSError,ValueError) as e:messagebox.showerror("Save failed",str(e))
            else:
                self.notice(source+": scan failed.")
                messagebox.showerror("Scan failed",result)
        self.root.after(150,self.poll_scan)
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
        if self.scanning:return
        roots=source_roots(source)
        if custom:
            folder=filedialog.askdirectory(title=f"Choose {source} data folder")
            if not folder:return
            roots=[Path(folder)]
        self.start_scan(source,lambda:discover_games(source,roots))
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
            self.heading("Appearance","Changes apply immediately and are saved on this device.")
            self.preference_row("Game artwork height (pixels)","card_height",[("88 compact",88),("116 default",116),("172 large",172),("220 XL",220)])
            self.preference_row("Grid columns (limited by available width)","grid_columns",[("Auto",0),("1",1),("2",2),("3",3),("4",4)])
            self.preference_row("Games per page","page_size",[("12",12),("24",24),("48",48)])
            self.preference_row("Cached cover artwork","cover_art",[("Show",True),("Space art",False)])
            self.preference_row("Quick actions on cards","quick_actions",[("Show",True),("Hide",False)])
            self.preference_row("Ambient animation","reduce_motion",[("On",False),("Off",True)])
            Pill(self.body,"Reset appearance",self.reset_appearance,168,False,BG).pack(anchor="w",pady=14)
            self.heading("Storage",str(self.lib.path))
            Pill(self.body,"Check local paths",self.refresh_presence,172,False,BG).pack(anchor="w")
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
            sourcebar=tk.Frame(self.body,bg=BG);sourcebar.pack(fill="x",pady=4)
            label(sourcebar,"Source",10,MUTED).pack(side="left",padx=(0,10))
            choices=ttk.Combobox(sourcebar,textvariable=self.source_filter,values=("All sources",)+SOURCES,state="readonly",width=20,style="Moros.TCombobox")
            choices.pack(side="left");choices.bind("<<ComboboxSelected>>",lambda e:self.search_changed())
            if self.source_filter.get()!="All sources":games=[g for g in games if g.source==self.source_filter.get()]
            for name in ("All","Installed","Remote","Favorites"):
                Pill(filters,name,lambda n=name:self.set_filter(n),116,self.filter==name,BG).pack(side="left",padx=(0,8))
            if self.filter=="Installed":games=[g for g in games if g.installed]
            if self.filter=="Remote":games=[g for g in games if not g.installed]
            if self.filter=="Favorites":games=[g for g in games if g.favorite]
            games.sort(key=lambda g:g.title.casefold())
        q=self.query.get().strip().casefold()
        if q:games=[g for g in games if q in (g.title+" "+g.custom_title+" "+g.source+" "+g.platform).casefold()]
        if not games:
            self.heading("The orbit is clear","Import your games or scan a connected local launcher from Accounts.")
            Pill(self.body,"Find my games",lambda:self.navigate("Accounts"),165,True,BG).pack(anchor="w",pady=12)
            return
        if self.detail_id and self.detail_id in self.lib.games:self.details(self.lib.games[self.detail_id])
        total=len(games)
        pages=max(1,(total+self.page_size-1)//self.page_size)
        self.page_index=min(self.page_index,pages-1)
        start=self.page_index*self.page_size
        games=games[start:start+self.page_size]
        pager=tk.Frame(self.body,bg=BG);pager.pack(fill="x",pady=8)
        label(pager,f"{start+1}–{start+len(games)} of {total}  •  Page {self.page_index+1}/{pages}",10,MUTED).pack(side="left")
        if self.page_index+1<pages:Pill(pager,"Next",lambda:self.change_page(1),84,False,BG).pack(side="right",padx=3)
        if self.page_index>0:Pill(pager,"Previous",lambda:self.change_page(-1),100,False,BG).pack(side="right",padx=3)
        grid=tk.Frame(self.body,bg=BG);grid.pack(fill="x",pady=8)
        cols=grid_columns(self.canvas.winfo_width(),self.lib.preferences["grid_columns"])
        self.rendered_columns=cols
        height=self.lib.preferences["card_height"]
        for col in range(cols):grid.grid_columnconfigure(col,weight=1,uniform="g")
        for i,g in enumerate(games):
            tile=tk.Frame(grid,bg=PANEL,padx=10,pady=8);tile.grid(row=i//cols,column=i%cols,sticky="nsew",padx=(0,10),pady=(0,10))
            art=tk.Canvas(tile,height=height,bg=PANEL,highlightthickness=0,cursor="hand2",takefocus=1);art.pack(fill="x")
            def draw(e=None,c=art,game=g,h=height):
                w=c.winfo_width();c.delete("all")
                seed=int(hashlib.sha256(game.id.encode()).hexdigest()[:8],16)
                rng=random.Random(seed)
                palettes=[("#161a36","#49417c","#a9a1ff"),("#102b37","#26566b","#80d9e9"),("#28182c","#6b365a","#e6acd1"),("#162c2c","#355f50","#9de1b4")]
                dark,mid,light=palettes[seed%len(palettes)]
                roundrect(c,1,1,max(2,w-1),h-1,14,fill=dark,outline=mid)
                for _ in range(26):
                    x=rng.randrange(max(1,w));y=rng.randrange(6,h-6)
                    c.create_oval(x,y,x+1,y+1,fill=light,outline="")
                cx=w-64;cy=(h-42)//2;r=min(33+seed%12,max(12,(h-42)//2))
                c.create_oval(cx-r,cy-r,cx+r,cy+r,fill=mid,outline=light,width=1)
                c.create_arc(cx-r-17,cy-14,cx+r+17,cy+14,start=170,extent=200,outline=light,style="arc",width=2)
                c.photo=cover_photo(game,max(1,w-8),max(16,h-46)) if self.lib.preferences["cover_art"] else None
                if c.photo:c.create_image(4,3,image=c.photo,anchor="nw")
                else:c.create_text(14,18,text=game.source.upper(),fill=light,font=(FONT,8,"bold"),anchor="w")
                title=game.custom_title or game.title
                c.create_rectangle(3,h-43,max(3,w-3),h-4,fill=dark,outline="")
                font=tkfont.Font(root=self.root,family=FONT,size=12,weight="bold")
                available=max(1,w-28)
                display=title
                while display and font.measure(display+("…" if display!=title else ""))>available:display=display[:-1]
                if display!=title:display+="…"
                c.create_text(14,h-25,text=display,fill=TEXT,font=(FONT,12,"bold"),anchor="w")
            art.bind("<Configure>",draw);art.bind("<Button-1>",lambda e,gid=g.id:self.select(gid));art.bind("<Return>",lambda e,gid=g.id:self.select(gid))
            label(tile,g.source+"  /  "+g.platform+"  •  "+("Local record" if g.installed else "Not installed"),9,MUTED).pack(anchor="w",pady=6)
            if self.lib.preferences["quick_actions"]:
                actions=tk.Frame(tile,bg=PANEL);actions.pack(fill="x")
                if g.launch_kind and g.installed:Pill(actions,"Play",lambda game=g:self.play(game),74,True).pack(side="left",padx=(0,5))
                Pill(actions,"Details",lambda gid=g.id:self.select(gid),82).pack(side="left",padx=(0,5))
                Pill(actions,"★" if g.favorite else "☆",lambda game=g:self.favorite(game),42).pack(side="right")
    def select(self,gid):
        self.detail_id=gid;self.render();self.canvas.yview_moveto(0)
    def set_filter(self,f):self.filter=f;self.page_index=0;self.render()
    def toggle_motion(self):
        self.set_preference("reduce_motion",not self.reduce)
    def details(self,g):
        f=tk.Frame(self.body,bg=PANEL,padx=14,pady=14);f.pack(fill="x",pady=8)
        label(f,g.custom_title or g.title,19).pack(anchor="w")
        label(f,g.source+"  /  "+g.platform,10,CYAN).pack(anchor="w",pady=4)
        label(f,g.path or "No local path",9,MUTED,wraplength=620,justify="left").pack(anchor="w")
        row=tk.Frame(f,bg=PANEL);row.pack(fill="x",pady=8)
        if g.launch_kind:Pill(row,"Play" if g.installed else "Open launcher",lambda:self.play(g),138,True).pack(side="left",padx=(0,8))
        else:label(row,"Runtime unavailable",10,MUTED).pack(side="left",padx=(0,8))
        Pill(row,"Unfavorite" if g.favorite else "Favorite",lambda:self.favorite(g),115).pack(side="left",padx=(0,8))
        Pill(row,"Rename",lambda:self.rename(g),90).pack(side="left",padx=(0,8))
        Pill(row,"Remove",lambda:self.remove(g),90).pack(side="left")
    def rename(self,g):
        title=simpledialog.askstring("Display title","Custom title (blank restores original):",initialvalue=g.custom_title or g.title,parent=self.root)
        if title is not None:g.custom_title=title.strip()[:512];self.lib.save();self.render()
    def favorite(self,g):g.favorite=not g.favorite;self.lib.save();self.render()
    def remove(self,g):
        if messagebox.askyesno("Remove record",f"Remove {g.title} from Moros? Game files will not be deleted."):
            self.lib.remove(g.id);self.detail_id=None;self.render()
    def play(self,g):
        try:
            p=launch(g);self.jobs.append((g.title,p));g.played=time.time();self.lib.save();self.notice("Launch requested: "+g.title);self.render()
        except (OSError,RuntimeError) as e:messagebox.showerror("Launch unavailable",str(e))
    def accounts(self):
        self.heading("Source docking","Steam catalog sync; Steam, Heroic and GOG local discovery; Rockstar offline catalog import. No stored account credentials.")
        for source in SOURCES[:-1]:
            f=tk.Frame(self.body,bg=PANEL,padx=15,pady=12);f.pack(fill="x",pady=5)
            label(f,source,15).pack(anchor="w")
            n=sum(g.source==source for g in self.lib.games.values())
            label(f,f"{n} library records  •  "+("Local discovery supported" if source in ("Steam","Heroic","GOG Galaxy") else "Offline import only"),10,MUTED).pack(anchor="w",pady=5)
            row=tk.Frame(f,bg=PANEL);row.pack(anchor="w")
            if source in ("Steam","Heroic"):
                Pill(row,"Scan local data",lambda s=source:self.scan(s),146,True).pack(side="left",padx=(0,8))
                Pill(row,"Choose folder",lambda s=source:self.scan(s,True),140).pack(side="left",padx=(0,8))
                if source=="Steam":Pill(row,"Syncing…" if self.syncing else "Sync owned games",self.sync_steam,166).pack(side="left")
            else:
                Pill(row,"Import files",lambda s=source:self.import_files(s),120).pack(side="left",padx=(0,6))
                if source=="GOG Galaxy":Pill(row,"Scan GOG folder",lambda:self.scan("GOG Galaxy",True),142).pack(side="left",padx=(0,6))
                Pill(row,"Import catalog CSV",lambda s=source:self.import_catalog(s),166).pack(side="left")
def main():
    data=Path(os.environ.get("XDG_DATA_HOME",Path.home()/".local/share"))/"moros"/"library.json"
    root=tk.Tk()
    try:lib=Library(data)
    except (OSError,ValueError,TypeError,KeyError) as e:
        messagebox.showerror("Library could not be read",str(e));root.destroy();return
    Moros(root,lib);root.mainloop()
if __name__=="__main__":main()
