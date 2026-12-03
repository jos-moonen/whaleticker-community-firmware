"""Compile and exercise the checkout's actual card paths on the host. No network or device."""
import argparse
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
COINS = [
    ("BTC", "Bitcoin", "€82.450,20", "+2,84%", 82450.20, 2.84, [0,.16,.03,.3,.22,.46,.31,.52,.45,.69,.49,.79,.64,1,.81,1]),
    ("CHILLGUY", "Just a chill guy", "€0,01842", "-4,16%", .01842, -4.16, [0,-.08,-.32,-.17,-.37,-.31,-.44,-.68,-.53,-.7,-.66,-.91,-.76,-1.06,-.81,-1]),
    ("GALA", "Gala", "€0,01284", "+1,67%", .01284, 1.67, [0,-.37,-.25,-.53,-.29,-.39,.06,-.04,.24,.14,.58,.48,.74,.57,.98,1]),
    ("ARB", "Arbitrum", "€0,4216", "-0,92%", .4216, -.92, [0,.25,.07,.37,.31,.02,-.16,-.1,-.38,-.16,-.35,-.66,-.49,-.8,-1.07,-1]),
]


def section(source, begin, end):
    a = source.index(begin)
    return source[a:source.index(end, a)]


def function(source, signature):
    a = source.index(signature)
    return source[a:source.index("\n}", a) + 2]


def prepare(src, stage):
    display = (src / "display.cpp").read_text(encoding="utf-8")
    utils = (src / "utils.cpp").read_text(encoding="utf-8")
    header = (src / "utils.h").read_text(encoding="utf-8")
    decl = section(header, "using gecko_t =", "uint32_t millis_test();")
    fmt = section(utils, "bool isCompactSmall(", "uint32_t millis_test()")
    (stage / "format.inc").write_text(decl + fmt, encoding="utf-8")
    # Keep the real scopes leading up to and including the entire SIMPLE path.
    # The unexercised legacy paint calls require hardware drivers: reaching the
    # boundary aborts the test, so it cannot hide an accidental branch change.
    parts = [section(display, "namespace {", "\nDisplay::Display()").split("uint16_t Display::",1)[0]]
    for signature, boundary in [
        ("void Display::renderTitle()", "    xTft.fillScreen(TFT_BLACK);"),
        ("void Display::renderCoin()", "    if (m_last_price_update >= xGecko.lastPriceFetch())"),
        ("bool Display::renderChart(", "    // clear chart area"),
        ("void Display::chartFailed()", "    if (xGecko.getLastHttpCode()"),
    ]:
        parts.append(section(display, signature, boundary) + "\nstd::abort();\n}")
    parts.extend([function(utils, "bool doInterval("), function(display, "void Display::nextCoinID()"),
                  function(display, "void Display::showMultipleCoins()")])
    (stage / "methods.inc").write_text("\n".join(parts), encoding="utf-8")
    fixture=[]
    for i, (_, _, _, _, price, pct, anchors) in enumerate(COINS):
        begin = price / (1 + pct / 100)
        values = []
        for j in range(24):
            ratio = j / 23 * (len(anchors)-1)
            lo = int(ratio)
            shape = anchors[lo] + (ratio-lo)*(anchors[min(lo+1,len(anchors)-1)]-anchors[lo])
            values.append(begin + abs(begin-price)*shape)
        fixture.append(f"xGecko.hours[{i}] = {{" + ",".join(repr(v) for v in values) + "};")
    fixture.append("""
        for (unsigned i=0; i<5; ++i) {
            frame(xSettings.symbol(i%4).c_str()); clockNow=100+i*10000; display.showMultipleCoins();
        }
        frame("early"); clockNow+=9999; display.showMultipleCoins();
        frame("retry"); clockNow++; xGecko.prefetchOk=false; display.showMultipleCoins();
        frame("retried"); clockNow++; xGecko.prefetchOk=true; display.showMultipleCoins();
        frame("gate"); xSettings.modeValue=Settings::Mode::ONE_COIN; if (rotatingPriceCard()) return 21;
        xSettings.modeValue=Settings::Mode::MULTIPLE_COINS; xSettings.styleValue=Settings::ChartStyle::OTHER;
        if (rotatingPriceCard()) return 22;
        xSettings.styleValue=Settings::ChartStyle::SIMPLE;
        if (!rotatingPriceCard()) return 23;

        auto newCoin = [&](const char* frameName, const char* sym, const char* label, const char* id) {
            frame(frameName);
            whaleui::header(xTft,sym,label,0,1,id,drawLocalCoinLogo);
        };
        const unsigned oldCount=SPIFFS.opencount;
        newCoin("local_eth","ETH","Ethereum","ethereum");
        newCoin("local_eth_lower","eth","Ethereum","ethereum");
        newCoin("local_sol","SOL","Solana","solana");
        newCoin("local_doge","DOGE","Dogecoin","dogecoin");
        if (SPIFFS.opencount!=oldCount+4 || xTft.getSwapBytes()) return 31;
        xTft.setSwapBytes(true);
        newCoin("local_sol_swapped","SOL","Solana","solana");
        if (!xTft.getSwapBytes()) return 32;
        xTft.setSwapBytes(false);
        const unsigned prior=SPIFFS.opencount;
        newCoin("other_eth","ETH","Other coin","test-different-ethereum");
        newCoin("other_btc","BTC","Other coin","test-different-bitcoin");
        newCoin("other_jos","JOS","Example coin","example-jos");
        newCoin("other_jos_again","JOS","Example coin","example-jos");
        newCoin("other_jos_second","JOS","Example coin","distinct-jos");
        newCoin("unicode","€","Example coin","sample-id");
        newCoin("no_id","!?","Empty","?!"); 
        newCoin("unsafe","../ETH","Example coin","ethereum");
        if (SPIFFS.opencount!=prior) return 33;
        SPIFFS.missing=true;
        newCoin("eth_missing","ETH","Ethereum","ethereum");
        SPIFFS.missing=false;
        SPIFFS.failAt=20;
        newCoin("eth_io_error","ETH","Ethereum","ethereum");
        SPIFFS.failAt=0;
        if (xTft.getSwapBytes()) return 34;
        frame("unknown"); whaleui::header(xTft,"OTHER","Other coin",0,1);
        frame("case"); whaleui::header(xTft,"btc","Bitcoin",0,4);
        frame("no_page"); whaleui::header(xTft,"BTC","Bitcoin",6,4);
        frame("last_page"); whaleui::header(xTft,"BTC","Bitcoin",9,10);
        frame("long_name"); whaleui::header(xTft,"LONG","A long currency name with an accented letter like café",0,4);
        frame("missing_price"); drawCardQuote(0,0,9,0,0);
        frame("nan_price"); drawCardQuote(NAN,0,9,0,0);
        frame("missing_change"); drawCardQuote(12345.67,0,NAN,0,0);
        frame("trailing"); xSettings.position=CurrencySymbolPosition::TRAILING;
        drawCardQuote(.4216,0,-.92,0,0);
        xSettings.position=CurrencySymbolPosition::LEADING;
        frame("secondary"); xSettings.secondCurrency="usd"; drawCardQuote(87.65,98.76,.05,0,0);
        xSettings.second=Settings::SecondCurrencyShow::MARKETCAP;
        frame("market_cap"); drawCardQuote(87.65,0,.05,98.76,0);
        xSettings.second=Settings::SecondCurrencyShow::VALUE;
        xSettings.secondCurrency="eur";
        frame("large"); drawCardQuote(1e22,0,-.01,0,0);
        frame("grouped_limit"); drawCardQuote(12345678901234.56,0,-.01,0,0);
        frame("tiny"); drawCardQuote(1e-18,0,0.,0,0);
        frame("oversize"); whaleui::price(xTft,"€123456789012345678901234567890123456789","",0,"","");
        std::vector<double>& hourly = xGecko.hours[display.m_current_coin_index];
        std::vector<double>& daily = xGecko.days[display.m_current_coin_index];
        for (unsigned i=0; i<48; ++i) { if (!i) hourly.clear(); hourly.push_back(1000+i); }
        for (unsigned i=0; i<60; ++i) daily.push_back(2000+i);
        using P=Settings::ChartPeriod;
        frame("p24"); display.renderChart(P::PERIOD_24_H);
        frame("p48"); display.renderChart(P::PERIOD_48_H);
        frame("p30"); display.renderChart(P::PERIOD_30_D);
        frame("p60"); display.renderChart(P::PERIOD_60_D);
        frame("short"); daily.resize(59); display.renderChart(P::PERIOD_60_D);
        frame("nan_chart"); hourly.assign(24,42.); hourly[10]=NAN; display.renderChart(P::PERIOD_24_H);
        frame("zero_chart"); hourly[10]=0; display.renderChart(P::PERIOD_24_H);
        frame("flat"); hourly[10]=42.; display.renderChart(P::PERIOD_24_H);
        frame("empty"); hourly.clear(); if (!display.renderChart(P::PERIOD_24_H)) display.chartFailed();
    """)
    (stage/"fixture.inc").write_text("\n".join(fixture),encoding="utf-8")


def rgb(value):
    return tuple(round(channel * 255 / maximum) for channel, maximum in
                 [(value >> 11, 31), ((value >> 5) & 63, 63), (value & 31, 31)])


class Font:
    def __init__(self, path):
        stream = path.read_bytes()
        n, _, _, _, self.ascent, descent = struct.unpack_from(">6i", stream)
        self.space = (self.ascent + descent) * 2 // 7
        self.glyph = {}
        pos = 24+n*28
        for i in range(n):
            code, h, w, advance, dy, dx, _ = struct.unpack_from(">7i",stream,24+i*28)
            bitmap = Image.frombytes("L",(w,h),stream[pos:pos+w*h]) if h*w else None
            self.glyph[chr(code)] = (advance,dx,dy,bitmap)
            pos += w*h

    def put(self, im, x, y, value, fg, bg):
        boxes = []
        for c in value:
            if c == " ":
                x += self.space
                continue
            if c not in self.glyph:
                # TFT_eSPI marks an unavailable glyph with a visible outline.
                ImageDraw.Draw(im).rectangle((x,y+1,x+self.space-1,y+self.ascent-1),outline=fg)
                x += self.space+1
                continue
            advance, dx, dy, mask = self.glyph[c]
            if x == 0:
                x -= dx
            if mask:
                box = (x+dx,y+self.ascent-dy,x+dx+mask.width,y+self.ascent-dy+mask.height)
                assert 0 <= box[0] < box[2] <= 240 and 0 <= box[1] < box[3] <= 240, (value, box)
                im.paste(fg,box,mask=mask)
                ink = mask.getbbox()
                if ink:
                    boxes.append((box[0]+ink[0],box[1]+ink[1],box[0]+ink[2],box[1]+ink[3]))
            x += advance
        if boxes:
            return (min(b[0] for b in boxes),min(b[1] for b in boxes),
                    max(b[2] for b in boxes),max(b[3] for b in boxes))


def render(rows, fonts):
    image = Image.new("RGB",(240,240))
    draw = ImageDraw.Draw(image)
    labels = []
    for row in rows:
        if row.startswith("text\t"):
            _,x,y,fg,bg,width,font,word = row.split("\t")
            x,y,width = int(x),int(y),int(width)
            assert 0 <= x and x+width <= 240 and y >= 0, (word,x,y,width)
            box=fonts[font].put(image,x,y,word,rgb(int(fg)),rgb(int(bg)))
            labels.append((word,x,y,width,font,box))
            continue
        name, *fields = row.split()
        *v,color = map(int,fields)
        kind = name
        if kind in ("rect","round"):
            x,y,w,h = v[:4]
            assert w > 0 and h > 0
            box = (x,y,x+w-1,y+h-1)
        elif kind == "circle":
            x,y,r = v
            box = (x-r,y-r,x+r,y+r)
        else:
            box = (min(v[::2]),min(v[1::2]),max(v[::2]),max(v[1::2]))
        assert 0 <= box[0] <= box[2] < 240 and 0 <= box[1] <= box[3] < 240, row
        fill = rgb(color)
        if kind == "rect": draw.rectangle(box,fill)
        elif kind == "round": draw.rounded_rectangle(box,v[4],fill)
        elif kind == "circle": draw.ellipse(box,fill)
        elif kind == "triangle": draw.polygon(v,fill)
        elif kind == "line": draw.line(v,fill)
        else: raise ValueError(row)
    return image,labels


def test_screens(frames, font_dir, output):
    fonts = {p.stem:Font(p) for p in font_dir.glob("*.vlw")}
    rendered = {name: render(rows,fonts) for name,rows in frames.items()}
    def words(key): return [r[0] for r in rendered[key][1]]
    def require(key,*expected):
        actual = words(key)
        for v in expected:
            assert v in actual, (key,v,actual)
    sheet=Image.new("RGB",(492,492),"#283b43")
    icons=set()
    dots=[]
    for i,(coin,name,amount,pct,*_) in enumerate(COINS):
        require(coin,coin,name,amount,pct,"24h change","24h ago","Now")
        pic=rendered[coin][0]
        for point in ((0, 0), (0, 60), (0, 145)):
            assert pic.getpixel(point) == (0, 0, 0), (coin, point, "price-card background")
        # Ignore hue when distinguishing icons: threshold against their disc background.
        badge=pic.crop((15,13,45,43)); disc=pic.getpixel((30,11))
        icons.add(tuple(badge.getpixel((x,y)) != disc for y in range(badge.height) for x in range(badge.width)))
        traces=[r for r in frames[coin] if r.startswith("round ") and 0 < int(r.split()[2]) < 40]
        assert len(traces)==4
        colors=[int(r.split()[-1]) for r in traces]
        inactive=max(set(colors),key=colors.count)
        dots.append([j for j,c in enumerate(colors) if c!=inactive])
        sheet.paste(pic,((i%2)*252,(i//2)*252))
    assert len(icons)==4 and dots==[[0],[1],[2],[3]], dots
    assert frames["BTC"]==frames["BTC#2"]
    assert not frames["early"] and not frames["retry"]
    require("retried","CHILLGUY","€0,01842")
    require("case","btc","Bitcoin")
    assert rendered["case"][0].crop((12,10,49,47)).tobytes()==rendered["BTC"][0].crop((12,10,49,47)).tobytes()
    assert rendered["unknown"][0].crop((12,10,49,47)).tobytes()!=rendered["BTC"][0].crop((12,10,49,47)).tobytes()
    assert not any(row.startswith("round ") for row in frames["no_page"])
    markers=[r for r in frames["last_page"] if r.startswith("round ")]
    assert len(markers)==10 and markers[-1].split()[-1] != markers[0].split()[-1]
    assert any(v.endswith("...") for v in words("long_name"))
    require("missing_price","No price");require("nan_price","No price")
    assert not any("%" in v for v in words("missing_price")+words("missing_change"))
    require("missing_change","€12.345,67"); require("trailing","0,4216€")
    require("secondary","€87,65","$98,76")
    require("market_cap","Market cap $98,76")
    for key in [c[0] for c in COINS]+["market_cap","secondary","large","grouped_limit","tiny","trailing"]:
        amount=next(r for r in rendered[key][1] if 52<=r[2]<80)
        chip=next(row.split() for row in frames[key] if row.startswith("round ") and int(row.split()[2])>52)
        assert amount[-1][3] <= int(chip[2]), (key,amount,chip)
    require("large","€1,0000e+22"); require("tiny","€1,0000e-18");require("oversize","--")
    require("grouped_limit","€1,2346e+13")
    for key,period,low,high in [("p24","24h ago","1.024","1.047"),("p48","48h ago","1.000","1.047"),
                               ("p30","30d ago","2.030","2.059"),("p60","60d ago","2.000","2.059")]:
        require(key,period,low,high,"Now")
    require("short","Too few price points")
    for key in ["empty","nan_chart","zero_chart"]:
        require(key,"Chart unavailable")
        assert not any(r.startswith("line ") for r in frames[key]),key
    segs=[list(map(int,r.split()[1:5])) for r in frames["flat"] if r.startswith("line ")]
    assert len(segs)>100 and all(y1==y2 for _,y1,_,y2 in segs), segs[:2]
    assert min(y for _,y,_,_ in segs)>142 and max(y for _,y,_,_ in segs)<207

    region=(12,10,49,47)
    def badge(k): return rendered[k][0].crop(region).tobytes()
    for a,b in (("local_eth","local_eth_lower"),("other_jos","other_jos_again"),
                ("local_sol","local_sol_swapped"),("eth_missing","eth_io_error")):
        assert badge(a)==badge(b), (a,b)
    for a,b in (("local_eth","other_eth"),("BTC","other_btc"),("other_jos","other_jos_second"),
                ("local_eth","eth_missing")):
        assert badge(a)!=badge(b), (a,b)
    for name,initials in (("other_eth","ET"),("other_btc","BT"),("other_jos","JO"),
                          ("unicode","SA"),("no_id","?"),("eth_missing","ET"),("eth_io_error","ET")):
        require(name,initials)
        monogram=next(r for r in rendered[name][1] if r[0]==initials)
        assert 12<=monogram[1]<=47 and monogram[1]+monogram[3]<=48, (name,monogram)
    # This proves the IO-error test exercised the late-error case after partial drawing.
    def rows_painted(key):
        return sum(1 for line in frames[key] if line.startswith("rect") and line.split()[3:5]==["1","1"])
    assert rows_painted("eth_io_error")>0 and rows_painted("eth_missing")==0
    assert rows_painted("local_eth")>=36*34 and rows_painted("local_sol")>=36*34
    headers=Image.new("RGB",(492,116),"#283b43")
    for i,name in enumerate(("local_eth","local_sol","local_doge","other_jos")):
        headers.paste(rendered[name][0].crop((0,0,240,52)),((i%2)*252,(i//2)*64))
    headers.save(output.with_name("coin-headers.png"),optimize=True)

    sheet.save(output,optimize=True)
    print(f"{len(frames)} exercised frames: four icons, 0-1-2-3-0 rotation, prices, all periods, "
          "flat/missing/invalid charts, long names and labels, tiny/huge amounts, second currency.")


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("checkout",type=Path);p.add_argument("zig",type=Path);p.add_argument("png",type=Path)
    args=p.parse_args()
    src=(args.checkout/"source/src").resolve(); data=src.parent/"data"
    with tempfile.TemporaryDirectory(prefix="ticker-card-host-") as tmp:
        stage=Path(tmp);prepare(src,stage)
        exe=stage/("render.exe" if os.name=="nt" else "render")
        subprocess.run([args.zig,"c++","-std=c++14","-O1","-I",stage,"-I",src,HERE/"card_host.cpp","-o",exe],check=True)
        text=subprocess.check_output([exe,data],encoding="utf-8")
        frames={}
        for row in text.splitlines():
            if row.startswith("frame "):
                name=row.split()[1]
                if name in frames: name+="#2"
                frames[name]=[]
            else: frames[name].append(row)
        test_screens(frames,data,args.png)
    print("Renderer SHA256",hashlib.sha256((src/"price_screen.h").read_bytes()).hexdigest())

if __name__=="__main__":
    main()
