"""Run: python test_portal.py SOURCE_ROOT --compiler CXX [--zig] [--save-images DIR].

Needs a host C/C++ toolchain, Pillow and zxing-cpp. The data used to verify
screen text and authentication on this PC is synthetic.
"""
import argparse
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from PIL import Image, ImageChops
import zxingcpp


def draw_text(image, font_path, text, x, y):
    raw = font_path.read_bytes()
    count, _, _, _, ascent, descent = struct.unpack_from(">6i", raw)
    glyphs = {}
    bitmap = 24 + count * 28
    max_ascent = ascent
    for i in range(count):
        c, h, w, advance, dy, dx, _ = struct.unpack_from(">7i", raw, 24 + i*28)
        glyphs[c] = (h, w, advance, dy, dx, bitmap)
        bitmap += h*w
    for c in text:
        if c == " ":
            x += (ascent+descent)*2//7
            continue
        h, w, advance, dy, dx, offset = glyphs[ord(c)]
        x0, y0 = x + dx, y + max_ascent - dy
        assert x0 >= 0 and y0 >= 0 and x0 + w <= 240 and y0 + h <= 240
        if w and h:
            mask = Image.frombytes("L", (w, h), raw[offset:offset+h*w])
            image.paste(0, (x0, y0, x0+w, y0+h), mask)
        x += advance


def run_test(source, assets, compiler, zig, tmp, destination):
    src = source/"src"
    qr = assets/"lib"/"esp_gen_qr"/"src"
    texts = (src/"display.cpp").read_text(encoding="utf-8")
    (tmp/"screen_methods.inc").write_text(
        texts[texts.index("void Display::showAPQR("):texts.index("void Display::drawWhale()")],
        encoding="utf-8")
    wifi = (src/"wifi_utils.cpp").read_text(encoding="utf-8")
    (tmp/"wifi_utils.inc").write_text("\n".join(line for line in wifi.splitlines() if not line.startswith("#include")),encoding="utf-8")
    for include in ("display_qr.h", "portal_code.h", "pre.h"):
        shutil.copy2(src/include, tmp/include)
    shutil.copy2(Path(__file__).with_name("portal_pc.cpp"),tmp/"portal_pc.cpp")
    ccflags = ["-O1", "-I", str(tmp), "-I", str(qr)]
    xflags = ["-target","x86_64-windows-gnu"] if zig and os.name=="nt" else []
    # The upstream encoder must be compiled as C even though the app is C++.
    c_compiler = [compiler, "cc"] if zig else [compiler, "-x", "c"]
    subprocess.run(c_compiler+xflags+ccflags+["-std=c99","-c",str(qr/"qrcode.c"),"-o","encoder.o"],cwd=tmp,check=True)
    name = "test-portals.exe" if os.name=="nt" else "test-portals"
    cpp_compiler = [compiler, "c++"] if zig else [compiler]
    subprocess.run(cpp_compiler+xflags+ccflags+["-std=c++14","portal_pc.cpp","encoder.o","-o",name],cwd=tmp,check=True)
    subprocess.run([str(tmp/name)],cwd=tmp,check=True)

    # Exercise the actual manager guards before the portal goes live. The
    # remainder (serving requests) is represented by one observation flag.
    manager=(source/"lib"/"WiFiManager"/"WiFiManager.cpp").read_text(encoding="utf-8")
    a=manager.index("boolean  WiFiManager::startConfigPortal(")
    b=manager.index("// do AP callback",a)
    valid=manager.index("boolean WiFiManager::validApPassword()")
    validates_to=manager.index("\n}",valid)+2
    (tmp/"manager_paths.inc").write_text(manager[valid:validates_to]+"\n"+manager[a:b]+
                                        "networkPortal = true; return true; }",encoding="utf-8")
    shutil.copy2(Path(__file__).with_name("manager_pc.cpp"),tmp/"manager_pc.cpp")
    subprocess.run(cpp_compiler+xflags+ccflags+["-std=c++14","manager_pc.cpp","-o",name],
                   cwd=tmp,check=True)
    subprocess.run([str(tmp/name)],cwd=tmp,check=True)
    print("Portal rejects incomplete credentials, invalid WPA length and AP startup failure.")

    for name in ("connect","update","settings","widest"):
        rows = [entry.split("\t") for entry in (tmp/(name+".tsv")).read_text().splitlines()]
        qr_frame = Image.open(tmp/(name+".pgm")).copy()
        frame = qr_frame.copy()
        for x,y,font,text in rows:
            draw_text(frame,assets/"data"/(font+".vlw"),text,int(x),int(y))
        # Font ink may not intersect the code or its 4-module quiet zone.
        size = 185 if name=="connect" else 165
        left = (240-size)//2
        top = 54 if name=="connect" else 65 if name=="settings" else 75
        box = (left,top,left+size,top+size)
        assert not ImageChops.difference(frame.crop(box),qr_frame.crop(box)).getbbox(),name
        result=zxingcpp.read_barcode(frame)
        assert result is not None and result.valid,name
        if name=="connect":
            code=next(r[3][6:] for r in rows if r[3].startswith("Code: "))
            target="WIFI:T:WPA;S:WT-16777215;P:"+code+";;"
        else:
            target="http://255.255.255.255/" + ("" if name=="settings" else "update")
        assert result.text==target,name
        if destination:
            destination.mkdir(parents=True,exist_ok=True)
            frame.save(destination/(name+".png"))
        print(name+": decoded matching QR, text and borders within 240x240")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    parser.add_argument("--assets",type=Path,help="read-only vendor C encoder and VLW font input directory")
    parser.add_argument("--compiler",required=True)
    parser.add_argument("--zig",action="store_true")
    parser.add_argument("--save-images",type=Path)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        run_test(args.source.resolve(),(args.assets or args.source).resolve(),args.compiler,args.zig,Path(work),args.save_images)
