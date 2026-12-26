import sys,pickle,itertools,math; sys.path.insert(0,'tools')
from collections import defaultdict,Counter
lay,D,net=pickle.load(open('out/nets.pkl','rb'))
P={}  # part -> (type,[(px,py)...])
def dip(n,t,k,x0,x1,y0,y1,notch):
    h=k//2
    if notch=='T': a=[(x0,y0+(y1-y0)*i/(h-1)) for i in range(h)]; b=[(x1,y1-(y1-y0)*i/(h-1)) for i in range(h)]
    if notch=='R': a=[(x1-(x1-x0)*i/(h-1),y0) for i in range(h)]; b=[(x0+(x1-x0)*i/(h-1),y1) for i in range(h)]
    if notch=='L': a=[(x0+(x1-x0)*i/(h-1),y1) for i in range(h)]; b=[(x1-(x1-x0)*i/(h-1),y0) for i in range(h)]
    P[n]=(t,a+b)
dip('U3','74LS245',20,222,357,101,146,'R'); dip('U1','74LS244',20,429,564,101,146,'R')
dip('U5','74LS14',14,186,231,202,292,'T'); dip('U7','74LS244',20,185,230,362,497,'T')
dip('U12','74LS240',20,627,672,550,685,'T'); dip('IC1','4050',16,627,672,734,839,'T'); dip('IC2','4050',16,627,672,884,989,'T')
dip('IC3','4050',16,215,260,786,891,'T'); dip('IC5','MAX232',16,442,547,262,307,'L'); dip('IC4','4050',16,517,622,383,428,'L')
dip('U4','LM339',14,181,271,1051,1096,'R'); dip('U2','LM339',14,448,538,1102,1147,'R'); dip('U17','LM339',14,173,263,1324,1369,'R')
dip('U16','LM339',14,293,383,1324,1369,'R'); dip('U20','ULN2803',18,367,487,1399,1444,'R'); dip('U19','LM339',14,541,631,1400,1445,'R'); dip('U18','LM339',14,669,759,1401,1446,'R')
def row(names,x,y0,y1):
    for i,n in enumerate(names.split()): P[n]=({'R':'R','C':'C','D':'1N4148'}[n[0]],[(x+15*i,y0),(x+15*i,y1)])
row('R83 R16 R26 R17 R25 R18 R24 R19',174,1119,1194); row('D27 C33 D26 C32 D25 C31 D24 C30',174,1209,1284)
row('R23 R12 R22 R13 R21 R14 R20 R15',433,1177,1252); row('D23 C29 D22 C28 D2 C27 D1 C2',433,1267,1342)
row('D14 C22 D13 C21 D12 C20 D11 C19 R78 R77 R76 R75 R74 R73 R72 R71 R70 R69 R68 R67',218,1474,1549)
row('R66 R65 R64 R63 R62 R61 R60 R59 R58 R57 R56 R55 R54 R53 R52 R51',555,1474,1549)
row('D18 C26 D17 C25 D16 C24 D15 C23 R82 R81 R80 R79 C18 C17 C16 C15 C14 C13 C12 C11',218,1580,1655)
row('D10 C10 D9 C9 D8 C8 D7 C7 D6 C6 D5 C5 D4 C4 D3 C3',555,1580,1655)
for i in range(4):
    P['R%d'%(47+i)]=('R',[(173,1398+15*i),(249,1398+15*i)]); P['R%d'%(43+i)]=('R',[(271,1398+15*i),(346,1398+15*i)])
P['R98']=('R',[(150,1632),(150,1707)]); P['Q1']=('NPN?',[(150,1723),(150,1738),(150,1753)])
P['R94']=('R',[(157,319),(232,319)]);P['R99']=('R',[(255,277),(255,202)]);P['R97']=('R',[(535,168),(610,168)]);P['C1']=('C',[(165,222),(165,297)])
B=dict(U5=[(152,175),(228,175)],U7=[(165,339),(240,339)],IC3=[(178,905),(253,905)],U12=[(610,525),(685,525)],IC2=[(595,857),(670,857)],U4=[(150,1049),(150,1124)],U2=[(428,1089),(428,1164)],U17=[(150,1323),(150,1398)],U20=[(503,1385),(503,1460)],U18=[(780,1377),(780,1452)],U1=[(586,71),(586,146)],U3=[(405,97),(405,172)],IC5=[(421,231),(421,306)])
for k,v in B.items(): P['CB_'+k]=('100n',v)
for n,x in (('C46',427),('C36',457),('C41',495),('C44',525)): P[n]=('1u',[(x-6,329),(x+6,329)])
P['RN2']=('SIP10',[(357.5-15*i,78) for i in range(10)])
P['RS232']=('HDR',[(547,43),(562,43),(577,43)]); P['SWD']=('HDR',[(231+15*i,759) for i in range(4)])
def h2(x,y,n,dx,dy,ox,oy): return [p for i in range(n) for p in((x+dx*i,y+dy*i),(x+dx*i+ox,y+dy*i+oy))]
P['DISPLAY']=('IDC14',h2(706,43,7,0,15,15,0)); P['RPI']=('RPi40',h2(377,479,20,15,0,0,15)); P['J202']=('HDR34',h2(237,48,17,15,0,0,-15))
P['J204']=('HDR26',h2(182,745,13,0,-15,-15,0)); P['J211']=('HDR34',h2(767,1010,17,0,-15,-15,0))
P['DFU']=('SW',[(568,673),(607,673),(568,699),(607,699)]); P['J210']=('MTA156',[(767,1216+23.4*i) for i in range(7)])
P['DCDC']=('XL4015',[(598,1025),(718,1025),(598,1325),(718,1325)])
for n,x1,y,k in(('J212',385,1738,13),('J206',540,1738,9),('J208',779,1738,14),('J205',383,1813,12),('J207',540,1813,9),('J209',705,1813,9)): P[n]=('MTA100',[(x1-15*i,y) for i in range(k)])
P['H1raw']=('MCU',[(305+15*c,748+15*r) for r in range(16) for c in(0,1)]); P['H2raw']=('MCU',[(530+15*c,718+15*r) for r in range(18) for c in(0,1)]); P['H3raw']=('MCU',[(350+15*r,688+15*c) for r in range(12) for c in(0,1)])
used={};pins={}
for n,(t,pp) in P.items():
    for k,(px,py) in enumerate(pp,1):
        x,y=px/.15,12557-py/.15
        i=min(range(len(D)),key=lambda j:(D[j][0]-x)**2+(D[j][1]-y)**2); e=math.hypot(D[i][0]-x,D[i][1]-y)
        if e>45: print('MISS',n,k,round(e),(px,py)); continue
        if i in used: print('DUP',n,k,used[i])
        used[i]=(n,k); pins[(n,k)]=net[('h',i)]
left=[(round(x*.15),round((12557-y)*.15),t,net[('h',i)]) for i,(x,y,d,t) in enumerate(D) if i not in used and t not in('T01','T02')]
print('unassigned pads',len(left),left)
S1='GND 5V GND 3V3 PE0 PB7 PB6 PB5 PB4 PB3 PD7 PD6 PD5 PD4 PD3 PD2 PD1 PD0 PC12 PC11 PC10 PA15 PA14 PA13 PA12 PA11 PA10 PA9 PA8 PC9 GND 5V'.split()
S2='PE2 PE3 PE4 PE5 PE6 PC13 3V3 GND PC0 PC1 PC2 PA0 PA1 PA2 PC3 PA3 PA4 PA5 PA6 PA7 PC4 PC5 PB0 PB1 PB8 PB9 PE1 PE7 PE8 PE9 PE10 PB2 BOOT0 GND BOOT1 GND'.split()
S3='PC8 PC7 PC6 PD15 PD14 PD13 PD12 PD11 PD10 PD9 PD8 PB15 PB14 PB13 PB12 3V3 PB11 GND PE15 PB10 PE13 PE14 PE11 PE12'.split()
if __name__=='__main__':
    for c in(('U3',10,20),('U1',10,20),('U5',7,14),('U7',10,20),('U12',10,20),('IC1',8,1),('IC2',8,1),('IC3',8,1),('IC4',8,1),('IC5',15,16),('U4',12,3),('U2',12,3),('U17',12,3),('U16',12,3),('U19',12,3),('U18',12,3),('U20',9,10)): print(c[0],'GNDpin net',pins.get((c[0],c[1])),'VCCpin net',pins.get((c[0],c[2])))
    print('DCDC',[pins.get(('DCDC',k)) for k in(1,2,3,4)],'J210',[pins.get(('J210',k)) for k in range(1,8)],'RPI1-6',[pins.get(('RPI',k)) for k in range(1,7)],'RPIgnd',[pins.get(('RPI',k)) for k in(9,14,20,25,30,34,39)])
    for H,S in(('H1raw',S1),('H2raw',S2),('H3raw',S3)):
        n=len(S)//2
        for rv in(0,1):
            for sw in(0,1):
                m={}
                for i,s in enumerate(S):
                    r,c=divmod(i,2); r=n-1-r if rv else r; c=1-c if sw else c; m[i+1]=(s,pins.get((H,2*r+c+1)))
                print(H,'rev',rv,'swap',sw,{k:v for k,v in m.items() if v[0] in('GND','5V','3V3','BOOT0','BOOT1','PB2')})
