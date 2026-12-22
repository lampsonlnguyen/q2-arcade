#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Make original illustrated Q2SPOT Cover Flow JPEGs."""
import argparse
import io
import pathlib
import re
import zipfile
from PIL import Image

SIZE = 128
ROOT = pathlib.Path(__file__).resolve().parents[1]

def uris():
    # The native browser table is the single source of game URIs.
    return re.findall(r'\{"([a-z0-9-]+)","[^"]+",ARCADE_[A-Z_]+\}', (ROOT / "src/browse.c").read_text())

# Covers that are not games: the Music in Games switch, the menu's last cover (no context).
EXTRA = {"music": ""}

def filename(uri):
    h = 2166136261
    for byte in (uri + "\t" + ("" if uri in EXTRA else "cover")).encode("utf-8"):
        h = ((h ^ byte) * 16777619) & 0xffffffff
    return f"{h:08x}.jpg"


# Dedicated original vector-style artwork, not captured gameplay.
from PIL import ImageDraw, ImageFont
import math
import hashlib
import shutil

COVERS = {
 "sudoku": ("#16364d","#6fe1df","SUDOKU"),
 "bricks": ("#291b48","#ffba59","BRICKS"),
 "solitaire": ("#124334","#f4d17c","SOLITAIRE"),
 "snake": ("#193b2a","#a6ed6c","SNAKE"),
 "pong": ("#202e55","#91dcff","PONG"),
 "tetris": ("#29214f","#b2a0ff","TETRIS"),
 "breakout": ("#50243a","#ffc973","BREAKOUT"),
 "asteroids": ("#0d1426","#c9d4e8","ASTEROIDS"),
 "minesweeper": ("#29374a","#f6da82","MINE|SWEEPER"),
 "pool": ("#164137","#a6e6b6","8-BALL|POOL"),
 "orbit": ("#251b4b","#bea5ff","ORBIT"),
 "diamond-says": ("#33234c","#ffa2d2","DIAMOND|SAYS"),
 "diamond-crush": ("#45204a","#f2b0ff","DIAMOND|BONDED"),
 "tempest": ("#162745","#73f4ea","TEMPEST"),
 "mahjong": ("#103b35","#f2d489","MAHJONG"),
 "burrow": ("#4a2d1b","#f3c98a","BURROW"),
 "music": ("#2a1b45","#ff9ad5","MUSIC IN|GAMES"),
}
FONT="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def label(d,x,y,s,size,color,maxwidth=320):
    f=ImageFont.truetype(FONT,size)
    while d.textlength(s,font=f)>maxwidth:
        size-=1
        f=ImageFont.truetype(FONT,size)
    d.text((x,y),s,font=f,fill=color,anchor="mm")

def ball(d,x,y,r,c,n=None):
    d.ellipse((x-r+4,y-r+7,x+r+4,y+r+7),fill="#101722")
    d.ellipse((x-r,y-r,x+r,y+r),fill=c)
    d.ellipse((x-r*.6,y-r*.6,x-r*.25,y-r*.25),fill="#ffffff")
    if n is not None:
        d.ellipse((x-17,y-17,x+17,y+17),fill="#ffffff")
        label(d,x,y,str(n),23,"#172033")

def gem(d,x,y,r,c):
    d.polygon([(x,y-r),(x+r,y),(x,y+r),(x-r,y)],fill=c,outline="#ffffff",width=2)
    d.line([(x-r,y),(x,y-10),(x+r,y)],fill="#ffffff",width=3)
    d.line([(x,y-r),(x,y-10),(x,y+r)],fill="#ffffff",width=2)

def tile(d,x,y,c):
    d.rounded_rectangle((x,y,x+32,y+32),radius=4,fill=c,outline="#ffffff",width=2)

def draw_cover(uri):
    bg,a,title=COVERS[uri]
    im=Image.new("RGB",(384,384),bg)
    d=ImageDraw.Draw(im)
    base=tuple(int(bg[i:i+2],16) for i in (1,3,5))
    for y in range(384):
        k=max(0,1-abs(y-160)/230)
        d.line((0,y,384,y),fill=tuple(int(c+25*k) for c in base))
    for x in range(-230,385,38):
        d.line((x,280,x+220,30),fill=tuple(c+8 for c in base),width=2)
    d.rounded_rectangle((10,10,373,373),radius=18,outline=a,width=3)
    d.rounded_rectangle((30,30,354,65),radius=8,fill=a)
    label(d,192,47,"Q2 ARCADE",21,"#172033")
    if uri=="sudoku":
        for y in range(4):
            for x in range(4):
                xx,yy=108+x*42,100+y*42
                d.rounded_rectangle((xx,yy,xx+39,yy+39),radius=3,fill=a if (x+y)%3==0 else "#eaf2e9")
                if (x+y*2)%3!=1: label(d,xx+20,yy+20,str((x+y*2)%9+1),26,"#173b4a")
        d.line((190,100,190,265),fill=bg,width=5)
        d.line((108,182,273,182),fill=bg,width=5)
    elif uri=="bricks":
        for r,c in [(83,a),(60,"#ee7a99"),(37,"#a1a1ff")]:
            for t in range(0,360,45):
                d.arc((192-r,182-r,192+r,182+r),t+5,t+37,fill=c,width=13)
        d.arc((92,82,292,282),24,94,fill="#fff5cd",width=11)
        ball(d,222,143,10,"#ffffff")
    elif uri=="solitaire":
        for x,y,s,c in [(94,124,"A","#d95867"),(155,98,"K","#202b42"),(216,124,"Q","#d95867")]:
            d.rounded_rectangle((x+5,y+7,x+80,y+119),radius=9,fill="#102a25")
            d.rounded_rectangle((x,y,x+75,y+112),radius=9,fill="#fff8e8")
            label(d,x+18,y+20,s,23,c)
            d.polygon([(x+37,y+35),(x+61,y+63),(x+37,y+91),(x+13,y+63)],fill=c)
    elif uri=="snake":
        pts=[(110,239),(110,145),(187,145),(187,220),(260,220),(260,122)]
        d.line(pts,fill="#31754d",width=35,joint="curve")
        d.line(pts,fill=a,width=25,joint="curve")
        d.rounded_rectangle((244,104,276,143),radius=9,fill="#c0f89b")
        for x in (251,269): d.ellipse((x-3,114,x+3,120),fill=bg)
        ball(d,155,242,12,"#f46667")
    elif uri=="pong":
        d.rounded_rectangle((75,103,309,260),radius=14,outline="#7baccd",width=3)
        for y in range(115,252,18): d.line((192,y,192,y+9),fill="#698db0",width=3)
        d.rounded_rectangle((92,126,106,187),radius=5,fill=a)
        d.rounded_rectangle((278,180,292,241),radius=5,fill="#ffb47e")
        d.line((137,145,225,194),fill="#6592b7",width=3)
        ball(d,225,194,13,"#ffffff")
    elif uri=="tetris":
        for x,y,c in [(0,3,"#60dbe7"),(1,3,"#60dbe7"),(2,3,"#60dbe7"),(3,3,"#60dbe7"),
                      (0,2,"#ffad63"),(0,1,"#ffad63"),(1,2,"#ffad63"),
                      (2,1,"#df90ff"),(2,2,"#df90ff"),(3,2,"#df90ff"),
                      (3,0,"#f7db75"),(4,0,"#f7db75"),(4,1,"#f7db75")]:
            tile(d,100+x*37,108+y*37,c)
    elif uri=="breakout":
        for y,c in enumerate(("#f97884","#ffad64","#ffda77","#88dba6")):
            for x in range(5):
                if (x,y) not in ((2,3),(3,2)):
                    d.rounded_rectangle((80+x*45,104+y*26,121+x*45,126+y*26),radius=4,fill=c)
        d.line((176,233,218,189),fill="#ffecbc",width=3)
        ball(d,218,189,11,"#ffffff")
        d.rounded_rectangle((140,249,245,261),radius=5,fill=a)
    elif uri=="asteroids":
        import random
        rnd=random.Random(1979)
        for _ in range(60):
            x,y=rnd.randrange(20,364),rnd.randrange(20,270)
            d.point((x,y),fill="#7f8fb0")
        def rock(cx,cy,r,seed):
            g=random.Random(seed)
            pts=[(cx+r*(0.72+0.42*g.random())*math.cos(math.tau*i/11),cy+r*(0.72+0.42*g.random())*math.sin(math.tau*i/11)) for i in range(11)]
            d.line(pts+[pts[0]],fill="#dfe7f5",width=4,joint="curve")
        rock(96,96,52,1);rock(300,82,34,2);rock(290,214,44,3);rock(118,226,24,4);rock(214,150,14,5)
        # the ship, firing up and right, with its flame
        sx,sy,ang=172,206,-0.9
        def p(dx,dy):
            return (sx+dx*math.cos(ang)-dy*math.sin(ang),sy+dx*math.sin(ang)+dy*math.cos(ang))
        d.line([p(26,0),p(-18,-15),p(-10,0),p(-18,15),p(26,0)],fill="#ffffff",width=5,joint="curve")
        d.line([p(-15,-7),p(-33,0),p(-15,7)],fill="#ffb347",width=4)
        for k in (1,2,3):
            q=p(26+k*22,0);d.ellipse((q[0]-3,q[1]-3,q[0]+3,q[1]+3),fill="#ffffff")
    elif uri=="burrow":
        # a mole in its tunnel, a seed ahead and a beetle round the corner
        path=[(24,206),(186,206),(186,112),(360,112)]
        side=[(186,206),(360,206)]
        for w,c in ((86,"#a8744a"),(76,"#1d110b")):
            for line in (path,side):d.line(line,fill=c,width=w,joint="curve")
            d.ellipse((186-w/2,206-w/2,186+w/2,206+w/2),fill=c)
        for x,y in ((186,160),(212,112),(262,206),(300,206)):
            d.ellipse((x-6,y-6,x+6,y+6),fill="#f3dfa6")
        for y0 in (-1,1):
            d.ellipse((96+30-12,206+y0*30-9,96+30+18,206+y0*30+9),fill="#f0a58c")
            d.ellipse((50,206+y0*24-7,74,206+y0*24+7),fill="#d98a74")
        d.ellipse((46,176,142,236),fill="#4c4a5e")
        d.ellipse((56,186,112,226),fill="#67647d")
        d.ellipse((112,187,156,225),fill="#5a576e")
        d.ellipse((146,196,166,216),fill="#ff9db0")
        for y0 in (-1,1):d.ellipse((132,206+y0*10-4,140,206+y0*10+4),fill="#0b0a10")
        d.ellipse((110,197,128,215),fill="#fff3b0")
        for i in (-1,0,1):
            for y0 in (-1,1):d.line([(304+i*14,112+y0*12),(304+i*22,112+y0*32)],fill="#8d7b66",width=4)
        d.ellipse((256,98,284,126),fill="#2a2422")
        d.ellipse((272,88,338,136),fill="#1f6b42")
        d.pieslice((272,88,338,134),180,360,fill="#2f9e62")
        d.pieslice((272,90,338,136),0,180,fill="#2f9e62")
        d.line((276,112,338,112),fill="#14452b",width=4)
        for y0 in (-1,1):
            d.line([(262,112+y0*8),(244,112+y0*5)],fill="#d8c7a8",width=5)
            d.ellipse((262,112+y0*7-3,268,112+y0*7+3),fill="#ffffff")
    elif uri=="music":
        # two beamed quavers over sound waves
        for r,c in ((40,"#7a5aa8"),(66,"#5f4589"),(92,"#4a366c")):
            d.arc((250-r,150-r,250+r,150+r),-50,50,fill=c,width=5)
        d.ellipse((118,186,164,220),fill="#ffffff")
        d.ellipse((196,170,242,204),fill="#ffffff")
        d.rectangle((156,96,166,204),fill="#ffffff")
        d.rectangle((234,80,244,188),fill="#ffffff")
        d.polygon([(156,96),(244,80),(244,104),(156,120)],fill="#ff9ad5")
    elif uri=="minesweeper":
        for y in range(3):
            for x in range(5):
                xx,yy=92+x*40,117+y*40
                d.rounded_rectangle((xx,yy,xx+37,yy+37),radius=4,fill="#91a1ae",outline="#dbe1e5",width=2)
        for x,y,n in [(0,0,"1"),(1,0,"2"),(0,1,"1"),(4,2,"3")]:
            label(d,110+x*40,135+y*40,n,23,"#214674")
        for t in range(0,360,45):
            ang=math.radians(t)
            d.line((192,174,192+46*math.cos(ang),174+46*math.sin(ang)),fill="#151e2b",width=7)
        ball(d,192,174,31,"#151e2b")
        d.line((266,145,266,181),fill="#ffffff",width=4)
        d.polygon([(266,144),(292,155),(266,166)],fill="#f56569")
    elif uri=="pool":
        d.line((92,251,222,120),fill="#e0b97c",width=11)
        ball(d,252,149,31,"#ebc64e",1)
        ball(d,227,219,29,"#e06872",3)
        ball(d,150,170,43,"#161a24",8)
    elif uri=="orbit":
        for r,c in [(85,"#74ddeb"),(62,"#b099ff"),(39,"#f2a5dc")]:
            d.arc((192-r,182-r,192+r,182+r),32+r,340+r,fill=c,width=9)
        d.polygon([(240,130),(267,151),(232,160)],fill="#ffffff")
        ball(d,192,182,13,a)
    elif uri=="diamond-says":
        for x,y,c in [(150,139,"#f56873"),(234,139,"#62d1ed"),(150,223,"#f6cc60"),(234,223,"#79dfa0")]:
            gem(d,x,y,39,c)
    elif uri=="diamond-crush":
        for x,y,r,c in [(135,131,32,"#67d6e6"),(224,122,27,"#ffbe63"),(260,203,34,"#70e3a2"),(136,230,28,"#f47caa"),(188,183,48,"#a78af5")]:
            gem(d,x,y,r,c)
        for x,y in [(98,183),(276,139),(204,250)]:
            d.line((x-8,y,x+8,y),fill="#ffffff",width=3)
            d.line((x,y-8,x,y+8),fill="#ffffff",width=3)
    elif uri=="mahjong":
        for x,y,face in [(91,126,"dots"),(155,99,"bamboo"),(220,133,"dots")]:
            d.rounded_rectangle((x+4,y+10,x+76,y+116),radius=10,fill="#081f20")
            d.rounded_rectangle((x,y+5,x+72,y+110),radius=9,fill="#bb8a49")
            d.rounded_rectangle((x,y,x+72,y+100),radius=9,fill="#fff5dd")
            if face=="dots":
                for dx,dy in [(19,25),(52,25),(35,50),(19,75),(52,75)]:
                    d.ellipse((x+dx-8,y+dy-8,x+dx+8,y+dy+8),fill="#b53c45" if dy==50 else "#176e63")
                    d.ellipse((x+dx-3,y+dy-3,x+dx+3,y+dy+3),fill="#fff5dd")
            else:
                for dx in (17,36,55):
                    d.rounded_rectangle((x+dx-5,y+25,x+dx+5,y+75),radius=3,fill="#16795d")
                    for dy in (36,54,68):d.line((x+dx-6,y+dy,x+dx+6,y+dy),fill="#f2d489",width=2)
    elif uri=="tempest":
        for r in (30,58,86,112):
            pts=[(192+r*math.cos(math.tau*i/10),183+r*.72*math.sin(math.tau*i/10)) for i in range(10)]
            d.line(pts+[pts[0]],fill="#64c4e2",width=3)
        for i in range(10):
            t=math.tau*i/10
            d.line((192+30*math.cos(t),183+22*math.sin(t),192+112*math.cos(t),183+81*math.sin(t)),fill="#64c4e2",width=3)
        d.line([(263,122),(283,132),(291,156)],fill="#ffcf69",width=9)
        d.line([(158,205),(165,190),(181,207)],fill="#ff79b5",width=5)
    d.rectangle((24,281,360,351),fill=bg)
    lines=title.split("|")
    for i,s in enumerate(lines):
        label(d,192,316 if len(lines)==1 else 300+i*34,s,48 if len(lines)==1 else 36,"#ffffff")
    d.line((117,359,267,359),fill=a,width=5)
    return im.resize((SIZE,SIZE),Image.Resampling.LANCZOS)

def generate(output):
    expected=uris()+list(EXTRA)
    if len(expected)!=len(set(expected)) or set(expected)!=set(COVERS):
        raise ValueError("Cover art and browser game inventories differ")
    if len({filename(u) for u in expected})!=len(expected):
        raise ValueError("Cover filename collision")
    output.mkdir(parents=True,exist_ok=True)
    for old in output.glob("*.jpg"):
        old.unlink()
    for uri in expected:
        draw_cover(uri).save(output / filename(uri),"JPEG",quality=92,subsampling=0)

def package(output):
    expected = uris() + list(EXTRA)
    source = ROOT / "assets" / "covers"
    actual = {p.stem for p in source.glob("*.jpg")}
    if len(expected) != len(set(expected)) or actual != set(expected):
        raise ValueError("Committed cover inventory does not match game menu")
    if len({filename(u) for u in expected}) != len(expected):
        raise ValueError("Cover filename collision")
    output.mkdir(parents=True, exist_ok=True)
    for old in output.glob("*.jpg"):
        old.unlink()
    seen = set()
    for uri in expected:
        src = source / (uri + ".jpg")
        data = src.read_bytes()
        digest = hashlib.sha256(data).digest()
        if digest in seen:
            raise ValueError("Duplicate cover: " + uri)
        seen.add(digest)
        with Image.open(io.BytesIO(data)) as image:
            if image.format != "JPEG" or image.size != (SIZE, SIZE) or image.mode != "RGB":
                raise ValueError("Invalid cover: " + uri)
            image.load()
            if all(lo == hi for lo, hi in image.getextrema()):
                raise ValueError("Blank cover: " + uri)
        shutil.copyfile(src, output / filename(uri))

def check(package):
    expected = {".arcade/covers/" + filename(uri) for uri in uris() + list(EXTRA)}
    if not expected:
        raise ValueError("No covers expected")
    source = ROOT / "assets" / "covers"
    by_name = {".arcade/covers/" + filename(uri): source / (uri + ".jpg") for uri in uris() + list(EXTRA)}
    if {p.stem for p in source.glob("*.jpg")} != set(uris()) | set(EXTRA):
        raise ValueError("Committed cover inventory mismatch")
    seen = set()
    with zipfile.ZipFile(package) as archive:
        actual = [n for n in archive.namelist() if n.startswith(".arcade/covers/") and n.endswith(".jpg")]
        if set(actual) != expected or len(actual) != len(expected):
            raise ValueError("Packaged covers do not match native game rows")
        for name in actual:
            data = archive.read(name)
            if data != by_name[name].read_bytes():
                raise ValueError('Packaged artwork differs from source: ' + name)
            digest = hashlib.sha256(data).digest()
            if digest in seen:
                raise ValueError('Duplicate cover: ' + name)
            seen.add(digest)
            with Image.open(io.BytesIO(archive.read(name))) as image:
                if image.format != "JPEG" or image.size != (SIZE, SIZE):
                    raise ValueError(name)
                image.load()
                if all(lo == hi for lo, hi in image.getextrema()):
                    raise ValueError("Blank cover: " + name)

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=pathlib.Path, help="Optional artwork generator (hashed filenames)")
    parser.add_argument("--package", type=pathlib.Path, help="Copy committed JPEGs to firmware artwork filenames")
    parser.add_argument("--check", type=pathlib.Path)
    args = parser.parse_args()
    if args.check:
        check(args.check)
    elif args.package:
        package(args.package)
    elif args.output:
        generate(args.output)
    else:
        parser.error("Use --check ZIP, --package DIRECTORY or --output DIRECTORY")
