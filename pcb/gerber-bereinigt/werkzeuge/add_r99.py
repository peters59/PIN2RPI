"""Fuegt R99 (1k, U5 Pin 9 nach GND) in die bereinigten Gerber-Daten ein:  add_r99.py <Ordner bereinigt> <Ordner Ziel>"""
import sys,os,re,shutil,math
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from gbr import parse,drills,shape
from shapely.geometry import LineString,Point,MultiLineString
from shapely.ops import unary_union
from shapely import STRtree
A,Z=sys.argv[1]+'/pin2rpi',sys.argv[2]+'/pin2rpi'; os.makedirs(sys.argv[2],exist_ok=True)
# position: pin 9 of U5, resistor 160 mil to the right of it, 500 mil pitch as all other resistors
Y9=10709.97; X=1700.0; P1=(X,Y9); P2=(X,Y9+500)
W=16.0; CLR=10.0
line=lambda s:LineString(s) if len(set(s))>1 else Point(s[0])
fmt=lambda x,y,d:'X%07dY%07dD0%d*'%(round(x*100),round(y*100),d)
def lines(g):
    if g.is_empty: return []
    return [list(p.coords) for p in (g.geoms if hasattr(g,'geoms') else [g]) if p.geom_type=='LineString']
def stroke(pts): return [fmt(*pts[0],2)]+[fmt(*p,1) for p in pts[1:]]
def code(e,t,size):
    ap=parse(A+'.'+e)[0]; return next(c for c,(a,p) in sorted(ap.items()) if a==t and abs(p[0]-size)<.01)

def copper(e):
    ap,st,fl,_=parse(A+'.'+e); pad=code(e,'OC8',52); w16=code(e,'C',W)
    cu=list(unary_union([line(s).buffer(ap[c][1][0]/2) for c,s in st if ap[c][1][0]>0]+[shape(ap,c,x,y) for c,x,y in fl]).geoms)
    gnd=[g for g in cu if g.intersects(Point(P2))]; assert len(gnd)==1; gnd=gnd[0]
    r=52*1.08239/2                                                  # corner radius of the octagon
    z1=Point(P1).buffer(r+CLR,64); z2=Point(P2).buffer(r+CLR,64)     # copper of the ground plane is removed here
    raw=open(A+'.'+e,newline='').read().replace('\r','').split('\n'); out=[];cur=None;pos=(0,0);pen=None;cut=0
    for l in raw:
        m=re.fullmatch(r'D(\d\d+)\*',l)
        if m: cur=int(m[1])
        m=re.fullmatch(r'X(-?\d+)Y(-?\d+)D0([123])\*',l)
        if not m: out.append(l); continue
        new=(int(m[1])/100,int(m[2])/100)
        if m[3]=='1':
            w=ap[cur][1][0]; g=line([pos,new]); z=unary_union([z1.buffer(w/2,64),z2.buffer(w/2,64)])
            if g.intersects(z) and gnd.buffer(.01).contains(g):      # a line of the ground plane
                cut+=1
                for q in lines(g.difference(z)): out+=stroke(q); pen=q[-1]
            else:
                if pen!=pos: out.append(fmt(*pos,2))
                out.append(l); pen=new
        else: out.append(l); pen=new
        pos=new
    add=['D%d*'%w16]
    inside=gnd.buffer(-W/2+.05)
    for z in(z1,z2):                                                 # smooth edge around the cut-out
        for q in lines(LineString(z.buffer(W/2,64).exterior.coords).intersection(inside)): add+=stroke(q)
    for k in range(4):                                               # heat traps
        a=k*math.pi/2; q=(P2[0]+(r+CLR+W)*math.cos(a),P2[1]+(r+CLR+W)*math.sin(a)); assert inside.contains(Point(q)); add+=stroke([P2,q])
    add+=['D%d*'%pad,fmt(*P1,3),fmt(*P2,3)]
    write(e,out,add); print(e,'Linien der Masseflaeche gekuerzt:',cut)
def write(e,out,add):
    i=out.index('M02*'); open(Z+'.'+e,'w',newline='\r\n').write('\n'.join(out[:i]+add+out[i:]))
def plain(e,add): write(e,open(A+'.'+e,newline='').read().replace('\r','').split('\n'),add)

copper('GTL'); copper('GBL')
for e in('GTS','GBS'): plain(e,['D%d*'%code(e,'OC8',60),fmt(*P1,3),fmt(*P2,3)])
# silk screen: same outline as R94, text turned by 90 degrees
c=Y9+250; T=[[(X,Y9+50),(X,c-150)],[(X,c+150),(X,Y9+450)],[(X-50,c-150),(X+50,c-150),(X+50,c+150),(X-50,c+150),(X-50,c-150)]]
F={'R':[[(0,0),(0,45),(22,45),(30,37),(30,23),(22,15),(0,15)],[(15,15),(30,0)]],'9':[[(30,22),(8,22),(0,30),(0,37),(8,45),(22,45),(30,37),(30,8),(22,0),(8,0)]],
   '1':[[(5,33),(18,45),(18,0)],[(5,0),(30,0)]],'K':[[(0,0),(0,45)],[(30,45),(0,17)],[(10,26),(30,0)]]}
def text(s,x0,y0):
    for i,ch in enumerate(s):
        for p in F[ch]: T.append([(x0-y,y0+46*i+x) for x,y in p])
text('R99',X+22,c-128); text('1K',X+22,c+45)
plain('GTO',['D%d*'%code('GTO','C',5)]+[l for t in T for l in stroke(t)])
for f in('.GBO','.GKO','-NPTH.drl'): shutil.copy(A+f,Z+f)
s=open(A+'-PTH.drl',newline='').read().split('\r\n')
t=next(re.match(r'T\d+',l)[0] for l in s if re.match(r'T\d+C0\.03200',l)); i=s.index(t,s.index('%'))
s[i+1:i+1]=['X%.5fY%.5f'%(a/1000,b/1000) for a,b in(P1,P2)]; open(Z+'-PTH.drl','w',newline='').write('\r\n'.join(s))
