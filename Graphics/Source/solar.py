"""SOLAR interface art. Original parametric surfaces at 3x scale, no reference bitmap input."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import math
folder=Path(__file__).resolve().parents[1]/'Assets'
folder.mkdir(exist_ok=True)
S=3
rng=np.random.default_rng(42)
def save(name,img):
    img.save(folder/(name+'.png'))
def clear(w,h):
    return Image.new('RGBA',(w*S,h*S))
def rect(x,y,w,h):
    return (x*S,y*S,(x+w)*S-1,(y+h)*S-1)
def surface(name,w,h,r,top,base,edge,grain=1.6):
    v=np.linspace(0,1,h*S,dtype='f')[:,None,None]
    rgb=(1-v)*np.array(top,'f')+v*np.array(base,'f')
    rgb=rgb+rng.normal(0,grain,(h*S,w*S,1)).astype('f')
    img=Image.fromarray(np.uint8(np.clip(rgb,0,255))).convert('RGBA')
    mask=Image.new('L',img.size)
    ImageDraw.Draw(mask).rounded_rectangle(rect(0,0,w,h),S*r,255)
    img.putalpha(mask)
    ImageDraw.Draw(img).rounded_rectangle(rect(0,0,w,h),S*r,outline=edge,width=2)
    save(name,img)
# Independent surfaces at 3x design resolution
def panel(name,w,h,top,base,edge,corner):
    v=np.linspace(0,1,h*S,dtype='f')[:,None,None]
    rgb=(1-v)*np.array(top,'f')+v*np.array(base,'f')
    rgb=rgb+rng.normal(0,1.9,(h*S,1,1))+rng.normal(0,2,(h*S,w*S,1))
    img=Image.fromarray(np.uint8(np.clip(rgb,0,255))).convert('RGBA')
    mask=Image.new('L',img.size)
    pts=[(x*S,y*S) for x,y in [(corner,0),(w-corner,0),(w,corner),(w,h-corner),(w-corner,h),(corner,h),(0,h-corner),(0,corner)]]
    ImageDraw.Draw(mask).polygon(pts,255)
    img.putalpha(mask)
    ImageDraw.Draw(img).line(pts+[pts[0]],edge,4)
    save(name,img)
surface('carbon',512,342,0,[24]*3,[9]*3,'#111111',3)
panel('header',1532,106,[32]*3,[11]*3,'#707070',38)
panel('footer',1532,94,[29]*3,[10]*3,'#717171',38)
panel('frame',1532,402,[53]*3,[9]*3,'#838383',35)
panel('orange',1500,380,[255,128,14],[244,89,0],'#ffb25a',24)
surface('scope',768,190,7,[10]*3,[19,17,16],'#505050')
for name,w,h in [('listen',254,70),('menu',316,58),('icon',63,58),('mode',259,56),('apply',140,44)]:
    for state,top,base,edge in [('Idle',[37]*3,[9]*3,'#737373'),('Hover',[73,45,21],[14]*3,'#ff9944'),('Down',[202,58,0],[100,25,0],'#ff8122'),('On',[104,34,0],[44,12,0],'#ff811c')]:
        surface(name+state,w,h,10,top,base,edge)
word=clear(470,88)
def title(y,s,px,w,col):
    f=ImageFont.truetype('arialbi.ttf',px*S)
    temp=clear(500,80)
    ImageDraw.Draw(temp).text((0,0),s,font=f,fill=col,anchor='lt')
    glyph=temp.crop(temp.getbbox())
    word.alpha_composite(glyph.resize((w*S,glyph.height),Image.Resampling.LANCZOS),((470-w)*S//2,y*S))
title(4,'SUNO COMP',52,452,'#ff760f')
title(62,'D . A   P R O D U C T I O N',17,398,'white')
save('wordmark',word)
y,x=np.mgrid[-72*S:72*S,-72*S:72*S]/S
rad=np.hypot(x,y)
a=np.arctan2(y,x)
lum=26+13*np.cos(2*a+.7)+6*np.sin(4*a)+rng.normal(0,1.3,rad.shape)
lum+=15*(np.cos(rad*9)+1)/6
lum[rad>59]=14
lum[(rad>59)&(rad<60)]=85
lum[(rad>61)&(rad<66)]=(28+12*np.cos(128*a))[(rad>61)&(rad<66)]
save('dial',Image.fromarray(np.uint8(np.stack([lum,lum,lum+1,255*(rad<67)],axis=-1))))
for name,col in [('pointer','#ff7400'),('pointerHot','#ffc358')]:
    img=clear(8,26)
    ImageDraw.Draw(img).rounded_rectangle(rect(0,0,8,26),8,col)
    save(name,img)
for name in ['scale','arrow','wave','glow','shadow','divider','switchOff','switchOn']:
    img=clear(180,180)
    d=ImageDraw.Draw(img)
    if name=='scale':
        for t in np.linspace(-2.4,2.4,25):
            d.line([(S*(90+r*math.sin(t)),S*(90-r*math.cos(t))) for r in (80,88)],'#230e00',S*2)
    elif name in ['shadow','glow']:
        d.ellipse(rect(21,24,138,138),'#000000c0' if name=='shadow' else '#ff6500aa')
        img=img.filter(ImageFilter.GaussianBlur(8*S))
    elif name.startswith('switch'):
        img=clear(50,27)
        d=ImageDraw.Draw(img)
        active=name=='switchOn'
        d.rounded_rectangle(rect(0,0,50,27),13*S,'#ff7313' if active else '#101011',outline='#565657',width=2)
        d.ellipse(rect(25 if active else 3,3,21,21),'#eeeeee' if active else '#aaa9ab')
    elif name=='divider':
        img=clear(1,80)
        ImageDraw.Draw(img).rectangle(rect(0,0,1,80),'#686869')
    elif name=='arrow':
        img=clear(24,16)
        ImageDraw.Draw(img).line([(6,9),(36,39),(66,9)],'white',8)
    else:
        img=clear(40,36)
        for i,v in enumerate([8,20,34,17,10]):
            ImageDraw.Draw(img).rounded_rectangle(rect(2+8*i,18-v//2,4,v),5,'white')
    save(name,img)


for name in ['screw','gear','lines','accent','rim','halo']:
    img=clear(40,40)
    d=ImageDraw.Draw(img)
    if name=='screw':
        for i,col in enumerate(['#ffb058','#171717','#606060','#292929']):
            d.ellipse(rect(i,i,40-2*i,40-2*i),col)
        for t in (0,math.pi/2):
            d.line([(S*(20+r*math.cos(t)),S*(20+r*math.sin(t))) for r in (-10,10)],'#030303',5*S)
    if name=='gear':
        for t in np.arange(8)*math.pi/4:
            d.line([(S*(20+r*math.cos(t)),S*(20+r*math.sin(t))) for r in (12,18)],'white',6*S)
        d.ellipse(rect(6,6,28,28),outline='white',width=7*S)
    if name=='lines':
        for y in (8,18,28): d.rectangle(rect(4,y,32,4),'white')
    if name=='accent':
        d.polygon([(0,0),(S*40,S*40),(S*30,S*40),(0,S*10)],'#ff7100')
    if name in ['rim','halo']:
        img=clear(284,100)
        d=ImageDraw.Draw(img)
        d.rounded_rectangle(rect(15,15,254,70),10*S,outline='#ff7800' if name=='halo' else '#ffba73',width=S*(6 if name=='halo' else 2))
        if name=='halo': img=img.filter(ImageFilter.GaussianBlur(6*S))
    save(name,img)
