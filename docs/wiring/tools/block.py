import sys, os, base64, io; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
MODE=sys.argv[1] if len(sys.argv)>1 else 'plain'   # plain | photos | thumbs
IMG=os.path.join(HERE,'..','..','report','img')
from common import *
s=S(1600,1000)
s.text(20,32,'Niklas PhD hat and magnet toy car: block diagram (2026-12-12)',22,bold=True)
# zones
s.rect(10,60,490,900,fill='#e8f1fb',stroke='#7aa6d6',sw=2,rx=14,dash='8 5')
s.text(25,84,'under the hat plate',16,bold=True,fill='#2a5d9a')
s.rect(715,60,880,900,fill='#fdf1e0',stroke='#d9a25c',sw=2,rx=14,dash='8 5')
s.text(730,84,'hat base / centre',16,bold=True,fill='#9a5d12')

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
def ill_dip(cx,cy):
    s.rect(cx-40,cy-16,80,32,fill='#222',stroke='#000',rx=2)
    s.path(f'M{cx-40},{cy-5} a5,5 0 0 1 0,10',stroke='#aaa',sw=1.2)
    for i in range(7):
        x=cx-34+i*11.5; s.rect(x-2,cy-24,4,8,fill='#bbb',stroke='none'); s.rect(x-2,cy+16,4,8,fill='#bbb',stroke='none')
    s.text(cx,cy+4,'74AHCT125',9,'middle',fill='#ddd')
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
    for nm,f in [('bank',ill_bank),('lipo',ill_lipo),('reg',ill_reg),('xiao',ill_xiao),('driver',ill_driver),('motor',ill_motor),('enc',ill_enc),('dip',ill_dip),('ring',ill_ring),('phone',ill_phone)]:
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
ph={'lipo':'battery.jpg','driver':'simplefocmini.jpg','enc':'encoder.jpg'} if PHOTOS else {}
def pick(k,f): return photo(ph[k]) if k in ph else f
def blk(x,y,w,h,l1,l2,l3,k,f):
    block(x,y,w,h,l1,l2,l3,pick(k,f))
    if PHOTOS and k not in ph: tag(x,y,w)
blk(70,110,W,H,'battery','VARTA 20000 (power bank)','5 V via USB-A cable','bank',ill_bank)
blk(70,410,W,H,'level shifter','74AHCT125 (DIP-14)','"LED box", with R1 330 \u03a9','dip',ill_dip)
blk(70,710,W,H,'LED ring','WS2812B x36',None,'ring',ill_ring)
blk(520,100,180,190,'phone','(browser)',None,'phone',ill_phone)
blk(480,430,220,260,'controller','Seeed XIAO ESP32S3',None,'xiao',ill_xiao)
blk(800,110,W,H,'battery','LiPo 2S 7.4 V 300 mAh Gens ace','switch SW1 in + line','lipo',ill_lipo)
blk(800,380,W,H,'voltage regulator','Pololu D24V5F5',None,'reg',ill_reg)
blk(1060,380,W,H,'motor driver','SimpleFOC Mini v2.3 (DRV8316)',None,'driver',ill_driver)
blk(1370,380,220,H,'motor','HT2205 gimbal','3 phases','motor',ill_motor)
blk(1370,680,220,H,'encoder','AS5600 (module)','magnet on the motor shaft','enc',ill_enc)
# XIAO extras
s.text(610,646,'',1)
s.rect(488,552,204,44,fill='#fff7e6',stroke=ORG,sw=1.2,rx=6,dash='4 3')
s.text(590,567,'location to decide',11,'middle',fill=ORG,bold=True)
s.text(590,582,'(short wires to driver preferred)',10.5,'middle',fill=ORG)
# antenna and waves
ax,ay=590,430
s.line([(ax,ay),(ax,ay-24)],PUR,2.5); s.line([(ax-9,ay-38),(ax,ay-24),(ax+9,ay-38)],PUR,2.5)
for r in (22,36,50):
    s.path(f'M{ax-r*0.7},{ay-24-r*0.7} A{r},{r} 0 0 1 {ax+r*0.7},{ay-24-r*0.7}',stroke=PUR,sw=2,dash='5 4')
s.text(610,328,'WiFi AP NiklasHat, 192.168.4.1',12,'middle',fill=PUR,bold=True,halo=True)
# arrows
def lab(x,y,t,c=BLK,anchor='middle',rot=None): s.text(x,y,t,12.5,anchor,fill=c,bold=True,halo=True,rot=rot)
# bank -> shifter
s.line([(170,300),(170,410)],RED,3,arrow=True); lab(176,360,'5 V',RED,'start')
# bank -> ring
s.line([(70,210),(45,210),(45,810),(70,810)],RED,3,arrow=True); lab(34,520,'5 V',RED,rot=-90)
# shifter -> ring
s.line([(170,600),(170,710)],BLU,3,arrow=True); lab(176,650,'LED data 5 V',BLU,'start'); lab(176,666,'(via R1 330 \u03a9)',BLU,'start')
# XIAO -> shifter
s.line([(480,505),(310,505)],BLU,3,arrow=True); lab(395,495,'LED data 3.3 V (D0)',BLU)
# reg -> D1 -> XIAO
s.line([(800,505),(765,505)],RED,3); s.path('M765,496 L765,514 L741,505 Z',fill='#fff',stroke=BLK,sw=2); s.line([(739,495),(739,515)],BLK,2.5)
s.line([(739,505),(700,505)],RED,3,arrow=True); lab(750,482,'D1 1N5817',BLK); lab(750,530,'5 V',RED)
# lipo -> reg, driver
s.line([(920,300),(920,380)],BRN,3,arrow=True); lab(926,345,'7.4 V',BRN,'start')
s.line([(1040,205),(1180,205),(1180,380)],BRN,3,arrow=True); lab(1110,195,'7.4 V (VBAT)',BRN)
# XIAO -> driver PWM
s.line([(640,690),(640,710),(1180,710),(1180,580)],BLU,3,arrow=True); lab(860,700,'PWM A/B/C + EN',BLU); s.text(930,704,'(pin order: check)',12.5,fill=ORG,bold=True)
# driver -> motor
s.line([(1300,480),(1370,480)],BLK,5,arrow=True); lab(1335,466,'phases',BLK); 
# motor -> encoder
s.line([(1480,580),(1480,680)],'#888' and BLK,2,dash='4 3',arrow=True); lab(1486,636,'magnet on shaft',BLK,'start')
# I2C
s.line([(560,690),(560,785),(1370,785)],GRN,3,arrow=True); lab(950,775,'I2C (SDA, SCL), 3.3 V',GRN)
# vbat sense
s.line([(1180,380),(1180,330),(1640,330)],'#fff',0) if False else None
# phone arrow label
# legend
lx,ly=740,806
s.rect(lx,ly,560,150,fill='#fff',stroke='#999',sw=1.2,rx=6)
s.text(lx+12,ly+20,'Legend',13,bold=True)
items=[(RED,'5 V nets',None),(BRN,'VBAT 7.4 V',None),(BLK,'GND / motor phases',None),(BLU,'digital signals',None),(GRN,'I2C',None),(PUR,'WiFi',"5 4")]
for i,(c,t,d) in enumerate(items):
    x=lx+14+(i%2)*270; y=ly+40+(i//2)*22
    s.line([(x,y),(x+40,y)],c,3,dash=d); s.text(x+50,y+4,t,12)
s.text(lx+14,ly+140,'orange text = not verified against datasheets',12,fill=ORG,bold=True)
s.text(lx+14,ly+122,'Common GND: power bank - and LiPo - are tied together (not drawn here)',11,fill='#555')
s.save(os.path.join(HERE,'..','2026-12-12_block_diagram_photos.svg' if PHOTOS else '2026-12-12_block_diagram.svg'))
