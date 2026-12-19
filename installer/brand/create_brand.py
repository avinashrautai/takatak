from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
p=Path(__file__).parent
S=4
navy='#102B39'; teal='#41D7BF'; white='#F5F8F7'
def mark(size):
    im=Image.new('RGBA',(size*S,size*S),(0,0,0,0));d=ImageDraw.Draw(im)
    def coords(v): return tuple(round(x*size*S/256) for x in v)
    d.rounded_rectangle(coords((12,12,244,244)),radius=round(52*size*S/256),fill=navy)
    # Original V built from two bold strokes, with the shorter teal stroke
    # also suggesting a physical key in the upper right.
    d.line([coords((57,81)),coords((120,183)),coords((184,81))],fill=white,width=round(29*size*S/256),joint='curve')
    for xy in [(57,81),(120,183),(184,81)]:
        x,y=coords(xy);r=round(14.5*size*S/256);d.ellipse((x-r,y-r,x+r,y+r),fill=white)
    d.rounded_rectangle(coords((177,48,211,82)),radius=round(9*size*S/256),fill=teal)
    return im.resize((size,size),Image.Resampling.LANCZOS)
icon=mark(256)
icon.save(p/'vishwa.ico',sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
wide=Image.new('RGB',(202*S,386*S),navy);d=ImageDraw.Draw(wide)
# Subtle horizon at the base; a clean, high-contrast monochrome brand panel.
d.rectangle((0,382*S,202*S,386*S),fill=teal)
logo=mark(140*S);wide.paste(logo,((202*S-logo.width)//2,92*S),logo)
f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',26*S)
d.text((101*S,249*S),'Vishwa',font=f,fill=white,anchor='mm')
wide=wide.resize((202,386),Image.Resampling.LANCZOS)
wide.quantize(colors=64).save(p/'welcome.bmp')
small=Image.new('RGB',(58,58),'#ffffff');m=mark(54);small.paste(m,(2,2),m);small.quantize(colors=64).save(p/'small.bmp')
wide.save(p/'preview.png')
