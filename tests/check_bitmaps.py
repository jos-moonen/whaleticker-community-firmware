"""Compare firmware BMP decoder with independently decoded source assets and invalid fixtures."""
import argparse
from collections import Counter
import math
from pathlib import Path
import struct
import subprocess
import tempfile
from PIL import Image, ImageDraw

HERE = Path(__file__).parent
EXCLUDED = {"heart", "heart2", "logo", "nowifi"}
SIDE = 36
PIXELS = SIDE * SIDE
RECORD = 1 + PIXELS * 3

def word565(pixel):
    r,g,b=pixel[:3]
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3

def to_rgb(p):
    return round(((p >> 11)&31) * 255 / 31), round(((p >> 5)&63) * 255 / 63), round((p&31)*255/31)

def bitmap(w, h, top_down=False, dib=40, bitfields=True):
    size=w*2
    stride=(size+3) & ~3
    # Deliberately unequal channels with a strong direction on both axes.
    p=lambda x,y: ((x*13+y*3)&31, (y*3+x*2)&(63 if bitfields else 31), (x+7*y)&31)
    pixel=lambda rgb: rgb[0] << (11 if bitfields else 10) | (rgb[1]<<5) | rgb[2]
    values=[[pixel(p(x,y)) for x in range(w)] for y in range(h)]
    rows=b"".join(struct.pack("<"+"H"*w,*values[y]) + b"\xe7"*(stride-size)
                  for y in (range(h) if top_down else reversed(range(h))))
    meta=bytearray(dib)
    struct.pack_into("<IiiHHIIiiII",meta,0,dib,w,-h if top_down else h,1,16,3 if bitfields else 0,len(rows),0,0,0,0)
    if bitfields:
        masks=struct.pack("<III",0xf800,0x07e0,0x001f)
        if dib==40: meta.extend(masks)
        else: meta[40:52]=masks
    offset=14+len(meta)
    return struct.pack("<2sIHHI",b"BM",offset+len(rows),0,0,offset)+meta+rows

def patch(file,pos,fmt,value):
    raw=bytearray(file)
    struct.pack_into(fmt,raw,pos,value)
    return bytes(raw)

def sample_indices(src,dst,rule):
    if rule=="floor": return [i*src//dst for i in range(dst)]
    if rule=="center": return [((2*i+1)*src)//(dst*2) for i in range(dst)]
    if rule=="ends": return [((2*i*(src-1)+(dst-1))//(2*(dst-1))) if dst>1 else 0 for i in range(dst)]
    raise ValueError(rule)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout",type=Path); parser.add_argument("compiler",type=Path)
    parser.add_argument("sheet",type=Path); args=parser.parse_args()
    data=args.checkout/"source/data"
    assets=sorted(f for f in data.glob("*.bmp") if f.stem not in EXCLUDED)
    if len(assets)!=151: raise ValueError(f"Expected 151 production assets, found {len(assets)}")
    extents=Counter()
    with tempfile.TemporaryDirectory(prefix="ticker-bmp-proof-") as tmp:
        tmp=Path(tmp); exe=tmp/"probe.exe"; output=tmp/"records.raw"
        subprocess.run([args.compiler,"c++","-std=c++14","-O1","-I",args.checkout/"source/src",
                        HERE/"bmp_probe.cpp","-o",exe],check=True)
        reference=bitmap(36,36)
        cases=[(str(p),0,True,p.stem) for p in assets]
        def add(name,data,ok,fail_at=0):
            p=tmp/(name+".bmp"); p.write_bytes(data); cases.append((str(p),fail_at,ok,name))
        for dib in (40,52,56,108,124):
            for top in (False,True): add("565_"+str(dib)+("_td" if top else "_bu"),bitmap(36,36,top,dib),True)
        add("555_td",bitmap(36,36,True,40,False),True)
        add("555_bu",bitmap(36,36,False,40,False),True)
        add("odd_padded",bitmap(35,36,True),True)
        add("scaled_tie_bottom_up",bitmap(48,48,False),True)
        add("scaled_tie_top_down",bitmap(48,48,True),True)
        add("one_pixel",bitmap(1,1),True)
        broken={
            "empty":b"", "short_header":reference[:13], "bad_signature":b"ZZ"+reference[2:],
            "size_mismatch":patch(reference,2,"<I",0), "unsupported_header":patch(reference,14,"<I",12),
            "zero_width":patch(reference,18,"<i",0), "negative_width":patch(reference,18,"<i",-36),
            "oversized_width":bitmap(65,36),"zero_height":patch(reference,22,"<i",0),
            "extreme_height":patch(reference,22,"<i",-2147483648),"oversized_height":bitmap(36,65),
            "too_many_planes":patch(reference,26,"<H",2),"wrong_bpp":patch(reference,28,"<H",24),
            "rle_compression":patch(reference,30,"<I",1),"missing_masks":patch(reference,54,"<I",0),
            "masks_overlap":patch(reference,58,"<I",0xf800),"offset_inside_masks":patch(reference,10,"<I",54),
            "huge_pixel_offset":patch(reference,10,"<I",0xfffffffc),
            "truncated_correct_size":patch(reference[:-3],2,"<I",len(reference)-3),
        }
        for name,raw in broken.items(): add(name,raw,False)
        add("io_header",reference,False,1)
        add("io_rows",reference,False,6)
        process=subprocess.run([exe,output],input="".join(f"{fail}|{file}\n" for file,fail,_,_ in cases),
                               encoding="utf-8",check=True)
        results=output.read_bytes()
        assert len(results)==len(cases)*RECORD
        allowed_rules={"floor","center","ends"}
        sample_icons={}
        for i,(path,_,expected,name) in enumerate(cases):
            buf=results[i*RECORD:(i+1)*RECORD]
            assert bool(buf[0])==expected,(name,buf[0])
            if not expected: continue
            mask=Image.frombytes("L",(SIDE,SIDE),bytes([255 if n else 0 for n in buf[1:PIXELS+1]]))
            left,top,right,bottom=mask.getbbox(); dw=right-left; dh=bottom-top
            assert mask.histogram()[255]==dw*dh, name+" leaves holes"
            assert abs((left+right)-36)<=1 and abs((top+bottom)-36)<=1,(name,"centering",mask.getbbox())
            img=Image.open(path)
            sw,sh=img.size
            assert abs(sw*dh-sh*dw)<=max(sw,sh), (name,"aspect",img.size,mask.getbbox())
            # Original 151 are scaled down to fit. A 36px-square source is always exactly 1:1.
            if min(sw,sh)>=36: assert max(dw,dh)==36,(name,"extent",dw,dh)
            if (sw,sh)==(36,36): assert (dw,dh)==(36,36),(name,"1:1")
            pixels=struct.unpack_from("<"+"H"*PIXELS,buf,1+PIXELS)
            actual=[pixels[y*SIDE+x] for y in range(top,bottom) for x in range(left,right)]
            src_rgb=img.convert("RGB")
            src_pixels=[word565(src_rgb.getpixel((x,y))) for y in range(sh) for x in range(sw)]
            if name.startswith("555_"):
                raw=Path(path).read_bytes()
                xx=struct.unpack_from("<I",raw,10)[0]
                td=name.endswith("_td")
                original=[struct.unpack_from("<H",raw,xx+2*((y if td else sh-1-y)*sw+x))[0] for y in range(sh) for x in range(sw)]
                src_pixels=[((v&0x7c00)<<1)|((v&0x03e0)<<1)|((v>>4)&32)|(v&31) for v in original]
            matches=set()
            for rule in allowed_rules:
                xs=sample_indices(sw,dw,rule); ys=sample_indices(sh,dh,rule)
                predicted=[src_pixels[y*sw+x] for y in ys for x in xs]
                if predicted==actual: matches.add(rule)
            assert matches,(name,"pixel match",allowed_rules)
            allowed_rules &= matches
            extents[dw,dh]+=1
            if name in ("ETH","SOL","DOGE","ADA","XRP","1INCH","BNB","LTC"):
                icon=Image.new("RGB",(SIDE,SIDE),(10,25,33))
                for y in range(top,bottom):
                    for x in range(left,right): icon.putpixel((x,y),to_rgb(pixels[y*SIDE+x]))
                sample_icons[name]=icon
        sheet=Image.new("RGB",(4*156,2*164),(10,25,33)); draw=ImageDraw.Draw(sheet)
        for i,name in enumerate(("ETH","SOL","DOGE","ADA","XRP","1INCH","BNB","LTC")):
            x=i%4*156; y=i//4*164
            large=sample_icons[name].resize((108,108), Image.Resampling.NEAREST)
            sheet.paste(large,(x+24,y+12)); draw.text((x+78,y+130),name,fill=(240,244,238),anchor="mt",font_size=18)
        sheet.save(args.sheet)
        print(f"PASS: {len(assets)} original bitmap icons matched independent reference pixel-for-pixel")
        print(f"PASS: {len(cases)-len(assets)-len(broken)-2} valid synthetic variants, {len(broken)+2} rejected corrupt/IO cases")
        print("Resampling:",sorted(allowed_rules),"; output extents:",dict(extents))

if __name__=="__main__": main()
