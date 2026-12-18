import sys, os, base64, io; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
MODE=sys.argv[1] if len(sys.argv)>1 else 'plain'   # plain | photos | thumbs
IMG=os.path.join(HERE,'..','..','report','img')
from common import *
s=S(1880,1170)
s.text(20,32,'Niklas PhD hat and magnet toy car: block diagram (2026-12-18, two controllers, DC and BLDC drive)',22,bold=True)
# zones
s.rect(10,60,690,900,fill='#e8f1fb',stroke='#7aa6d6',sw=2,rx=14,dash='8 5')
s.text(25,84,'under the hat plate: ESP-LEDs',16,bold=True,fill='#2a5d9a')
s.rect(930,60,935,900,fill='#fdf1e0',stroke='#d9a25c',sw=2,rx=14,dash='8 5')
s.text(945,84,'hat base / centre: ESP-motor',16,bold=True,fill='#9a5d12')

def block(x,y,w,h,l1,l2,l3=None,ill=None):
    s.rect(x,y,w,h,fill='#fff',stroke='#333',sw=2,rx=10)
    if ill: ill(x+w/2,y+68)
    s.text(x+w/2,y+h-52,l1,13,'middle',fill='#555')
    s.text(x+w/2,y+h-34,l2,14,'middle',bold=True)
    if l3: s.text(x+w/2,y+h-16,l3,11,'middle',fill='#555')

def ill_bank(cx,cy):
    s.rect(cx-50,cy-30,100,60,fill='#3c4a5a',stroke='#222',rx=10)
    s.rect(cx+50,cy-10,14,20,fill='#c8c8c8',stroke='#555',sw=1); s.rect(cx+53,cy-5,8,10,fill='#555',stroke='none')
    for i in range(4): s.circ(cx-36+i*12,cy+16,3.5,fill='#3ddc5a' if i<3 else '#555',stroke='none')
    s.text(cx-38,cy-8,'20000',13,fill='#fff',bold=True)
def ill_lipo(cx,cy):
    s.rect(cx-48,cy-24,92,48,fill='#2f56b8',stroke='#1a2f6a',rx=5)
    s.rect(cx-36,cy-10,50,20,fill='#e8eefc',stroke='none'); s.text(cx-11,cy+5,'7.4 V',11,'middle',bold=True)
    s.line([(cx+44,cy-8),(cx+66,cy-8)],RED,3); s.line([(cx+44,cy+8),(cx+66,cy+8)],BLK,3)
    s.rect(cx+66,cy-14,12,28,fill='#eee',stroke='#555',sw=1)
def ill_reg(cx,cy):
    s.rect(cx-38,cy-28,76,56,fill='#2e9e4f',stroke='#16622d',rx=3)
    s.rect(cx-12,cy-12,26,18,fill='#222',stroke='none'); s.rect(cx-30,cy-22,14,14,fill='#bbb',stroke='#666',sw=1)
    s.rect(cx+20,cy-22,12,8,fill='#c9a24a',stroke='none')
    for i in range(3):
        s.dot(cx-32,cy+8+i*8,'#ddd',2.5); s.dot(cx+32,cy+8+i*8,'#ddd',2.5)
def ill_xiao(cx,cy):
    s.rect(cx-40,cy-26,80,52,fill='#1f2a44',stroke='#000',rx=4)
    s.rect(cx-46,cy-8,14,16,fill='#cfcfcf',stroke='#666',sw=1)
    s.rect(cx-8,cy-14,34,26,fill='#bbb',stroke='#666',sw=1)
    for i in range(7): s.dot(cx-32+i*11,cy-22,'#d9b44a',2); s.dot(cx-32+i*11,cy+22,'#d9b44a',2)
def ill_driver(cx,cy):
    s.rect(cx-52,cy-30,104,60,fill='#262a3a',stroke='#000',rx=4)
    for i in range(3):
        s.rect(cx-40+i*30,cy-26,24,18,fill='#2c6fd6',stroke='#123',sw=1); s.circ(cx-28+i*30,cy-17,5,fill='#ddd',stroke='#444',sw=1)
    s.rect(cx-14,cy+2,28,18,fill='#111',stroke='#666',sw=1)
def ill_motor(cx,cy):
    s.circ(cx,cy-4,34,fill='#9aa3ad',stroke='#333',sw=2); s.circ(cx,cy-4,22,fill='#c9d0d6',stroke='#555'); s.circ(cx,cy-4,6,fill='#444',stroke='none')
    for i,c in enumerate(['#e6c200','#2aa84a','#2a62d6']):
        s.path(f'M{cx-10+i*10},{cy+28} q{(i-1)*10},12 {(i-1)*22},20',stroke=c,sw=3)
def ill_enc(cx,cy):
    s.rect(cx-52,cy-22,58,44,fill='#2e9e4f',stroke='#16622d',rx=3); s.rect(cx-38,cy-8,20,16,fill='#222',stroke='none')
    s.dot(cx-46,cy-16,'#ddd',2.5); s.dot(cx-46,cy-6,'#ddd',2.5);s.dot(cx-46,cy+4,'#ddd',2.5)
    s.circ(cx+30,cy,20,fill='#fff',stroke='#333',sw=1.5)
    s.path(f'M{cx+30},{cy-20} A20,20 0 0 1 {cx+30},{cy+20} Z',fill='#d62828',stroke='none'); s.path(f'M{cx+30},{cy-20} A20,20 0 0 0 {cx+30},{cy+20} Z',fill='#2a62d6',stroke='none')
    s.circ(cx+30,cy,20,fill='none',stroke='#333',sw=1.5); s.text(cx+22,cy+4,'N',9,fill='#fff'); s.text(cx+33,cy+4,'S',9,fill='#fff')
def ill_dc(cx,cy):
    s.rect(cx-44,cy-22,70,44,fill='#b9c0c8',stroke='#333',sw=2,rx=6)
    s.rect(cx+26,cy-5,22,10,fill='#888',stroke='#333',sw=1)
    s.rect(cx-52,cy-14,8,28,fill='#555',stroke='#222',sw=1)
    s.line([(cx-52,cy-8),(cx-66,cy-8)],RED,3); s.line([(cx-52,cy+8),(cx-66,cy+8)],BLK,3)
    s.rect(cx-14,cy-30,30,12,fill='#222',stroke='#000',sw=1,rx=2)
    s.text(cx+1,cy-21,'PN2222A',7,'middle',fill='#ddd')
def ill_dip(cx,cy):
    s.rect(cx-40,cy-16,80,32,fill='#222',stroke='#000',rx=2)
    s.path(f'M{cx-40},{cy-5} a5,5 0 0 1 0,10',stroke='#aaa',sw=1.2)
    for i in range(7):
        x=cx-34+i*11.5; s.rect(x-2,cy-24,4,8,fill='#bbb',stroke='none'); s.rect(x-2,cy+16,4,8,fill='#bbb',stroke='none')
    s.text(cx,cy+4,'SN74HCT14N',9,'middle',fill='#ddd')
def ill_ring(cx,cy):
    import math
    cols=['#ff3b30','#ff9500','#ffd60a','#34c759','#00c7be','#32ade6','#5856d6','#af52de','#ff2d55','#ff9500','#34c759','#32ade6']
    s.circ(cx,cy,38,fill='#eee',stroke='#999',sw=1)
    for i,c in enumerate(cols):
        a=i*math.pi/6; s.circ(cx+30*math.cos(a),cy+30*math.sin(a),6,fill=c,stroke='#444',sw=0.8)
def ill_phone(cx,cy):
    s.rect(cx-24,cy-40,48,80,fill='#222',stroke='#000',rx=7); s.rect(cx-19,cy-32,38,62,fill='#bfe3ff',stroke='none',rx=2)
    s.circ(cx,cy+35,3,fill='#666',stroke='none'); s.text(cx,cy,'192.168',8,'middle',fill='#245'); s.text(cx,cy+10,'.4.1',8,'middle',fill='#245')

W=240;H=190
if MODE=='thumbs':
    for nm,f in [('bank',ill_bank),('lipo',ill_lipo),('reg',ill_reg),('xiao',ill_xiao),('driver',ill_driver),('motor',ill_motor),('dcmotor',ill_dc),('dip',ill_dip),('ring',ill_ring),('phone',ill_phone)]:
        s=S(160,110); f(80,55); s.save(os.path.join(IMG,'ill_'+nm+'.svg'))
    sys.exit(0)
PHOTOS=(MODE=='photos')
def b64(fn,maxw=420):
    from PIL import Image
    im=Image.open(os.path.join(IMG,fn)).convert('RGB')
    if im.width>maxw: im=im.resize((maxw,int(im.height*maxw/im.width)))
    bio=io.BytesIO(); im.save(bio,'JPEG',quality=82); return base64.b64encode(bio.getvalue()).decode()
def photo(fn):
    def f(cx,cy):
        # block is 'ill' centred at (cx, y+68); image area = whole upper part of the block
        s.add(f'<image x="{cx-110}" y="{cy-60}" width="220" height="114" preserveAspectRatio="xMidYMid meet" href="data:image/jpeg;base64,{b64(fn)}"/>')
    return f
def tag(x,y,w):
    s.rect(x+w-86,y+6,80,16,fill='#eee',stroke='#aaa',sw=1,rx=8); s.text(x+w-46,y+18,'photo missing',9.5,'middle',fill='#777')
ph={'driver':'simplefocmini.jpg'} if PHOTOS else {}
def pick(k,f): return photo(ph[k]) if k in ph else f
def blk(x,y,w,h,l1,l2,l3,k,f):
    block(x,y,w,h,l1,l2,l3,pick(k,f))
    if PHOTOS and k not in ph: tag(x,y,w)
blk(70,110,W,H,'battery','VARTA 20000 (power bank)','5 V via USB-A cable','bank',ill_bank)
blk(70,410,W,H,'level shifter','SN74HCT14N (DIP-14)','with R1 330 \u03a9, D2, C1, built by Bernd','dip',ill_dip)
blk(70,710,W,H,'LED ring','WS2812B x38',None,'ring',ill_ring)
blk(460,430,220,260,'controller ESP-LEDs','Seeed XIAO ESP32S3',None,'xiao',ill_xiao)
blk(720,100,190,190,'phone','(browser)',None,'phone',ill_phone)
blk(960,380,220,260,'controller ESP-motor','Seeed XIAO ESP32S3',None,'xiao',ill_xiao)
blk(1270,110,W,H,'battery BAT2 + switch SW1','LiPo 2S Gens ace 300 mAh','7.4 V (6.0 empty, 8.4 full)','lipo',ill_lipo)
blk(1270,380,W,H,'step-down converter','7.4 V to 5 V (model to confirm)','5 V = DC link of the DC motor','reg',ill_reg)
blk(1590,380,W,H,'motor driver','SimpleFOC Mini v2.3 (DRV8316)',None,'driver',ill_driver)
blk(1590,700,W,H,'BLDC motor, no encoder','DYS BGM2208-70','7 pole pairs, 3 phases','motor',ill_motor)
blk(1270,700,W,H,'brushed DC motor, 5 V','PN2222A + 1N5819 (to confirm)','Rb 330 \u03a9, 10 k\u03a9 C-E, PWM 20 kHz on D0','dcmotor',ill_dc)
def ant(ax,ay):
    s.line([(ax,ay),(ax,ay-24)],PUR,2.5); s.line([(ax-9,ay-38),(ax,ay-24),(ax+9,ay-38)],PUR,2.5)
    for r in (22,36,50):
        s.path(f'M{ax-r*0.7},{ay-24-r*0.7} A{r},{r} 0 0 1 {ax+r*0.7},{ay-24-r*0.7}',stroke=PUR,sw=2,dash='5 4')
ant(640,430); ant(1000,380)
def tri(x,y,ux,uy,c):  # arrow head with tip at (x,y), pointing against (ux,uy)
    nx,ny=-uy,ux; p=[(x,y),(x+12*ux+5*nx,y+12*uy+5*ny),(x+12*ux-5*nx,y+12*uy-5*ny)]
    s.path('M'+' L'.join(f'{a},{b}' for a,b in p)+' Z',fill=c,stroke=c,sw=1)
def lab(x,y,t,c=BLK,anchor='middle',rot=None): s.text(x,y,t,12.5,anchor,fill=c,bold=True,halo=True,rot=rot)
# bank -> shifter
s.line([(190,300),(190,410)],RED,3,arrow=True); lab(196,360,'5 V',RED,'start')
# bank -> ring
s.line([(70,210),(45,210),(45,810),(70,810)],RED,3,arrow=True); lab(34,520,'5 V',RED,rot=-90)
# bank -> D2 -> ESP-LEDs
s.line([(310,160),(510,160),(510,288)],RED,3); lab(410,150,'5 V',RED)
s.path('M501,288 L519,288 L510,312 Z',fill='#fff',stroke=BLK,sw=2); s.line([(500,314),(520,314)],BLK,2.5)
s.line([(510,314),(510,430)],RED,3,arrow=True)
lab(494,300,'D2 1N5819',BLK,'end')
s.text(494,318,'keeps USB-C from feeding',10.5,'end',fill='#555',halo=True); s.text(494,332,'the power bank (flashing)',10.5,'end',fill='#555',halo=True)
# shifter -> ring
s.line([(190,600),(190,710)],BLU,3,arrow=True); lab(196,650,'LED data 5 V',BLU,'start'); lab(196,666,'(via R1 330 \u03a9)',BLU,'start')
# ESP-LEDs -> shifter
s.line([(460,505),(310,505)],BLU,3,arrow=True); lab(385,495,'LED data 3.3 V (D1)',BLU)
# phone <-> ESP-LEDs (WiFi)
s.line([(790,290),(790,460),(682,460)],PUR,3,dash='6 4'); tri(682,460,1,0,PUR); tri(790,290,0,1,PUR)
lab(798,360,'WiFi AP ESP-NM',PUR,'start'); lab(798,378,'192.168.4.1',PUR,'start')
# ESP-LEDs <-> ESP-motor (ESP-NOW)
s.line([(682,600),(958,600)],PUR,3,dash='6 4'); tri(682,600,1,0,PUR); tri(958,600,-1,0,PUR)
lab(820,584,'ESP-NOW (radio)',PUR); lab(820,622,'channel 1',PUR)
# battery -> U3 + D1 -> ESP-motor (proposal)
s.line([(1270,205),(1070,205),(1070,378)],ORG,3,dash='6 4'); tri(1070,380,0,-1,ORG)
for k,tx in enumerate(['ESP-motor supply (proposal):','U3 D24V5F5 + D1 1N5817','from VBAT, needs 5.1 V min.','On the bench: USB-C']):
    s.text(1078,236+k*16,tx,11.5,fill=ORG,bold=True,halo=True)
# battery -> converter, driver
s.line([(1390,300),(1390,380)],BRN,3,arrow=True); lab(1396,335,'VBAT 7.4 V',BRN,'start')
s.text(1396,352,'input must work down to 6.0 V;',10.5,fill=ORG,bold=True,halo=True)
s.text(1396,366,'option: no U5, duty cap 68 %',10.5,fill=ORG,bold=True,halo=True)
s.line([(1510,205),(1710,205),(1710,380)],BRN,3,arrow=True); lab(1650,195,'VBAT 7.4 V (to verify at 6.0 V)',ORG)
# ESP-motor -> driver PWM
s.line([(1110,640),(1110,654),(1640,654),(1640,570)],BLU,3,arrow=True); lab(1330,646,'IN1/IN2/IN3 + EN (BLDC)',BLU); s.text(1200,628,'(pin order: check)',12.5,fill=ORG,bold=True,halo=True)
# driver -> motor
s.line([(1770,570),(1770,700)],BLK,5,arrow=True); lab(1778,640,'phases',BLK,'start')
# ESP-motor D0 -> DC motor stage
s.line([(1030,640),(1030,795),(1268,795)],BLU,3,arrow=True); lab(1150,785,'DC PWM (D0)',BLU)
# battery -> DC motor
s.line([(1390,570),(1390,700)],RED,3,arrow=True); lab(1396,606,'5 V (VCC_DC)',RED,'start')
# current sense and battery voltage back to ESP-motor
s.line([(1700,570),(1700,682),(1070,682),(1070,642)],GRN,2.5,arrow=True); lab(1380,679,'CS1, CS2 (current), VCC/11 (supply) to D4, D5, D10',GRN)
# legend
lx,ly=10,985
s.rect(lx,ly,1100,165,fill='#fff',stroke='#999',sw=1.2,rx=6)
s.text(lx+12,ly+20,'Legend',13,bold=True)
items=[(RED,'5 V nets',None),(BRN,'VBAT 7.4 V',None),(BLK,'motor phases / mechanical',None),(BLU,'digital signals',None),(GRN,'analog sense',None),(PUR,'WiFi / ESP-NOW radio',"5 4")]
for i,(c,t,d) in enumerate(items):
    x=lx+14+(i%3)*340; y=ly+42+(i//3)*24
    s.line([(x,y),(x+40,y)],c,3,dash=d); s.text(x+50,y+4,t,12)
s.text(lx+14,ly+104,'Two separate grounds (power bank side, BAT2 side), not connected. Motor side: converter, driver, transistor, ESP-motor GND on the battery minus.',12.5,bold=True)
s.text(lx+14,ly+124,'No wire between the two controllers; they talk by radio (ESP-NOW).  Diode symbol: triangle and bar, bar = cathode.',11,fill='#555')
s.text(lx+14,ly+148,'orange text = not verified against datasheets',12,fill=ORG,bold=True)
s.save(os.path.join(HERE,'..','2026-12-18_block_diagram_photos.svg' if PHOTOS else '2026-12-18_block_diagram.svg'))
