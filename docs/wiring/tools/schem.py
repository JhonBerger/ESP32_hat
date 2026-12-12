import sys, os; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
from common import *
s=S(1800,1200)
s.text(20,32,'Niklas PhD hat and magnet toy car: schematic (2026-12-12)',22,bold=True)
def gnd(x,y):
    s.line([(x,y),(x,y+8)],BLK,2)
    for i,w in enumerate((10,6,2)): s.line([(x-w,y+8+i*4),(x+w,y+8+i*4)],BLK,2)
def res(x,y,horiz=True,c=BLK,dash=None,name='',val='',nx=0,ny=0):
    if horiz: s.rect(x-25,y-7,50,14,stroke=c,sw=2,dash=dash)
    else: s.rect(x-7,y-25,14,50,stroke=c,sw=2,dash=dash)
def cap_cer(x,y,c=BLK):  # vertical, centre y, wires to y-5 / y+5
    s.line([(x-12,y-4),(x+12,y-4)],c,2.5); s.line([(x-12,y+4),(x+12,y+4)],c,2.5)
def cap_el(x,y,c=BLK):   # + plate on top
    s.line([(x-12,y-5),(x+12,y-5)],c,2.5); s.path(f'M{x-12},{y+8} Q{x},{y} {x+12},{y+8}',stroke=c,sw=2.5)
    s.text(x-24,y-6,'+',12,fill=c,bold=True)
def flag(x,y,name,c=BLU,side='L',bold=True):
    if side=='L': s.text(x-6,y+4,name,12,'end',fill=c,bold=bold)
    else: s.text(x+6,y+4,name,12,'start',fill=c,bold=bold)
def box(x,y,w,h): s.rect(x,y,w,h,fill='#fff',stroke=BLK,sw=2)
def lpin(bx,y,num,name,c=BLK,ncol='#555'):
    s.line([(bx-30,y),(bx,y)],c,2); s.text(bx-28,y-3,str(num),9,fill=ncol); s.text(bx+5,y+4,name,11,fill=c if c!=BLK else '#111')
def rpin(bx,y,num,name,c=BLK):
    s.line([(bx,y),(bx+30,y)],c,2); s.text(bx+28,y-3,str(num),9,'end',fill='#555'); s.text(bx-5,y+4,name,11,'end',fill=c if c!=BLK else '#111')
def openend(x,y): s.circ(x,y,3.5,fill='#fff',stroke=BLK,sw=1.5)
# ---- BAT1
s.line([(100,110),(100,170)],RED,2.5)
s.line([(88,170),(112,170)],BLK,2.5); s.line([(94,182),(106,182)],BLK,5)
s.line([(100,182),(100,215)],BLK,2.5); gnd(100,215)
s.text(116,166,'+',14,fill=RED,bold=True); s.text(116,198,'-',16,fill=BLK,bold=True)
s.text(135,150,'BAT1',13,bold=True); s.text(135,166,'battery VARTA 20000 (power bank)',12)
s.text(135,182,'USB-A cable: + = VBUS, - = GND',11,fill='#555')
# rail
s.line([(100,110),(1065,110)],RED,2.5); s.text(200,102,'5V_LED',13,fill=RED,bold=True)
# C1
s.dot(680,110,RED); s.line([(680,110),(680,166)],RED,2.5); cap_el(680,171); s.line([(680,178),(680,215)],BLK,2.5); gnd(680,215)
s.text(646,150,'C1',12,'end',bold=True); s.text(646,164,'1000 \u00b5F / 10 V',11,'end'); s.text(646,178,'(at LED ring input)',10,'end',fill='#555')
# U2
bx,by,bw,bh=340,240,180,370
box(bx,by,bw,bh)
s.text(bx+bw/2,by+bh+16,'',1)
L=[('1',270,'1OE'),('2',310,'1A'),('4',360,'2OE'),('5',400,'2A'),('10',450,'3OE'),('9',490,'3A'),('13',540,'4OE'),('12',580,'4A')]
for n,y,nm in L: lpin(bx,y,n,nm)
s.line([(310,270),(310,276)],BLK,2); gnd(310,276)
flag(310,310,'LED_DATA_3V3',BLU)
for n,y,nm in L[2:]:
    pass
for y in (360,450,540): s.dot(310,y,RED,3); s.text(304,y+4,'5V_LED',11,'end',fill=RED,bold=True)
for y in (400,490,580): gnd(310,y)
for n,y,nm in [('3',310,'1Y'),('6',400,'2Y'),('8',490,'3Y'),('11',580,'4Y')]:
    rpin(bx+bw,y,n,nm)
for y in (400,490,580): openend(bx+bw+33,y); s.text(bx+bw+42,y+4,'open',10,fill='#555')
# VCC / GND
s.line([(430,240),(430,110)],RED,2.5); s.dot(430,110,RED); s.text(436,252,'14',9,fill='#555'); s.text(430,266,'VCC',11,'middle')
s.dot(430,150,RED); s.line([(430,150),(480,150),(480,165)],RED,2.5); cap_cer(480,170); s.line([(480,174),(480,205)],BLK,2.5); gnd(480,205)
s.text(492,166,'C2 100 nF',11)
s.line([(430,610),(430,640)],BLK,2); s.text(436,604,'7',9,fill='#555'); s.text(430,596,'GND',11,'middle'); gnd(430,640)
s.text(bx,688,'U2 level shifter 74AHCT125 (DIP-14)',12,bold=True); s.text(bx,703,'pins 6, 8, 11 open; 4, 10, 13 to 5V_LED; 5, 9, 12 to GND',10.5,fill='#555')
# R1
s.line([(550,310),(570,310)],BLU,2); res(595,310); s.line([(620,310),(720,310)],BLU,2)
s.text(595,296,'R1',12,'middle',bold=True); s.text(595,333,'330 \u03a9',11,'middle')
# LED chain
for i,(x,nm) in enumerate([(720,'LED1'),(870,'LED2'),(1020,'LED36')]):
    box(x,270,90,80); cx=x+45
    s.line([(cx,270),(cx,110)],RED,2.5); s.dot(cx,110,RED)
    s.text(cx,286,'5V',10,'middle'); s.text(cx,342,'GND',10,'middle'); s.text(x+5,314,'DIN',10); s.text(x+85,314,'DOUT',10,'end')
    s.text(cx,300,nm,10.5,'middle',bold=True); s.text(cx,326,'',1)
    s.line([(cx,350),(cx,360)],BLK,2); gnd(cx,360)
s.line([(810,310),(870,310)],BLU,2); s.line([(960,310),(1020,310)],BLU,2,dash='4 3'); s.text(990,302,'... x36',11,'middle',fill='#555')
s.line([(1110,310),(1128,310)],BLU,2); openend(1131,310); s.text(1112,338,'DOUT open',10,fill='#555')
s.text(720,410,'LED1 LED ring WS2812B x36',12,bold=True); s.text(720,425,'36 LEDs in series, 3 packages drawn (1, 2, 36)',10.5,fill='#555')
s.text(720,440,'DIN of LED1 comes from R1',10.5,fill='#555')
# ---- XIAO
xx,xy,xw,xh=1340,230,180,300
box(xx,xy,xw,xh)
Lp=[('1','D0 / GPIO1','LED_DATA_3V3',BLU),('2','D1 / GPIO2','PWM_A',BLU),('3','D2 / GPIO3','free',None),('4','D3 / GPIO4','PWM_B',BLU),('5','D4 / GPIO5','I2C_SDA',GRN),('6','D5 / GPIO6','I2C_SCL',GRN),('7','D6 / GPIO43','free',None)]
for i,(n,nm,net,c) in enumerate(Lp):
    y=260+40*i; lpin(xx,y,n,nm)
    if net=='free': s.text(xx-34,y+4,'free',11,'end',fill='#888',italic=True); openend(xx-30,y)
    else: s.line([(xx-30,y),(xx-34,y)],c,2); flag(xx-30,y,net,c)
Rp=[('14','5V',RED,'5V_CTRL'),('13','GND',None,'GND'),('12','3V3',RED,'3V3 (output)'),('11','D10 / GPIO9',BLU,'VBAT_SENSE'),('10','D9 / GPIO8',BLU,'DRV_EN'),('9','D8 / GPIO7',BLU,'PWM_C'),('8','D7 / GPIO44',None,'free')]
for i,(n,nm,c,net) in enumerate(Rp):
    y=260+40*i; rpin(xx+xw,y,n,nm)
    ex=xx+xw+30
    if net=='GND': gnd(ex,y)
    elif net=='free': openend(ex+3,y); s.text(ex+12,y+4,'free',11,fill='#888',italic=True)
    else: flag(ex,y,net,c if net!='3V3 (output)' else RED,'R')
s.text(xx,xy+xh+18,'U1 controller Seeed XIAO ESP32S3',12,bold=True)
s.text(xx,xy+xh+33,'pin order as on the Seeed wiki',10.5,fill='#555')
# antenna + phone
ax,ay=1430,230
s.line([(ax,ay),(ax,ay-30)],PUR,2.5); s.line([(ax-10,ay-48),(ax,ay-30),(ax+10,ay-48)],PUR,2.5); s.line([(ax-10,ay-48),(ax+10,ay-48)],PUR,2.5)
s.text(ax+16,ay-24,'antenna (on-board)',10,fill=PUR)
s.rect(1630,100,56,96,fill='#fff',stroke=BLK,sw=2,rx=8); s.rect(1636,112,44,66,fill='#dff0ff',stroke=BLK,sw=1); s.circ(1658,187,3.5,fill='#fff')
s.text(1658,226,'phone (browser)',11,'middle',bold=True)
s.path(f'M{ax+8},{ay-52} Q1520,60 1626,128',stroke=PUR,sw=2.2,dash='7 5')
for r in (14,24,34):
    s.path(f'M{ax-r*0.8},{ay-48-r*0.6} A{r},{r} 0 0 1 {ax+r*0.8},{ay-48-r*0.6}',stroke=PUR,sw=1.8,dash='4 3')
s.text(1340,92,'WiFi AP NiklasHat, 192.168.4.1',12,fill=PUR,bold=True)
# notes
s.rect(1130,572,420,168,fill='#f8f8f8',stroke='#888',sw=1.2,rx=4)
s.text(1142,590,'Notes',12,bold=True)
notes=['(1) D1 lets USB-C and the LiPo be connected at the','same time.','(2) The LED ring and 74AHCT125 run from the power bank,','everything else from the LiPo.','(3) Orange = not verified against datasheets.']
for i,t in enumerate(notes[:4]):
    s.text(1142,610+i*18,t,11.5,fill='#222')
s.text(1142,610+4*18,notes[4],11.5,fill=ORG,bold=True)
# pull-ups optional
s.text(1580,580,'optional, only if the module has no pull-ups:',10.5,fill='#555')
s.line([(1610,612),(1690,612)],ORG,1.8,dash='5 3'); s.text(1650,603,'3V3',11,'middle',fill=RED,bold=True)
for x,nm,net in ((1610,'R4','I2C_SDA'),(1690,'R5','I2C_SCL')):
    s.line([(x,612),(x,630)],ORG,1.8,dash='5 3'); res(x,655,False,ORG,'4 3'); s.line([(x,680),(x,712)],ORG,1.8,dash='5 3')
    s.text(x,728,net,11,'middle',fill=GRN,bold=True); s.text(x+12,650,nm,11,fill=ORG,bold=True); s.text(x+12,664,'4.7 k\u03a9',10,fill=ORG)
s.dot(1650,612,ORG,3)
# ---- BAT2 + SW1
s.line([(110,812),(110,760),(160,760)],BRN,2.5); s.dot(110,760,BRN)
s.circ(160,760,3.5,fill='#fff'); s.line([(160,760),(205,742)],BLK,2.5); s.circ(220,760,3.5,fill='#fff'); s.line([(224,760),(330,760)],BRN,2.5)
s.text(190,728,'SW1 power switch',11,'middle',bold=True)
for y,w,t in ((812,13,2.5),(822,7,5),(838,13,2.5),(848,7,5)): s.line([(110-w,y),(110+w,y)],BLK,t)
s.line([(110,848),(110,880)],BLK,2.5); gnd(110,880)
s.text(126,806,'+',14,fill=RED,bold=True); s.text(126,862,'-',16,bold=True)
s.text(140,806,'BAT2 battery LiPo 2S',12,bold=True); s.text(140,822,'7.4 V 300 mAh Gens ace',11); s.text(140,838,'JST-SYP, 8.4 V full',11,fill='#555')
s.line([(330,760),(1010,760)],BRN,2.5); s.text(400,752,'VBAT (7.4 V, 8.4 V full)',12,fill=BRN,bold=True)
# ---- U3
bx,by=360,800; box(bx,by,160,120)
lpin(bx,830,'','VIN'); lpin(bx,890,'','GND'); rpin(bx+160,830,'','VOUT'); rpin(bx+160,890,'','SHDN')
s.dot(330,760,BRN); s.line([(330,760),(330,830),(360,830)],BRN,2.5)
s.line([(330,890),(360,890)],BLK,2); s.dot(330,890,BLK,0.1); gnd(330,890)
# D1 Schottky diode between regulator VOUT and the XIAO 5V pin (anode at regulator)
s.line([(520,830),(570,830)],RED,2.5); s.text(530,822,'5V_REG',11,fill=RED,bold=True)
s.path('M570,818 L570,842 L600,830 Z',fill='#fff',stroke=BLK,sw=2); s.line([(602,818),(602,842)],BLK,2.5)
s.line([(602,830),(650,830)],RED,2.5); flag(650,830,'5V_CTRL',RED,'R')
s.text(600,788,'D1 Schottky diode 1N5817',11,'middle',bold=True)
s.text(524,862,'Seeed: external 5 V on the 5V pin needs a diode',10.5,fill='#555')
s.line([(520,890),(550,890)],BLK,2); openend(553,890); s.text(562,894,'SHDN open = enabled (100 k\u03a9 pull-up, Pololu)',11,fill=BLK,bold=True)
s.text(bx,938,'U3 voltage regulator Pololu D24V5F5',12,bold=True)
s.text(bx,953,'VIN = VBAT, VOUT = 5 V',10.5,fill='#555')
s.text(bx,970,'no reverse-polarity protection',11,fill=ORG,bold=True)
s.text(600,985,'VBAT sense: VCC/11 of U4, 8.4 V -> 0.76 V at the ADC',11.5,fill=BLK,bold=True)
# ---- U4 (header order as in the SimpleFOC docs)
bx=1010; box(bx,775,170,300)
hdr=['GND','GND','EN','IN3','IN2','IN1','3.3V (out, 20 mA)','CS3','CS2','CS1','VCC/11']
for i,nm in enumerate(hdr):
    y=795+26*i; lpin(bx,y,'',nm)
    if nm=='GND': gnd(980,y)
    elif nm=='EN': flag(980,y,'DRV_EN',BLU)
    elif nm=='IN3': flag(980,y,'PWM_C',BLU)
    elif nm=='IN2': flag(980,y,'PWM_B',BLU)
    elif nm=='IN1': flag(980,y,'PWM_A',BLU)
    elif nm.startswith('3.3V') or nm.startswith('CS'):
        openend(977,y); s.text(970,y+4,'not connected',10,'end',fill='#888',italic=True)
    else:
        s.dot(960,y,BLU,3); s.line([(960,y),(980,y)],BLU,2); flag(954,y,'VBAT_SENSE',BLU)
        s.line([(960,y),(960,y+30)],BLU,2); cap_cer(960,y+34); s.line([(960,y+38),(960,y+62)],BLK,2); gnd(960,y+62)
        s.text(948,y+40,'C3 100 nF',11,'end',bold=True)
# power terminals + / - on the top edge
s.line([(980,760),(1060,760)],BRN,2.5); s.line([(1060,760),(1060,775)],BRN,2.5)
s.text(1066,771,'+',13,fill=RED,bold=True)
s.line([(1120,775),(1120,752)],BLK,2)
for i,w in enumerate((10,6,2)): s.line([(1120-w,752-i*4),(1120+w,752-i*4)],BLK,2)
s.text(1128,771,'-',15,bold=True)
for y,nm in ((853,'M1'),(901,'M2'),(949,'M3')): rpin(bx+170,y,'',nm)
s.text(bx,1092,'U4 motor driver SimpleFOC Mini v2.3 (DRV8316)',12,bold=True)
s.text(bx,1107,'physical pin order on the board: check',11,fill=ORG,bold=True)
s.text(bx,1122,'supply 5-35 V (GitHub) or 8-35 V (docs):',11,fill=ORG,bold=True)
s.text(bx,1137,'2S LiPo gives 6.0-8.4 V',11,fill=ORG,bold=True)
# ---- M1
mx,my=1340,901
for y,nm in ((853,'M1'),(901,'M2'),(949,'M3')):
    s.line([(1210,y),(1262,y)],BLK,2); openend(1265,y); s.text(1236,y-5,nm,11,'middle',fill='#555')
s.circ(mx,my,62,fill='#fff',stroke=BLK,sw=2.5); s.text(mx+8,my+12,'M',34,'middle',bold=True)
for y in (853,901,949):
    import math; dx=math.sqrt(62**2-(y-my)**2); s.line([(1268,y),(mx-dx,y)],BLK,2)
s.text(mx,my+88,'M1 motor HT2205 gimbal',12,'middle',bold=True); s.text(mx,my+103,'3 phases M1, M2, M3',10.5,'middle',fill='#555')
# ---- U5
bx=1600; box(bx,785,160,250)
for y,nm in ((810,'VCC'),(860,'GND'),(910,'SDA'),(960,'SCL'),(1010,'DIR')): lpin(bx,y,'',nm)
flag(1570,810,'3V3',RED); gnd(1570,860); flag(1570,910,'I2C_SDA',GRN); flag(1570,960,'I2C_SCL',GRN); gnd(1570,1010)
s.text(1760,1056,'U5 encoder AS5600 module',12,'end',bold=True); s.text(1760,1071,'diametral magnet on the motor shaft',10.5,'end',fill='#555')
s.text(1760,1090,'I2C pull-ups usually on the module, check;',10.5,'end',fill=ORG,bold=True); s.text(1760,1104,'add 4.7 k\u03a9 to 3V3 if missing (R4, R5 above)',10.5,'end',fill=ORG,bold=True)
# ---- legend
lx,ly=40,1010
s.rect(lx,ly,400,170,fill='#fff',stroke='#999',sw=1.2,rx=5); s.text(lx+10,ly+20,'Legend',13,bold=True)
for i,(c,t,d) in enumerate([(RED,'5 V nets',None),(BRN,'VBAT 7.4 V',None),(BLK,'GND',None),(BLU,'digital signals',None),(GRN,'I2C',None),(PUR,'WiFi',"6 4")]):
    x=lx+12+(i%2)*190; y=ly+42+(i//2)*22
    s.line([(x,y),(x+36,y)],c,3,dash=d); s.text(x+44,y+4,t,12)
s.text(lx+12,ly+116,'orange text = not verified against datasheets',11.5,fill=ORG,bold=True)
s.text(lx+12,ly+134,'resistors: IEC box; electrolytic: curved plate and +;',10.5,fill='#555'); s.text(lx+12,ly+149,'ceramic: two straight plates; open circle = open pin',10.5,fill='#555')
# ---- star point
sx,sy=560,1090
s.dot(sx,sy,BLK,6); s.text(sx,sy+62,'common GND star point',13,'middle',bold=True); s.text(sx,sy+78,'(power bank - and LiPo - tied together)',12,'middle',bold=True)
for k,t in enumerate(['BAT1 - (power bank)','BAT2 - (LiPo)','U1, U5 GND','U2, C1, C2, LED1..36 GND','U3, U4, M1 return, C3','all GND symbols = this net']):
    ey=1030+k*20; ex=700
    s.line([(sx,sy),(ex,ey)],BLK,1.5); s.text(ex+6,ey+4,t,11)
s.save(os.path.join(HERE,'..','2026-12-12_schematic.svg'))
