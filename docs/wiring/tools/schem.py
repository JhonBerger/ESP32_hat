import sys, os; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
from common import *
s=S(1800,1880)
s.text(20,32,'Niklas PhD hat and magnet toy car: schematic (2026-12-18, two controllers, DC and BLDC drive)',22,bold=True)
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
# ---- frames
s.rect(10,50,1780,700,fill='#eef5fc',stroke='#7aa6d6',sw=2,rx=14,dash='8 5')
s.text(25,76,'ESP-LEDs: control box under the hat plate',16,bold=True,fill='#2a5d9a')
s.rect(10,770,1780,1090,fill='#fff6e9',stroke='#d9a25c',sw=2,rx=14,dash='8 5')
s.text(25,796,'ESP-motor: hat base, next to the driver',16,bold=True,fill='#9a5d12')
def antenna(x,y,d,c=PUR):  # d=-1 antenna points up, +1 down; (x,y) on the board edge
    s.line([(x,y),(x,y+d*30)],c,2.5)
    s.line([(x-10,y+d*48),(x,y+d*30),(x+10,y+d*48)],c,2.5); s.line([(x-10,y+d*48),(x+10,y+d*48)],c,2.5)
    for r in (14,24,34):
        s.path(f'M{x-r*0.8},{y+d*(48+0.6*r)} A{r},{r} 0 0 {1 if d<0 else 0} {x+r*0.8},{y+d*(48+0.6*r)}',stroke=c,sw=1.8,dash='4 3')
# ================= PART A: ESP-LEDs =================
# ---- BAT1
s.line([(100,110),(100,170)],RED,2.5)
s.line([(88,170),(112,170)],BLK,2.5); s.line([(94,182),(106,182)],BLK,5)
s.line([(100,182),(100,215)],BLK,2.5); gnd(100,215)
s.text(116,166,'+',14,fill=RED,bold=True); s.text(116,198,'-',16,fill=BLK,bold=True)
s.text(135,150,'BAT1',13,bold=True); s.text(135,166,'battery VARTA 20000 (power bank)',12)
s.text(135,182,'USB-A cable: + = VBUS, - = GND',11,fill='#555')
s.text(118,236,'GND_LED',11,fill='#555',bold=True)
# rail 5V_BANK, continues as 5V_XIAO behind D2
s.line([(100,110),(1190,110)],RED,2.5); s.text(200,102,'5V_BANK',13,fill=RED,bold=True)
# D2 (horizontal, anode left)
s.path('M1190,98 L1190,122 L1220,110 Z',fill='#fff',stroke=BLK,sw=2); s.line([(1222,98),(1222,122)],BLK,2.5)
s.line([(1222,110),(1600,110),(1600,280)],RED,2.5); s.line([(1550,280),(1600,280)],RED,2.5)
s.text(1300,102,'5V_XIAO',13,fill=RED,bold=True)
s.text(1205,88,'D2 Schottky diode 1N5819',11,'middle',bold=True)
s.text(1205,142,'keeps USB-C from feeding the',10.5,'middle',fill='#555'); s.text(1205,156,'power bank while flashing',10.5,'middle',fill='#555')
# C1 (on the board)
s.dot(600,110,RED); s.line([(600,110),(600,166)],RED,2.5); cap_el(600,171); s.line([(600,178),(600,215)],BLK,2.5); gnd(600,215)
s.text(614,150,'C1 1000 \u00b5F / 10 V',11,bold=True); s.text(614,196,'(on the board)',10,fill='#555')
# U2 SN74HCT14N, pins regrouped: inputs left, outputs right (pin 2 on the left to show the bridge 1Y -> 2A)
bx,by,bw,bh=340,210,180,330
box(bx,by,bw,bh)
for n,y,nm in [('1',245,'1A'),('2',277,'1Y'),('3',310,'2A'),('5',360,'3A'),('9',405,'4A'),('11',450,'5A'),('13',495,'6A')]: lpin(bx,y,n,nm)
flag(310,245,'LED_DATA_3V3',BLU)
s.line([(310,277),(285,277),(285,310),(310,310)],BLU,2); s.dot(285,293,BLU,3)
s.text(278,296,'bridge',10,'end',fill='#555')
for y in (360,405,450,495): gnd(310,y); s.text(304,y-4,'GND_LED',9,'end',fill='#555')
for n,y,nm in [('4',310,'2Y'),('6',360,'3Y'),('8',405,'4Y'),('10',450,'5Y'),('12',495,'6Y')]: rpin(bx+bw,y,n,nm)
for y in (360,405,450,495): openend(bx+bw+33,y); s.text(bx+bw+42,y+4,'open',10,fill='#555')
s.line([(430,210),(430,110)],RED,2.5); s.dot(430,110,RED); s.text(436,222,'14',9,fill='#555'); s.text(430,238,'VCC',11,'middle')
s.dot(430,150,RED); s.line([(430,150),(480,150),(480,165)],RED,2.5); cap_cer(480,170); s.line([(480,174),(480,205)],BLK,2.5); gnd(480,205)
s.text(500,164,'C2 100 nF',11,bold=True); s.text(500,178,'(pin 14 to 7)',10,fill='#555')
s.line([(430,540),(430,570)],BLK,2); s.text(436,534,'7',9,fill='#555'); s.text(430,526,'GND',11,'middle'); gnd(430,570)
s.text(bx,625,'U2 Schmitt-trigger inverter SN74HCT14N (DIP-14), used as level shifter',12,bold=True)
s.text(bx,642,'two inverters in series (1A -> 1Y -> 2A -> 2Y), so the signal is not inverted overall',10.5,fill='#555')
s.text(bx,657,'unused inputs 5, 9, 11, 13 to GND_LED; outputs 6, 8, 10, 12 open; pin numbers as on the DIP-14',10.5,fill='#555')
# R1
s.line([(550,310),(570,310)],BLU,2); res(595,310); s.line([(620,310),(760,310)],BLU,2)
s.text(595,296,'R1',12,'middle',bold=True); s.text(595,333,'330 \u03a9',11,'middle')
# LED chain
for i,(x,nm) in enumerate([(760,'LED1'),(910,'LED2'),(1060,'LED38')]):
    box(x,270,90,80); cx=x+45
    s.line([(cx,270),(cx,110)],RED,2.5); s.dot(cx,110,RED)
    s.text(cx,286,'5V',10,'middle'); s.text(cx,342,'GND',10,'middle'); s.text(x+5,314,'DIN',10); s.text(x+85,314,'DOUT',10,'end')
    s.text(cx,300,nm,10.5,'middle',bold=True)
    s.line([(cx,350),(cx,360)],BLK,2); gnd(cx,360)
s.line([(850,310),(910,310)],BLU,2); s.line([(1000,310),(1060,310)],BLU,2,dash='4 3'); s.text(1030,302,'... x38',11,'middle',fill='#555')
s.line([(1150,310),(1168,310)],BLU,2); openend(1171,310); s.text(1152,338,'DOUT open',10,fill='#555')
s.text(760,410,'LED1..LED38 LED ring WS2812B x38',12,bold=True); s.text(760,425,'38 LEDs in series, 3 packages drawn (1, 2, 38)',10.5,fill='#555')
s.text(760,440,'DIN of LED1 comes from R1',10.5,fill='#555')
s.text(760,455,'ring cable colours: red = 5 V, green = DIN, white = GND',10.5,fill='#555')
# ---- U6 ESP-LEDs
xx,xy,xw,xh=1340,250,180,200
box(xx,xy,xw,xh)
lpin(xx,280,'2','D1 / GPIO2'); s.line([(xx-30,280),(xx-34,280)],BLU,2); flag(xx-30,280,'LED_DATA_3V3',BLU)
rpin(xx+xw,280,'14','5V'); rpin(xx+xw,320,'13','GND'); rpin(xx+xw,360,'12','3V3')
gnd(1550,320); s.text(1560,310,'GND_LED',11,fill='#555',bold=True); openend(1553,360); s.text(1562,364,'3V3, not used',10.5,fill='#888',italic=True)
s.text(xx+90,420,'all other pins free',11,'middle',fill='#888',italic=True)
s.text(xx,222,'U6 controller Seeed XIAO ESP32S3',12,bold=True); s.text(xx,238,'= ESP-LEDs',12,bold=True)
antenna(1430,450,1); s.text(1414,478,'antenna (on-board)',10,'end',fill=PUR)
# phone
s.rect(1700,500,56,96,fill='#fff',stroke=BLK,sw=2,rx=8); s.rect(1706,512,44,66,fill='#dff0ff',stroke=BLK,sw=1); s.circ(1728,587,3.5,fill='#fff')
s.text(1728,616,'phone (browser)',11,'middle',bold=True)
s.path('M1457,518 Q1580,520 1696,545',stroke=PUR,sw=2.2,dash='7 5')
s.text(1578,500,'WiFi AP ESP-NM, 192.168.4.1',12,'middle',fill=PUR,bold=True,halo=True)
# ESP-NOW radio link U6 <-> U1
s.line([(1430,545),(1430,822)],PUR,2.5,dash='7 5')
s.text(1442,650,'ESP-NOW, channel 1 (radio, no wire)',12,fill=PUR,bold=True)
s.text(1442,668,'drive commands every 100 ms ->',11,fill=PUR); s.text(1442,684,'<- status every 200 ms',11,fill=PUR)
# notes
s.rect(900,560,470,150,fill='#f8f8f8',stroke='#888',sw=1.2,rx=4)
s.text(912,578,'Notes',12,bold=True)
for i,t in enumerate(['(1) D2 keeps USB-C from feeding the power bank while flashing','ESP-LEDs. ESP-motor on the bench: USB-C; in the car: U3 from VBAT.','(2) ESP-LEDs and the ring run from the power bank. The drives run','from the 7.4 V battery BAT2 (DC motor via the 5 V converter U5).']):
    s.text(912,598+i*17,t,11.5)
s.text(912,598+4*17+4,'(3) Orange = not verified against datasheets.',11.5,fill=ORG,bold=True)
s.text(25,735,'all ground symbols in this frame = net GND_LED (power bank)',11,fill='#555',italic=True)
s.add('<g transform="translate(0,680)">')
# ---- XIAO
xx,xy,xw,xh=1340,230,180,300
box(xx,xy,xw,xh)
Lp=[('1','D0 / GPIO1','DC_PWM',BLU),('2','D1 / GPIO2','VBAT_SENSE',GRN),('3','D2 / GPIO3','free (strapping)',None),('4','D3 / GPIO4','free',None),('5','D4 / GPIO5','CS1',GRN),('6','D5 / GPIO6','CS2',GRN),('7','D6 / GPIO43','free',None)]
for i,(n,nm,net,c) in enumerate(Lp):
    y=260+40*i; lpin(xx,y,n,nm)
    if net.startswith('free'): s.text(xx-42,y+4,net,11,'end',fill='#888',italic=True); openend(xx-30,y)
    else: s.line([(xx-30,y),(xx-34,y)],c,2); flag(xx-30,y,net,c)
Rp=[('14','5V',RED,'5V_CTRL'),('13','GND',None,'GND'),('12','3V3',RED,'3V3 (output), not used'),('11','D10 / GPIO9',BLU,'EN'),('10','D9 / GPIO8',BLU,'IN3'),('9','D8 / GPIO7',BLU,'IN2'),('8','D7 / GPIO44',BLU,'IN1')]
for i,(n,nm,c,net) in enumerate(Rp):
    y=260+40*i; rpin(xx+xw,y,n,nm)
    ex=xx+xw+30
    if net=='GND': gnd(ex,y)
    elif net=='free': openend(ex+3,y); s.text(ex+12,y+4,'free',11,fill='#888',italic=True)
    elif net.startswith('3V3'): openend(ex+3,y); s.text(ex+12,y+4,net,10.5,fill='#888',italic=True)
    elif net=='EN':
        s.line([(ex,y),(ex+90,y)],c,2); s.dot(ex+90,y,c,3); s.text(ex+6,y-7,'EN',11,fill=c,bold=True)
        s.line([(ex+90,y),(ex+90,y+10)],c,2); res(ex+90,y+35,False); s.line([(ex+90,y+60),(ex+90,y+68)],BLK,2); gnd(ex+90,y+68)
        s.text(ex+104,y+32,'R3 10 kΩ',11,bold=True); s.text(ex+104,y+46,'EN pull-down',10,fill='#555')
    else: flag(ex,y,net,c if net!='5V_CTRL' else RED,'R')
s.text(xx,xy+xh+18,'U1 controller Seeed XIAO ESP32S3 = ESP-motor',12,bold=True)
s.text(xx,xy+xh+33,'pin order as on the Seeed wiki; D7..D10 = IN1, IN2, IN3, EN',10.5,fill='#555')
s.text(xx,xy+xh+50,'GPIO21: on-board LED,',10.5,fill='#555'); s.text(xx,xy+xh+63,'on while the radio link is alive',10.5,fill='#555')
antenna(1430,230,-1); s.text(1446,206,'antenna (on-board)',10,fill=PUR)
# ---- BAT2 + SW1
s.line([(110,812),(110,760),(160,760)],BRN,2.5); s.dot(110,760,BRN)
s.circ(160,760,3.5,fill='#fff'); s.line([(160,760),(205,742)],BLK,2.5); s.circ(220,760,3.5,fill='#fff'); s.line([(224,760),(330,760)],BRN,2.5)
s.text(190,728,'SW1 power switch',11,'middle',bold=True)
for y,w,t_ in ((812,13,2.5),(822,7,5),(838,13,2.5),(848,7,5)): s.line([(110-w,y),(110+w,y)],BLK,t_)
s.line([(110,848),(110,880)],BLK,2.5); gnd(110,880)
s.text(126,806,'+',14,fill=RED,bold=True); s.text(126,862,'-',16,bold=True)
s.text(140,806,'BAT2 battery LiPo 2S',12,bold=True); s.text(140,822,'7.4 V 300 mAh Gens ace',11); s.text(140,838,'6.0 V empty, 8.4 V full',11,fill='#555')
s.text(140,854,'JST-SYP',11,fill='#555')
s.line([(330,760),(1010,760)],BRN,2.5); s.text(400,752,'VBAT (7.4 V nominal)',12,fill=BRN,bold=True)
# ---- U5 step-down converter (DC motor link)
bx,by=360,800; box(bx,by,160,120)
lpin(bx,830,'','VIN'); lpin(bx,890,'','GND'); rpin(bx+160,830,'','VOUT'); rpin(bx+160,890,'','GND')
s.dot(330,760,BRN); s.line([(330,760),(330,830),(360,830)],BRN,2.5)
s.line([(330,890),(360,890)],BLK,2); s.dot(330,890,BLK,0.1); gnd(330,890)
s.line([(550,890),(560,890)],BLK,2); gnd(560,890)
s.line([(520,830),(570,830)],RED,2.5); flag(570,830,'VCC_DC',RED,'R'); s.text(530,822,'5 V',11,fill=RED,bold=True)
s.text(524,862,'output 5 V = DC link of the DC motor only',10.5,fill='#555')
s.text(bx,938,'U5 step-down converter 7.4 V -> 5 V',12,bold=True)
s.text(bx,953,'model to confirm',11,fill=ORG,bold=True)
s.text(bx,968,'input must work down to 6.0 V (empty battery)',10.5,fill=ORG,bold=True)
s.text(bx,983,'option: DC motor on VBAT, duty capped at 5/7.4 = 68 %,',10.5,fill=ORG,bold=True)
s.text(bx,996,'then U5 is not needed',10.5,fill=ORG,bold=True)
s.text(560,784,'V sense: VCC/11 of U4, 7.4 V -> 0.67 V at the ADC (8.4 V -> 0.76 V)',11.5,fill=BLK,bold=True)
# ---- U3 regulator for the ESP-motor (proposal)
s.line([(300,760),(300,1050),(360,1050)],BRN,2.5); s.dot(300,760,BRN)
bx,by=360,1030; box(bx,by,160,80)
lpin(bx,1050,'','VIN'); lpin(bx,1090,'','GND'); rpin(bx+160,1050,'','VOUT'); rpin(bx+160,1090,'','SHDN')
s.line([(330,1090),(360,1090)],BLK,2); gnd(330,1090)
s.line([(520,1050),(570,1050)],RED,2.5); s.text(522,1074,'5V_REG',11,fill=RED,bold=True)
s.path('M570,1038 L570,1062 L600,1050 Z',fill='#fff',stroke=BLK,sw=2); s.line([(602,1038),(602,1062)],BLK,2.5)
s.line([(602,1050),(650,1050)],RED,2.5); flag(650,1050,'5V_CTRL',RED,'R')
s.text(610,1026,'D1 Schottky diode 1N5817',11,'middle',bold=True)
s.line([(520,1090),(550,1090)],BLK,2); openend(553,1090); s.text(562,1094,'SHDN open = enabled (100 k\u03a9 pull-up, Pololu)',11,fill=BLK,bold=True)
s.text(bx,1126,'U3 regulator Pololu D24V5F5, ESP-motor supply',12,bold=True)
s.text(bx,1141,'proposed; D24V5F5 needs VIN >= 5.1 V, fine down to 6.0 V',10.5,fill=ORG,bold=True)
s.text(bx,1155,'no reverse-polarity protection',10.5,fill=ORG,bold=True)
# ---- U4 (header order as in the SimpleFOC docs)
bx=1010; box(bx,775,170,300)
hdr=['GND','GND','EN','IN3','IN2','IN1','3.3V (out, 20 mA)','CS3','CS2','CS1','VCC/11']
for i,nm in enumerate(hdr):
    y=795+26*i; lpin(bx,y,'',nm)
    if nm=='GND': gnd(980,y)
    elif nm in ('EN','IN3','IN2','IN1'): flag(980,y,nm,BLU)
    elif nm in ('CS2','CS1'): flag(980,y,nm,GRN)
    elif nm.startswith('3.3V') or nm=='CS3':
        openend(977,y); s.text(970,y+4,'not connected',10,'end',fill='#888',italic=True)
    else:
        s.dot(960,y,GRN,3); s.line([(960,y),(980,y)],GRN,2); flag(954,y,'VBAT_SENSE',GRN)
        s.line([(960,y),(960,y+30)],GRN,2); cap_cer(960,y+34); s.line([(960,y+38),(960,y+62)],BLK,2); gnd(960,y+62)
        s.text(948,y+40,'C3 100 nF',11,'end',bold=True)
# power terminals + / - on the top edge
s.line([(980,760),(1060,760)],BRN,2.5); s.line([(1060,760),(1060,775)],BRN,2.5)
s.text(1066,771,'+',13,fill=RED,bold=True)
s.line([(1120,775),(1120,752)],BLK,2)
for i,w in enumerate((10,6,2)): s.line([(1120-w,752-i*4),(1120+w,752-i*4)],BLK,2)
s.text(1128,771,'-',15,bold=True)
# rail continues to the DC motor branch
s.dot(1060,760,BRN); s.line([(1060,760),(1060,700),(1200,700)],BRN,2.5)
s.line([(1560,720),(1600,720),(1600,820)],RED,2.5); flag(1560,720,'VCC_DC',RED,'L')
# C4 220 uF across the + and - terminals (+ plate at the rail)
s.dot(1200,700,BRN); s.line([(1200,700),(1200,662)],BRN,2.5)
s.line([(1188,658),(1212,658)],BLK,2.5); s.path('M1188,642 Q1200,650 1212,642',stroke=BLK,sw=2.5)
s.text(1176,672,'+',12,bold=True,fill=RED)
s.line([(1200,642),(1200,626)],BLK,2.5)
for i,w in enumerate((10,6,2)): s.line([(1200-w,626-i*4),(1200+w,626-i*4)],BLK,2)
s.text(1214,656,'C4 220 \u00b5F / 16 V or more',11,bold=True); s.text(1214,670,'across + and -, close to U4',10,fill='#555')
for y,nm in ((853,'M1'),(901,'M2'),(949,'M3')): rpin(bx+170,y,'',nm)
s.text(bx,1092,'U4 motor driver SimpleFOC Mini v2.3 (DRV8316)',12,bold=True)
s.text(bx,1107,'physical pin order on the board: check',11,fill=ORG,bold=True)
s.text(bx,1122,'supply 5-35 V (docs main page, chip 4.5-35 V)',11,fill=ORG,bold=True)
s.text(bx,1137,'or 8-35 V (v2.3 page); 6.0-8.4 V from BAT2',11,fill=ORG,bold=True)
s.text(bx,1152,'to verify on the bench at 6.0 V',11,fill=ORG,bold=True)
s.text(bx,1167,'CS3 and 3.3V open',11,fill='#555')
# ---- M1 BLDC
mx,my=1340,901
for y,nm in ((853,'M1'),(901,'M2'),(949,'M3')):
    s.line([(1210,y),(1262,y)],BLK,2); openend(1265,y); s.text(1236,y-5,nm,11,'middle',fill='#555')
s.circ(mx,my,62,fill='#fff',stroke=BLK,sw=2.5); s.text(mx+8,my+12,'M',34,'middle',bold=True)
for y in (853,901,949):
    import math; dx=math.sqrt(62**2-(y-my)**2); s.line([(1268,y),(mx-dx,y)],BLK,2)
s.text(mx,my+88,'M1 BLDC DYS BGM2208-70',12,'middle',bold=True); s.text(mx,my+103,'(7 pole pairs, 13.5 Ohm)',10.5,'middle',fill='#555')
s.text(mx,my+118,'3 phases, no encoder',10.5,'middle',fill='#555')
# ---- DC motor branch (low side NPN)
cx=1600
s.circ(cx,860,40,fill='#fff',stroke=BLK,sw=2.5); s.text(cx,872,'M',30,'middle',bold=True)
s.text(cx-48,858,'M2 DC motor',12,'end',bold=True); s.text(cx-48,873,'(brushed)',10.5,'end',fill='#555')
s.text(cx+6,812,'+',13,fill=RED,bold=True)
# flyback diode 1N5819 across the motor, cathode at the + side
s.line([(cx,780),(cx+80,780)],RED,2.5); s.dot(cx,780,RED)
s.line([(cx+80,780),(cx+80,808)],RED,2.5)
s.path(f'M{cx+68},840 L{cx+92},840 L{cx+80},810 Z',fill='#fff',stroke=BLK,sw=2); s.line([(cx+68,808),(cx+92,808)],BLK,2.5)
s.line([(cx+80,840),(cx+80,930),(cx,930)],BLK,2.5)
s.text(cx+98,822,'D3 1N5819',11,bold=True); s.text(cx+98,836,'flyback',10,fill='#555'); s.text(cx+98,850,'type to confirm',10,fill=ORG,bold=True)
s.line([(cx,900),(cx,958)],BLK,2.5); s.dot(cx,930,BLK)
# R4 10 kOhm across collector-emitter
s.dot(cx,945,BLK); s.line([(cx,945),(cx+45,945),(cx+45,965)],BLK,2.5); res(cx+45,990,False); s.line([(cx+45,1015),(cx+45,1032),(cx,1032)],BLK,2.5); s.dot(cx,1032,BLK)
s.text(cx+58,985,'R4 10 k\u03a9',11,bold=True); s.text(cx+58,999,'collector-emitter',10,fill='#555')
# transistor PN2222A
s.line([(cx-24,965),(cx-24,1015)],BLK,3); s.line([(cx-24,975),(cx,958)],BLK,2.5); s.line([(cx-24,1005),(cx,1022)],BLK,2.5)
s.path(f'M{cx-8},1015 L{cx},{1022} L{cx-10},{1023} Z',fill=BLK,stroke=BLK,sw=1)
s.line([(cx,1022),(cx,1042)],BLK,2.5); gnd(cx,1042)
s.line([(cx-24,990),(cx-45,990)],BLU,2)
res(cx-70,990); s.line([(cx-95,990),(cx-110,990)],BLU,2); flag(cx-110,990,'DC_PWM',BLU)
s.text(cx-70,976,'R2 330 \u03a9',11,'middle',bold=True)
s.text(cx-30,1062,'Q1 PN2222A, NPN low side',11,'end',bold=True); s.text(cx-30,1076,'type to confirm',10,'end',fill=ORG,bold=True)
s.text(cx-130,1105,'DC motor driver: PWM 20 kHz on D0 (GPIO1)',11.5,bold=True)
s.text(cx-130,1120,'works; speed in percent = duty',10.5,fill='#555')
s.text(cx-130,1135,'R2 = Rb: IB = (3.3 - 0.7) V / 330 \u03a9 = 7.9 mA',10.5,fill='#555')
s.add('</g>')
# ---- two grounds note
s.rect(30,830,720,84,fill='#fff8dc',stroke='#caa000',sw=2,rx=6)
s.text(46,858,'Two separate grounds: GND_LED (power bank) and GND_MOT (battery BAT2) are not connected.',14.5,bold=True)
s.text(46,886,'No wire between the boards; the link is radio (ESP-NOW).',14.5,bold=True)
s.text(25,1852,'all ground symbols in this frame = net GND_MOT (minus pin of BAT2)',11,fill='#555',italic=True)
# ---- legend
lx,ly=30,940
s.rect(lx,ly,520,245,fill='#fff',stroke='#999',sw=1.2,rx=5); s.text(lx+10,ly+20,'Legend',13,bold=True)
for i,(c,t,d) in enumerate([(RED,'5 V nets',None),(BRN,'VBAT (7.4 V)',None),(BLK,'GND_LED / GND_MOT (0 V)',None),(BLU,'digital signals',None),(GRN,'analog sense',None),(PUR,'WiFi / ESP-NOW radio',"6 4")]):
    x=lx+12+(i%2)*250; y=ly+42+(i//2)*22
    s.line([(x,y),(x+36,y)],c,3,dash=d); s.text(x+44,y+4,t,12)
s.text(lx+12,ly+122,'orange text = not verified against datasheets',11.5,fill=ORG,bold=True)
for k,t in enumerate(['resistors: IEC box; electrolytic: curved plate and +; ceramic: two straight plates',
 'diode: triangle and bar, bar = cathode; open circle = open pin; dot = junction',
 'source and battery: long plate = +, + and - signs; orange line of text = to confirm',
 'antenna with dashed arcs = radio (WiFi or ESP-NOW); phone = smartphone browser',
 'same net name on two flags = connected; ground symbols are per frame, see notes']):
    s.text(lx+12,ly+146+k*18,t,10.5,fill='#555')
s.save(os.path.join(HERE,'..','2026-12-18_schematic.svg'))
