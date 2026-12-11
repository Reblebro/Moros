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
    a=p.parse_args()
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
        with (out/"qemu.stderr").open("wb") as err, subprocess.Popen(cmd,stdout=subprocess.DEVNULL,stderr=err) as vm:
            q=None
            try:
                deadline=time.monotonic()+110
                q=gate.QMP(sock,vm,deadline)
                gate.wait(vm,log,deadline,lambda s:all("VORAMNIA: "+m in s for m in ("PAGING OWNED","DESKTOP READY","TIMER IRQ VERIFIED","HARDWARE PREVIEW STORAGE DISABLED")))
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
                for i,(key,opened,view,length,density,name) in enumerate(sequence,1):
                    q.key(key)
                    data=gate.wait(vm,log,deadline,lambda s:s.count("VORAMNIA: INPUT APPLIED")>=baseline+i)
                    actual=tuple(gate.last_value(data,k) for k in ("MOROS OPEN","MOROS VIEW","MOROS QUERY LENGTH","MOROS DENSITY"))
                    if actual!=(opened,view,length,density):
                        raise RuntimeError(f"{key}: wrong native Moros state: {actual}")
                    if not gate.last_value(data,"REDRAW PIXELS"):raise RuntimeError("Missing real guest redraw")
                    if tuple(gate.last_value(data,k) for k in ("ICON X","ICON Y"))!=(24,56):
                        raise RuntimeError("Moros input changed desktop placement")
                    frame=shot(name)
                    receipts.append({"key":key,"state":actual,"changed_pixels":gate.visual_change(prior,frame)})
                    prior=frame
                if gate.pixels(prior)!=gate.pixels(desktop):raise RuntimeError("Closing Moros did not restore original desktop")
                q.call("quit");vm.wait(timeout=10)
                if vm.returncode!=0:raise RuntimeError("QEMU failed to exit cleanly")
                (out/"receipt.json").write_text(json.dumps({"status":"PASS","native_guest":True,"steps":receipts},indent=2))
                print("PASS: real Voramnia guest opened Moros, navigated views, searched, changed density and restored desktop.")
            finally:
                if q:q.close()
                if vm.poll() is None:
                    vm.terminate()
                    try:vm.wait(timeout=5)
                    except subprocess.TimeoutExpired:vm.kill();vm.wait()
if __name__=="__main__":main()
