#!/usr/bin/env python3
"""Draw original 1-bit chrome/feather artwork; no imported image assets."""
from pathlib import Path
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1]
S=4
BAYER=((0,8,2,10),(12,4,14,6),(3,11,1,9),(15,7,13,5))
def points(commands):
    out=[];at=(0,0)
    for c in commands:
        if c[0] in ('M','L'):at=c[1:];out.append(at)
        elif c[0]=='C':
            ax,ay=at;bx,by,cx,cy,dx,dy=c[1:]
            for i in range(1,17):
                t=i/16;u=1-t;out.append((u*u*u*ax+3*u*u*t*bx+3*u*t*t*cx+t*t*t*dx,u*u*u*ay+3*u*u*t*by+3*u*t*t*cy+t*t*t*dy))
            at=(dx,dy)
    return [(round(x*S),round(y*S)) for x,y in out]
def shape(image,commands,fill):ImageDraw.Draw(image).polygon(points(commands),fill=fill)
def line(image,commands,fill=0,width=1):ImageDraw.Draw(image).line(points(commands),fill=fill,width=round(width*S),joint='curve')
def finish(gray,mask):
    gray=gray.resize((gray.width//S,gray.height//S),Image.Resampling.BOX);mask=mask.resize(gray.size,Image.Resampling.BOX).point(lambda p:255 if p>=128 else 0)
    white=Image.new('1',gray.size);a=mask.load();g=gray.load();w=white.load()
    for y in range(gray.height):
        for x in range(gray.width):
            if not a[x,y]:continue
            edge=any(not(0<=xx<gray.width and 0<=yy<gray.height) or not a[xx,yy] for xx,yy in [(x-1,y),(x+1,y),(x,y-1),(x,y+1)])
            w[x,y]=255 if edge or g[x,y]>(BAYER[y%4][x%4]+.5)*16 else 0
    return white,mask

def body():
    size=(32*S,34*S);g=Image.new('L',size);m=Image.new('L',size)
    outer=[('M',2,13),('C',2,8,7,5,12,3),('C',19,0,25,0,29,4),('C',31,6,31,10,31,14),('L',31,26),('C',29,29,17,33,9,33),('L',3,29)]
    front=[('M',9,14),('C',15,10,24,7,30,9),('L',30,26),('C',28,29,16,32,9,32)]
    top=[('M',3,12),('C',5,5,18,0,25,2),('C',30,3,32,7,30,11),('C',23,11,16,14,9,17)]
    shape(m,outer,255);shape(g,outer,0);shape(g,front,255);shape(g,top,255)
    gm=g.load();fm=Image.new('L',size);shape(fm,front,255);fm=fm.load()
    for y in range(size[1]):
        for x in range(size[0]):
            xx=x/S;yy=y/S
            if fm[x,y]:
                if yy>26:gm[x,y]=120+int((31-yy)*22)
                elif xx>26 and 11<yy<23:gm[x,y]=150 if xx>28 else 210
            elif 3<xx<6 and 18<yy<28 and m.getpixel((x,y)):gm[x,y]=50
    for slot in [[('M',6,10),('C',10,6,17,3,23,3),('L',25,4.5),('C',18,5,12,8,7,11.5)], [('M',10,13),('C',16,9,22,6,27,6),('L',29,8),('C',22,8.5,17,10.5,12,14.5)]]:shape(g,slot,0)
    line(g,[('M',26,12),('C',29,12,29,18,26,20)],0,.65)
    line(g,[('M',3,15),('L',6,16),('L',6,20),('L',4,19)],255,.75)
    line(g,[('M',9,17),('L',9,31)],255,.65)
    return finish(g,m)

WINGS=[
 [('M',1,21),('C',1,16,4,8,9,4),('C',13,1,22,-1,24,1),('C',25,3,21,5,19,6),('C',21,4,25,4,25,6),('C',25,8,20,10,17,11),('C',21,9,24,9,24,11),('C',24,13,19,15,15,16),('C',19,15,22,15,21,18),('C',19,21,13,23,8,25),('C',4,26,2,24,1,21)],
 [('M',1,21),('C',4,18,9,19,13,17),('C',18,15,24,14,26,15),('C',28,17,23,19,21,20),('C',26,18,27,20,25,22),('C',23,24,20,25,17,25),('C',22,24,23,26,20,28),('C',15,31,6,29,3,26),('C',1,24,0,22,1,21)],
 [('M',1,21),('C',5,19,10,24,14,28),('C',18,31,22,35,21,38),('C',20,40,17,37,15,35),('C',18,40,17,43,15,42),('C',12,41,10,37,9,35),('C',12,42,9,44,7,41),('C',3,36,1,29,1,21)],
 [('M',1,21),('C',3,17,6,15,12,14),('C',18,12,24,11,25,13),('C',26,15,22,17,19,18),('C',24,16,26,17,24,20),('C',21,22,17,23,14,24),('C',19,23,21,25,17,27),('C',11,30,4,27,1,21)]
]
FEATHERS=[
 [[('M',4,21),('C',8,15,14,8,21,4)], [('M',5,22),('C',11,18,17,12,22,9)], [('M',6,23),('C',11,22,16,18,20,16)]],
 [[('M',4,22),('C',10,22,19,19,24,17)], [('M',5,24),('C',12,26,19,23,24,21)], [('M',6,26),('C',11,29,17,26,20,26)]],
 [[('M',4,24),('C',10,27,15,33,19,37)], [('M',4,27),('C',8,32,12,37,15,40)], [('M',3,29),('C',5,35,7,39,8,41)]],
 [[('M',4,21),('C',11,20,19,16,23,14)], [('M',5,23),('C',11,25,19,21,23,19)], [('M',6,25),('C',10,28,16,25,18,25)]]
]
def wing(phase):
    g=Image.new('L',(28*S,44*S));m=g.copy();shape(m,WINGS[phase],255);shape(g,WINGS[phase],255)
    d=ImageDraw.Draw(g);d.ellipse((0,18*S,6*S,26*S),fill=165)
    for path in FEATHERS[phase]:line(g,path,0,.7)
    return finish(g,m)

def toast():
    size=(28*S,23*S);g=Image.new('L',size);m=g.copy()
    top=[('M',2,7),('C',0,5,3,3,6,3),('L',11,0),('C',14,-1,18,2,20,4),('L',26,8),('C',28,10,24,12,22,13),('L',16,17),('C',13,19,9,16,7,15),('L',1,11),('C',0,9,0,8,2,7)]
    lower=[('M',1,9),('L',13,19),('L',27,10),('L',27,13),('L',14,22),('L',1,12)]
    shape(m,lower,255);shape(m,top,255);shape(g,lower,75);shape(g,top,245)
    tm=Image.new('L',size);shape(tm,top,255);t=tm.load();p=g.load()
    for y in range(size[1]):
        for x in range(size[0]):
            if not t[x,y]:continue
            d=((x/S-13)/6)**2+((y/S-8)/3.4)**2
            if d<1:p[x,y]=int(45+145*d)
            elif d<1.6:p[x,y]=220
    line(g,[('M',2,11),('L',13,20),('L',25,12)],255,.7)
    return finish(g,m)

def emit(name,white,mask,ox=0,oy=0):
    box=mask.getbbox();white=white.crop(box);mask=mask.crop(box);w,h=white.size;assert w<=32
    bits=[];spans=[]
    for y in range(h):
        row=sum(1<<x for x in range(w) if white.getpixel((x,y)));live=[x for x in range(w) if mask.getpixel((x,y))]
        bits.append(row);spans.append((min(live)|((max(live)-min(live)+1)<<5)) if live else 0)
    lines=[f'static const uint32_t {name}_white[]={{'+','.join(f'0x{x:08x}u' for x in bits)+'};',f'static const uint16_t {name}_span[]={{'+','.join(str(x) for x in spans)+'};',f'static const ToasterSprite {name}={{ {w},{h},{ox+box[0]},{oy+box[1]},{name}_white,{name}_span }};']
    return lines

def main():
    lines=['/* Generated original pixel art. Rebuild with tools/build_toaster_art.py. */','#pragma once','typedef struct { uint8_t width,height; int8_t ox,oy; const uint32_t *white; const uint16_t *span; } ToasterSprite;']
    b=body();t=toast();lines+=emit('toaster_chrome',*b);lines+=emit('toaster_bread',*t)
    wings=[]
    for i in range(4):
        pair=wing(i);wings.append(pair);lines+=emit('toaster_near_'+str(i),*pair,14,-2)
        far=tuple(im.resize((14,22),Image.Resampling.NEAREST).transpose(Image.Transpose.FLIP_LEFT_RIGHT) for im in pair)
        lines+=emit('toaster_far_'+str(i),*far,-5,-1)
    lines+=['static const ToasterSprite *const toaster_near[]={&toaster_near_0,&toaster_near_1,&toaster_near_2,&toaster_near_3};','static const ToasterSprite *const toaster_far[]={&toaster_far_0,&toaster_far_1,&toaster_far_2,&toaster_far_3};']
    (ROOT/'src/c/toaster_art.h').write_text('\n'.join(lines)+'\n')
    sheet=Image.new('RGB',(4*58,58),'black')
    for i in range(4):
        canvas=Image.new('RGB',(58,58),'black');far=tuple(im.resize((14,22),Image.Resampling.NEAREST).transpose(Image.Transpose.FLIP_LEFT_RIGHT) for im in wings[i]);canvas.paste(far[0].convert('RGB'),(0,5),far[1]);canvas.paste(b[0].convert('RGB'),(5,6),b[1]);canvas.paste(wings[i][0].convert('RGB'),(19,4),wings[i][1]);canvas.paste(t[0].convert('RGB'),(29,35),t[1]);sheet.paste(canvas,(i*58,0))
    sheet.resize((928,232),Image.Resampling.NEAREST).save('/tmp/pebbletosh-toaster-art-sheet.png')
    print('Generated original monochrome sprite planes and preview sheet.')
if __name__=='__main__':main()
