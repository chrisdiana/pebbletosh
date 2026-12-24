#!/usr/bin/env python3
"""Generate the original full-circle Pebbletosh store and launcher marks."""
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
COLORS=((0,255,0),(255,255,0),(255,170,170),(255,0,0),(170,0,170),(0,0,170))
def icon(size,mono=False):
 im=Image.new('1' if mono else 'RGBA',(size,size),0)
 margin=2 if mono else max(2,size//12)
 diameter=size-2*margin
 for y in range(margin,size-margin):
  for x in range(margin,size-margin):
   if (2*x-size+1)**2+(2*y-size+1)**2<=diameter**2:
    im.putpixel((x,y),1 if mono else COLORS[min(5,(y-margin)*6//diameter)]+(255,))
 return im
if __name__=='__main__':
 for n in (80,144):icon(n).save(ROOT/f'resources/store/icon_{n}x{n}.png')
 icon(25,True).save(ROOT/'resources/images/launcher.png')
