#!/usr/bin/env python3
"""Real QEMU guest witness against the staged Voramnia review image.
No host storage or device passthrough, no network, read-only boot image."""
import argparse
import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import time

def main():
    p=argparse.ArgumentParser()
    p.add_argument("checkout",type=Path)
    p.add_argument("--out",type=Path,required=True)
    p.add_argument("--prefs",choices=["write","restore"])
    p.add_argument("--state",type=Path)
    a=p.parse_args()
    if bool(a.prefs)!=bool(a.state):p.error("--prefs and --state must be paired")
    root=a.checkout.resolve()
    out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
    spec=importlib.util.spec_from_file_location("vora_gate",root/"tools/sovereignty_gate.py")
    gate=importlib.util.module_from_spec(spec);spec.loader.exec_module(gate)
    image=root/"build/voramnia.img"
    code=Path("/usr/share/OVMF/OVMF_CODE_4M.fd")
    vars_=Path("/usr/share/OVMF/OVMF_VARS_4M.fd")
    log=out/"serial.log";log.write_text("")
    with tempfile.TemporaryDirectory(prefix="moros-guest-") as td:
        td=Path(td);nvram=td/"vars.fd";shutil.copyfile(vars_,nvram)
        sock=td/"qmp.sock"
        cmd=["qemu-system-x86_64","-machine","q35","-accel","tcg","-cpu","max","-m","512","-smp","1","-display","none","-monitor","none","-nic","none","-no-reboot",
             "-qmp",f"unix:{sock},server=on,wait=off",
             "-drive",f"if=pflash,format=raw,readonly=on,file={code}",
             "-drive",f"if=pflash,format=raw,file={nvram}",
             "-drive",f"if=none,id=system,format=raw,readonly=on,file={image}",
             "-device","virtio-blk-pci,drive=system,disable-legacy=on,bootindex=1",
             "-serial",f"file:{log}"]
        if a.prefs:
            state=a.state.resolve()
            if a.prefs=="write":gate.state_image(state)
            if not state.is_file() or state.stat().st_size!=2048*512:raise RuntimeError("Invalid disposable state fixture")
            before=state.read_bytes()
            cmd.extend(["-drive",f"if=none,id=state,format=raw,cache=directsync,file={state}","-device","virtio-blk-pci,drive=state,disable-modern=on,vectors=0"])
        with (out/"qemu.stderr").open("wb") as err, subprocess.Popen(cmd,stdout=subprocess.DEVNULL,stderr=err) as vm:
            q=None
            try:
                deadline=time.monotonic()+110
                q=gate.QMP(sock,vm,deadline)
                gate.wait(vm,log,deadline,lambda s:all("VORAMNIA: "+m in s for m in ("PAGING OWNED","DESKTOP READY","TIMER IRQ VERIFIED","STATE DISK READY" if a.prefs else "HARDWARE PREVIEW STORAGE DISABLED")))
                def shot(name):
                    path=out/(name+".ppm")
                    q.call("screendump",filename=str(path));gate.pixels(path);return path
                desktop=shot("desktop")
                prior=desktop
                baseline=log.read_text(errors="replace").count("VORAMNIA: INPUT APPLIED")
                receipts=[]
                sequence=[
                    ("f8",1,0,0,0,"home"),
                    ("tab",1,1,0,0,"library"),
                    ("a",1,1,1,0,"search"),
                    ("backspace",1,1,0,0,"search-cleared"),
                    ("tab",1,2,0,0,"accounts"),
                    ("tab",1,3,0,0,"emulation"),
                    ("tab",1,4,0,0,"settings"),
                    ("ret",1,4,0,1,"compact"),
                    ("esc",0,4,0,1,"closed"),
                ]
                if a.prefs=="write":
                    sequence.insert(-1,("f2",1,4,0,1,"saved"))
                elif a.prefs=="restore":
                    sequence=[("f8",1,0,0,1,"home"),("tab",1,1,0,1,"library"),("tab",1,2,0,1,"accounts"),("tab",1,3,0,1,"emulation"),("tab",1,4,0,1,"settings"),("esc",0,4,0,1,"closed")]
                for i,(key,opened,view,length,density,name) in enumerate(sequence,1):
                    q.key(key)
                    data=gate.wait(vm,log,deadline,lambda s:s.count("VORAMNIA: INPUT APPLIED")>=baseline+i)
                    actual=tuple(gate.last_value(data,k) for k in ("MOROS OPEN","MOROS VIEW","MOROS QUERY LENGTH","MOROS DENSITY"))
                    if actual!=(opened,view,length,density):
                        raise RuntimeError(f"{key}: wrong native Moros state: {actual}")
                    if a.prefs=="restore" or (a.prefs=="write" and name=="saved"):
                        if (gate.last_value(data,"MOROS PREF STATUS"),gate.last_value(data,"MOROS PREF GENERATION"))!=(3,1):
                            raise RuntimeError("Wrong preference persistence receipt")
                    if not gate.last_value(data,"REDRAW PIXELS"):raise RuntimeError("Missing real guest redraw")
                    if tuple(gate.last_value(data,k) for k in ("ICON X","ICON Y"))!=(24,56):
                        raise RuntimeError("Moros input changed desktop placement")
                    frame=shot(name)
                    receipts.append({"key":key,"state":actual,"changed_pixels":gate.visual_change(prior,frame)})
                    prior=frame
                if gate.pixels(prior)!=gate.pixels(desktop):raise RuntimeError("Closing Moros did not restore original desktop")
                q.call("quit");vm.wait(timeout=10)
                if vm.returncode!=0:raise RuntimeError("QEMU failed to exit cleanly")
                if a.prefs:
                    after=state.read_bytes()
                    if a.prefs=="restore" and after!=before:raise RuntimeError("Restore modified state")
                    if a.prefs=="write":
                        import struct,zlib
                        start=1032*512;block=after[start:start+512]
                        if after[:start]!=before[:start] or after[start+512:]!=before[start+512:]:raise RuntimeError("Preference save modified unrelated sectors")
                        if block[:8]!=b"MOROPF01" or struct.unpack_from("<Q",block,8)[0]!=1 or block[16:20]!=bytes([1,0,1,1]) or struct.unpack_from("<I",block,508)[0]!=zlib.crc32(block[:508]):raise RuntimeError("Invalid saved preferences")
                (out/"receipt.json").write_text(json.dumps({"status":"PASS","native_guest":True,"steps":receipts},indent=2))
                print("PASS: real Voramnia guest opened Moros, navigated views, searched, changed density and restored desktop.")
            finally:
                if q:q.close()
                if vm.poll() is None:
                    vm.terminate()
                    try:vm.wait(timeout=5)
                    except subprocess.TimeoutExpired:vm.kill();vm.wait()
if __name__=="__main__":main()
