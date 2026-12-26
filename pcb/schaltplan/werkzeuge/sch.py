import sys,io,contextlib,uuid,json,os,csv; sys.path.insert(0,'tools')
with contextlib.redirect_stdout(io.StringIO()):
    from list import *
OUT=sys.argv[1]; os.makedirs(OUT,exist_ok=True); PRJ='PIN2RPI'
U=lambda s:str(uuid.uuid5(uuid.NAMESPACE_URL,'pin2rpi-reco/'+s)); q=lambda s:json.dumps(str(s),ensure_ascii=False)
# --- net names
J211={1:'DIS_STROBE',3:'DIS_2',5:'DIS_1',7:'nLMP_ROW',8:'nLMP_COL',9:'nSOL_2',10:'nSOL_4',11:'nSOL_3',12:'nSOL_1',13:'nTRIAC',15:'PD_D7',17:'PD_D6',19:'PD_D5',21:'PD_D4',23:'PD_D3',25:'PD_D2',27:'PD_D1',29:'PD_D0',32:'nDIS_3_FLIPPER',33:'SPARE'}
J202={1:'D7',3:'D6',5:'D5',7:'D4',9:'D3',11:'D2',13:'D1',15:'D0',17:'A4',19:'A3',21:'A2',23:'A1',25:'A0',29:'WDEN',31:'RW',33:'RESET'}
name={0:'GND',1:'+5V',2:'+12V',3:'BLANKING',26:'MCU_3V3'}
members=defaultdict(list)
for k,v in pins.items(): members[v].append(k)
for v,ks in members.items():
    if v in name: continue
    m=[mcu[k][1] for k in ks if k in mcu]; d=dict(ks)
    if m: name[v]=(m[0]+'_'+fw[m[0]].strip('<>')) if m[0] in fw else 'MCU_'+m[0]
    elif 'J211' in d: name[v]='J211_%d_%s'%(d['J211'],J211.get(d['J211'],''))
    elif 'J202' in d: name[v]='J202_%d_%s'%(d['J202'],J202.get(d['J202'],'NC'))
    else:
        o=next((p for p in('J206','J208','J205','J212','J204','DISPLAY','RPI','RS232') if p in d),None)
        name[v]='%s_%d'%(o,d[o]) if o else 'N_%s_%d'%sorted(ks)[0]
c=Counter(name.values()); 
for v in name:
    if c[name[v]]>1: name[v]+='_%d'%v
nn=lambda r,p:name[pins[(r,p)]]
# --- symbols
PN={'74LS245':'DIR A1 A2 A3 A4 A5 A6 A7 A8 GND B8 B7 B6 B5 B4 B3 B2 B1 /OE VCC','74LS244':'/1G 1A1 2Y4 1A2 2Y3 1A3 2Y2 1A4 2Y1 GND 2A1 1Y4 2A2 1Y3 2A3 1Y2 2A4 1Y1 /2G VCC',
'74LS14':'1A 1Y 2A 2Y 3A 3Y GND 4Y 4A 5Y 5A 6Y 6A VCC','4050':'VDD Y1 A1 Y2 A2 Y3 A3 VSS A4 Y4 A5 Y5 NC A6 Y6 NC','MAX232':'C1+ V+ C1- C2+ C2- V- T2OUT R2IN R2OUT T2IN T1IN R1OUT R1IN T1OUT GND VCC',
'ULN2803':'I1 I2 I3 I4 I5 I6 I7 I8 GND COM O8 O7 O6 O5 O4 O3 O2 O1'}; PN['74LS240']=PN['74LS244'].replace('1Y','/1Y').replace('2Y','/2Y')
lib={}
def pin(n,nm,x,y,a,l=2.54,t='passive'): return '(pin %s line (at %g %g %d) (length %g) (name %s (effects (font (size 1 1)))) (number %s (effects (font (size 1 1)))))'%(t,x,y,a,l,q(nm),q(n))
def mk(key,units,hn=False,hnum=False,ref='U'):
    s='(symbol %s %s(pin_names (offset 0.5)%s) (exclude_from_sim no) (in_bom yes) (on_board yes) '%(q('R:'+key),'(pin_numbers (hide yes)) ' if hnum else '',' (hide yes)' if hn else '')
    for p,v in(('Reference',ref),('Value',key),('Footprint',''),('Datasheet','')): s+='(property %s %s (at 0 0 0) (effects (font (size 1.27 1.27)) %s)) '%(q(p),q(v),'(hide yes)' if p in('Footprint','Datasheet') else '')
    for i,b in enumerate(units,1): s+='(symbol %s %s) '%(q('%s_%d_1'%(key,i)),b)
    lib[key]=s+')'
poly=lambda pts,f='none':'(polyline (pts %s) (stroke (width 0.2) (type default)) (fill (type %s)))'%(' '.join('(xy %g %g)'%p for p in pts),f)
rect=lambda a,b,c,d,f='background':'(rectangle (start %g %g) (end %g %g) (stroke (width 0.25) (type default)) (fill (type %s)))'%(a,b,c,d,f)
mk('R',[rect(-2.54,1,2.54,-1,'none')+pin(1,'',-3.81,0,0,1.27)+pin(2,'',3.81,0,180,1.27)],1,1,'R')
mk('RV',[rect(-1,2.54,1,-2.54,'none')+pin(1,'',0,3.81,270,1.27)+pin(2,'',0,-3.81,90,1.27)],1,1,'R')
mk('C',[poly([(-1.8,.6),(1.8,.6)])+poly([(-1.8,-.6),(1.8,-.6)])+pin(1,'',0,3.81,270,3.21)+pin(2,'',0,-3.81,90,3.21)],1,1,'C')
mk('D',[poly([(1.27,1.27),(1.27,-1.27),(-1.27,0),(1.27,1.27)],'outline')+poly([(-1.27,1.27),(-1.27,-1.27)])+pin(1,'K',-3.81,0,0,2.54)+pin(2,'A',3.81,0,180,2.54)],1,1,'D')
cm=lambda o,m,p:poly([(-3.81,3.81),(-3.81,-3.81),(3.81,0),(-3.81,3.81)],'background')+pin(p,'+',-6.35,2.54,0)+pin(m,'-',-6.35,-2.54,0)+pin(o,'~',6.35,0,180)
LMU=[(2,4,5),(1,6,7),(14,8,9),(13,10,11)]
mk('LM339',[cm(*t) for t in LMU]+[rect(-2.54,2.54,2.54,-2.54)+pin(3,'V+',-5.08,1.27,0)+pin(12,'GND',-5.08,-1.27,0)])
boxpos={}
def box(key,names,style,nums=None):
    n=len(names); nums=nums or [str(i+1) for i in range(n)]; pos=[]
    if style=='dip': h=n//2; L=[(i,0,i) for i in range(h)]+[(i,1,n-1-i) for i in range(h,n)]
    elif style=='two': h=(n+1)//2; L=[(i,i%2,i//2) for i in range(n)]
    else: h=n; L=[(i,0,i) for i in range(n)]
    w=10.16 if any(len(x)>4 for x in names) else 7.62; top=(h-1)*1.27; b=rect(-w,top+2.54,w,-top-2.54)
    for i,side,r in L:
        x=-w-2.54 if side==0 else w+2.54; y=top-2.54*r; b+=pin(nums[i],names[i],x,y,0 if side==0 else 180); pos.append((x,y,side))
    mk(key,[b]); boxpos[key]=(pos,w,top)
sheets=defaultdict(list); inst=[]; ROOT=U('root')
SH=['MCU und Versorgung','Bus, Treiber und Sound','Schaltermatrix','Direkt- und Flipperschalter','Raspberry Pi, Display, RS232']
AL={k:k+'1' for k in('DCDC','DFU','SWD','DISPLAY','RPI')}
def sym(sh,ref,key,val,x,y,unit=1,rp=(0,-4),vp=(0,4),just=''):
    ref=AL.get(ref,ref)
    j=' (justify %s)'%just if just else ''
    pr='(property "Reference" %s (at %g %g 0) (effects (font (size 1.27 1.27))%s)) (property "Value" %s (at %g %g 0) (effects (font (size 1 1))%s))'%(q(ref),x+rp[0],y+rp[1],j,q(val),x+vp[0],y+vp[1],j)
    sheets[sh].append('(symbol (lib_id %s) (at %g %g 0) (unit %d) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (uuid %s) %s (instances (project %s (path %s (reference %s) (unit %d)))))'%(q('R:'+key),x,y,unit,q(U('%s/%s/%d'%(sh,ref,unit))),pr,q(PRJ),q('/%s/%s'%(ROOT,U('sheet%d'%sh))),q(ref),unit))
def wire(sh,*p):
    for a,b in zip(p,p[1:]): sheets[sh].append('(wire (pts (xy %g %g) (xy %g %g)) (stroke (width 0) (type default)) (uuid %s))'%(*a,*b,q(U('w%d%s%s'%(sh,a,b)))))
def lab(sh,t,x,y,side):
    sheets[sh].append('(global_label %s (shape passive) (at %g %g %d) (effects (font (size 1 1)) (justify %s)) (uuid %s))'%(q(t),x,y,[180,0,90,270][side],['right','left','left','right'][side],q(U('l%d%s%g%g'%(sh,t,x,y)))))
def nc(sh,x,y): sheets[sh].append('(no_connect (at %g %g) (uuid %s))'%(x,y,q(U('n%d%g%g'%(sh,x,y)))))
def txt(sh,t,x,y,s=2): sheets[sh].append('(text %s (exclude_from_sim no) (at %g %g 0) (effects (font (size %g %g)) (justify left)) (uuid %s))'%(q(t),x,y,s,s,q(U('t%d%g%g'%(sh,x,y)))))
G=lambda v:round(v/1.27)*1.27
done=set()
def place(sh,ref,x,y,style='dip',names=None,val=None,getnet=None,nums=None):
    x,y=G(x),G(y); t=P[ref][0] if ref in P else ''; names=names or PN[t].split(); key=(t if ref in P and t in PN else ref)
    if key not in lib: box(key,names,style,nums)
    pos,w,top=boxpos[key]; sym(sh,ref,key,val or t,x,y,1,(0,-top-4.5),(0,top+4.5)); done.add(ref)
    for i,(px,py,s) in enumerate(pos):
        v=getnet(i) if getnet else pins[(ref,i+1)]; X,Y=x+px,y-py
        if len(members[v])<2: nc(sh,X,Y)
        else: X2=X+(-2.54 if s==0 else 2.54); wire(sh,(X,Y),(X2,Y)); lab(sh,name[v],X2,Y,s)
def two(sh,ref,x,y,val,key):  # vertical 2-pin with labels
    x,y=G(x),G(y); sym(sh,ref,key,val,x,y,1,(2,-1),(2,1.2),'left'); done.add(ref)
    lab(sh,nn(ref,1),x,y-3.81,2); lab(sh,nn(ref,2),x,y+3.81,3)
RVAL=lambda r:'10k' if r in('R94','R98') else '1k'
# sheet1
for (H,S,rv,ref,x) in(('H1raw',S1,1,'MCU_H1',70),('H2raw',S2,1,'MCU_H2',165),('H3raw',S3,0,'MCU_H3',260)):
    inv={int(a.split('.')[1]):k for k,(a,_) in mcu.items() if k[0]==H}
    place(1,ref,x,75,'two',S,'STM32F407VGT6 diymore, Leiste '+ref[-1],lambda i,inv=inv:pins[inv[i+1]]); done.add(H)
place(1,'J210',345,45,'one',['GND','KEY','GND','+5V','+5V','+12V','+12V'],'Versorgung vom Power Driver Board')
place(1,'DCDC',345,85,'one',['OUT+','OUT-','IN+','IN-'],'XL4015 Step-Down, auf 5V einstellen!')
place(1,'DFU',345,115,'one',['A1','A2','B1','B2'],'Taster DFU'); place(1,'SWD',345,145,'one',['3V3','SCK','GND','SDIO'],'SWD')
for i,k in enumerate(sorted(B)): two(1,'CB_'+k,40+i*25,190,'100n','C')
# sheet2
for r,x,y in(('U3',60,50),('U1',60,100),('U7',60,150),('U12',165,50),('IC1',165,100),('IC2',165,150),('IC3',165,200),('U5',60,200)): place(2,r,x,y)
gen=lambda r:['%d'%(i+1) for i in range(len(P[r][1]))]
place(2,'J202',270,60,'two',gen('J202'),'I/O (SOUND)'); place(2,'J211',270,125,'two',gen('J211'),'POWER/DRIVER'); place(2,'J204',270,185,'two',gen('J204'),'EXTENDED')
place(2,'RN2',370,60,'one',gen('RN2'),'SIP-10, Wert nicht angegeben')
two(2,'R94',345,110,RVAL('R94'),'RV'); two(2,'R97',370,110,'1k','RV'); two(2,'C1',345,145,'22n','C'); two(2,'R98',370,145,'10k','RV'); two(2,'R99',320,145,'1k','RV'); place(2,'Q1',370,185,'one',['1','2','3'],'Transistor (Original: 2N3904)')
# channels
def channel(sh,d,x,y):
    x,y=G(x),G(y); node=pins[(d,1)]; ks=[k for k in members[node] if k!=(d,1)]
    c=[k for k in ks if k[0][0]=='C'][0]; rs=[k[0] for k in ks if k[0][0]=='R']
    up=[r for r in rs if pins[(r,1)]==2][0]; se=[r for r in rs if r!=up][0]
    assert c[1]==1 and pins[(c[0],2)]==0 and len(rs)==2
    u,pp=[k for k in members[pins[(se,1)]] if k[0]!=se][0]; un=[t[2] for t in LMU].index(pp); o,m,_=LMU[un]
    lab(sh,nn(d,2),x-5.08,y,0); wire(sh,(x-5.08,y),(x-3.81,y))
    sym(sh,d,'D','1N4148',x,y,1,(0,-2.4),(0,2.6))
    nx=x+7.62; wire(sh,(x+3.81,y),(nx,y))
    sym(sh,up,'RV',RVAL(up),nx,y-6.35,1,(1.6,-1),(1.6,1.2),'left'); wire(sh,(nx,y-2.54),(nx,y)); lab(sh,'+12V',nx,y-10.16,2)
    sym(sh,c[0],'C','470p',nx,y+6.35,1,(2.2,-1),(2.2,1.4),'left'); wire(sh,(nx,y),(nx,y+2.54)); lab(sh,'GND',nx,y+10.16,3)
    sheets[sh].append('(junction (at %g %g) (diameter 0) (color 0 0 0 0) (uuid %s))'%(nx,y,q(U('j%d%g%g'%(sh,nx,y)))))
    sx=nx+8.89; wire(sh,(nx,y),(sx-3.81,y)); sym(sh,se+'',"RX",'1k',sx,y,1,(0,-2.2),(0,2.2))
    cx=sx+3.81+2.54+6.35; cy=y+2.54; wire(sh,(sx+3.81,y),(cx-6.35,y)); sym(sh,u,'LM339','LM339',cx,cy,un+1,(2,-4.6),(2,4.6))
    lab(sh,nn(u,m),cx-6.35,cy+2.54,3); wire(sh,(cx+6.35,cy),(cx+8.89,cy)); lab(sh,nn(u,o),cx+8.89,cy,1)
    done.update([d,up,c[0],se,u]); powered.setdefault(u,sh)
# series R: pin2 on node (left), pin1 on comparator (right)
mk('RX',[rect(-2.54,1,2.54,-1,'none')+pin(2,'',-3.81,0,0,1.27)+pin(1,'',3.81,0,180,1.27)],1,1,'R')
powered={}
def grid(sh,ds,x0,y0,cols,dx=92,dy=33):
    for i,d in enumerate(ds): channel(sh,d,x0+(i%cols)*dx,y0+(i//cols)*dy)
grid(3,['D%d'%i for i in range(3,11)],50,40,4)
txt(3,'Schalterzeilen: Diode, Pull-up nach +12V, Schaltschwelle +5V',20,18)
place(3,'U20',60,125); 
for i in range(8): two(3,'R%d'%(67+i),125+i*17,120,'1k','RV'); two(3,'C%d'%(11+i),125+i*17,165,'470p','C')
for j,(r,x,y) in enumerate((('J206',50,195),('J207',105,195),('J208',160,200),('J209',215,195),('J212',290,200))): place(3,r,x,y,'one',gen(r),{'J206':'COLUMN DRIVES','J207':'COLUMN DRIVES','J208':'SWITCH ROWS + EOS','J209':'SWITCH ROWS','J212':'CABINET SWITCHES'}[r])
grid(4,['D15','D16','D17','D18','D11','D12','D13','D14','D1','D2','D22','D23','D24','D25','D26','D27'],50,40,4)
txt(4,'Direktschalter 1-8 (oben), EOS-Schalter und Flipperknöpfe (unten)',20,18)
place(4,'J205',60,195,'one',gen('J205'),'DIRECT SWITCHES')
for i,(u,sh) in enumerate(sorted(powered.items())):
    x,y=G(300+25*(i%4)) if sh==4 else G(345),G(195) if sh==4 else G(150+25*(i%2))
    if sh==4: x=G(130+45*(i%6))
    sym(sh,u,'LM339','LM339',x,y,5,(0,-4),(0,4)); lab(sh,nn(u,3),x-5.08,y-1.27,0); lab(sh,nn(u,12),x-5.08,y+1.27,0)
# sheet5
RP=['3V3','5V','GPIO2/SDA','5V','GPIO3/SCL','GND','GPIO4','GPIO14/TX','GND','GPIO15/RX','GPIO17','GPIO18','GPIO27','GND','GPIO22','GPIO23','3V3','GPIO24','GPIO10','GND','GPIO9','GPIO25','GPIO11','GPIO8','GND','GPIO7','ID_SD','ID_SC','GPIO5','GND','GPIO6','GPIO12','GPIO13','GND','GPIO19','GPIO16','GPIO26','GPIO20','GND','GPIO21']
place(5,'RPI',75,80,'two',RP,'Raspberry Pi 40-polig'); place(5,'IC4',190,55); place(5,'IC5',190,110)
place(5,'DISPLAY',300,55,'two',gen('DISPLAY'),'DISPLAY (DMD)'); place(5,'RS232',300,110,'one',['TX','GND','RX'],'RS232')
for i,r in enumerate(('C36','C41','C44','C46')): two(5,r,130+30*i,165,'1u','C')
print('not placed',set(P)-done)
def libs(sh): 
    t=' '.join(sheets[sh]); return '(lib_symbols '+'\n'.join(v for k,v in lib.items() if '"R:%s"'%k in t)+')'
hdr=lambda u,t:'(kicad_sch (version 20250114) (generator "pin2rpi_reco") (uuid %s) (paper "A3") (title_block (title %s) (date "2026-12-26") (rev "V1.1 + R99") (comment 1 "Aus Gerber-Daten rekonstruiert, kein Original des Autors") (comment 2 "Quelle: github.com/lucky01/PIN2RPI (AGPL-3.0)"))\n'%(q(u),q(t))
r=hdr(ROOT,'PIN2RPI - Übersicht')+'(lib_symbols)\n'
for i,s in enumerate(SH,1):
    fn='blatt%d.kicad_sch'%i; y=40+(i-1)*32
    r+='(sheet (at 60 %d) (size 110 20) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (stroke (width 0.2) (type solid)) (fill (color 0 0 0 0)) (uuid %s) (property "Sheetname" %s (at 60 %d 0) (effects (font (size 2 2)) (justify left bottom))) (property "Sheetfile" %s (at 60 %d 0) (effects (font (size 1.3 1.3)) (justify left top))) (instances (project %s (path %s (page %s)))))\n'%(y,q(U('sheet%d'%i)),q(s),y-1,q(fn),y+21,q(PRJ),q('/'+ROOT),q(i+1))
    open(OUT+'/'+fn,'w',encoding='utf-8').write(hdr(U('file%d'%i),s)+libs(i)+'\n'+'\n'.join(sheets[i])+')\n')
r+='(sheet_instances (path "/" (page "1"))))'; open(OUT+'/PIN2RPI.kicad_sch','w',encoding='utf-8').write(r)
open(OUT+'/PIN2RPI.kicad_pro','w').write(json.dumps({"meta":{"filename":"PIN2RPI.kicad_pro","version":3},"sheets":[]}))
open(OUT+'/R.kicad_sym','w',encoding='utf-8').write('(kicad_symbol_lib (version 20241209) (generator "pin2rpi_reco")\n'+'\n'.join(v.replace('"R:','"',1) for v in lib.values())+')')
open(OUT+'/sym-lib-table','w').write('(sym_lib_table (version 7) (lib (name "R")(type "KiCad")(uri "${KIPRJMOD}/R.kicad_sym")(options "")(descr "PIN2RPI Rekonstruktion")))')
# expected for verification
rd={'MCU_H1':('H1raw',S1),'MCU_H2':('H2raw',S2),'MCU_H3':('H3raw',S3)}
exp={}
for (r_,p),v in pins.items():
    if (r_,p) in mcu: a,_=mcu[(r_,p)]; exp['MCU_'+a.split('.')[0]+'.'+a.split('.')[1]]=v
    elif r_[0]=='D' and r_[1:].isdigit(): exp['%s.%d'%(r_,3-p)]=v
    else: exp['%s.%d'%(AL.get(r_,r_),p)]=v
json.dump(exp,open('out/expected.json','w'))
with open(OUT+'/netzliste.csv','w',newline='',encoding='utf-8-sig') as f:
    w=csv.writer(f,delimiter=';'); w.writerow(['Netz','Anschluesse'])
    g=defaultdict(list)
    for k,v in exp.items(): g[v].append(k)
    for v in sorted(g,key=lambda v:name[v]): w.writerow([name[v] if len(g[v])>1 else 'offen',' '.join(sorted(g[v]))])
