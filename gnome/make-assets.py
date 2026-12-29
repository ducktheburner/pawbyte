from pathlib import Path
import re, struct, zlib
root=Path(__file__).resolve().parent
rows=re.findall(r'"([.OFfGgCcN]+)"',(root.parent/'src/sprites.hpp').read_text().split('const QColor outline')[0])
assert len(rows)==48 and all(len(s)==16 for s in rows)
def rgba(s):return tuple(bytes.fromhex(s))+(255,)
def png(path,pixels,scale):
    w=h=16*scale
    raw=b''.join(b'\0'+b''.join(bytes(pixels[y//scale][x//scale]) for x in range(w)) for y in range(h))
    def chunk(t,d):return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
base=root/'assets';base.mkdir(exist_ok=True)
for k,(main,light) in enumerate([('e98a47','ffe1ad'),('65ad78','c5e99b'),('a7a6dc','f2e7ff')]):
    for p in range(4):
        for left in range(2):
            im=[[(0,0,0,0)]*16 for _ in range(16)]
            for y in range(16):
                for x,c in enumerate(rows[k*16+y]):
                    if c=='.':continue
                    yy=y
                    if p==1 and y>=14 and x<8:yy=max(0,y-1)
                    if p==2 and y>=14 and x>=8:yy=max(0,y-1)
                    if p==3 and y<11:yy=min(15,y+1)
                    if k==1:yy=min(15,yy+1)
                    im[yy][15-x if left else x]=rgba('252636' if c=='O' else '20242d' if c=='N' else light if c in 'fgc' else main)
            for size in (32,48,64,96):png(base/f'{k}-{p}-{left}-{size}.png',im,size//16)
for reaction,color,shape in [
    ('heart','ff7298',['.#.#.','#####','#####','.###.','..#..']),
    ('snack','f4b65b',['..#..','.###.','#####','#####','.###.']),
    ('star','ffe37b',['..#..','..#..','#####','.###.','.#.#.']),
    ('sleep','91caf4',['.####','...#.','..#..','.#...','####.'])]:
    for left in (0,1):
        im=[[(0,0,0,0)]*16 for _ in range(16)]
        ox=0 if left else 10
        for y,line in enumerate(shape):
            for x,c in enumerate(line):
                if c=='#':im[y+1][ox+x+1]=rgba('252636')
        for y,line in enumerate(shape):
            for x,c in enumerate(line):
                if c=='#':im[y][ox+x]=rgba(color)
        for size in (32,48,64,96):png(base/f'{reaction}-{left}-{size}.png',im,size//16)
