#!/usr/bin/env python3
"""Original pixel watch/desktop store icons; does not change the launcher/PBW."""
from pathlib import Path
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1]
def icon(size):
    im=Image.new('RGB',(48,48),'#eeece2');d=ImageDraw.Draw(im)
    d.rectangle((16,1,31,46),fill='#777777',outline='black',width=1)
    d.rectangle((10,8,37,39),fill='black')
    d.rectangle((8,15,9,21),fill='black')
    for y in (13,23,32):d.rectangle((38,y,39,y+4),fill='black')
    d.rectangle((12,10,35,37),fill='#aaaaaa')
    d.rectangle((13,11,34,35),fill='#5555aa')
    d.rectangle((13,11,34,14),fill='#eeeeee')
    d.line((13,15,34,15),fill='black')
    for i,c in enumerate(('#ff5555','#ffaa00','#ffff55','#55aa55','#55aaff','#aa55aa')):d.line((15,12+i//3,15+i%3,12+i//3),fill=c)
    d.rectangle((17,19,30,29),fill='#eeeeee',outline='black')
    d.line((18,22,29,22),fill='black');d.point((19,20),fill='black')
    d.line((19,25,25,25),fill='black');d.line((19,27,27,27),fill='black')
    return im.resize((size,size),Image.Resampling.NEAREST)
if __name__=='__main__':
    for n in (80,144):icon(n).save(ROOT/f'resources/store/icon_{n}x{n}.png')
