"""Bereinigt die Gerber-Daten von PIN2RPI V1.1:  clean.py <Ordner Original> <Ordner Ziel>"""
import sys,os,re
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from gbr import parse,drills
from shapely.geometry import LineString,Point
from shapely.ops import unary_union,polygonize
from shapely.prepared import prep
IN,OUT=sys.argv[1]+'/pin2rpi.',sys.argv[2]+'/pin2rpi.'
line=lambda s:LineString(s) if len(set(s))>1 else Point(s[0])
ap,st,_,_=parse(IN+'GML')
zone=prep(unary_union([line(s).buffer(.6) for c,s in st]))
OUTW={16,10,0}

def rewrite(e,drop):
    """drop(width,kind,shape) -> True: this object is removed"""
    raw=open(IN+e,newline='').read().replace('\r','').split('\n')
    aps=parse(IN+e)[0]; out=[];cur=None;x=y=0;pen=None;n=0
    for l in raw:
        m=re.fullmatch(r'D(\d\d+)\*',l)
        if m: cur=int(m[1]); out.append(l); continue
        m=re.fullmatch(r'X(-?\d+)Y(-?\d+)D0([123])\*',l)
        if not m:
            assert not re.match(r'[XYG]\d',l) or l=='G75*',l
            out.append(l); continue
        nx,ny,d=int(m[1]),int(m[2]),m[3]
        if d=='1':
            s=[(x/100,y/100),(nx/100,ny/100)]
            if drop(aps[cur],'line',line(s)): n+=1
            else:
                if pen!=(x,y): out.append('X%07dY%07dD02*'%(x,y))
                out.append(l); pen=(nx,ny)
        elif d=='3':
            if drop(aps[cur],'flash',Point(nx/100,ny/100)): n+=1
            else: out.append(l); pen=(nx,ny)
        x,y=nx,ny
    open(OUT+e,'w',newline='\r\n').write('\n'.join(out)); print(e,'entfernt',n)

is_outline=lambda a,k,g:k=='line' and round(a[1][0]) in OUTW and zone.contains(g)
for e in('GTL','GBL','GTS','GBO'): rewrite(e,is_outline)
# GBS has a real opening which touches the outline: remove every line of the outline only once
from collections import Counter as _C
kk=lambda w,g:(round(w),str(sorted(g.coords)))
left=_C(kk(ap[c][1][0],line(q)) for c,q in st)
def once(a,k,g):
    if k!='line' or left[kk(a[1][0],g)]<1: return False
    left[kk(a[1][0],g)]-=1; return True
rewrite('GBS',once)
# silk screen: also without the pads
cap,cs,cf,_=parse(IN+'GTL')
key=lambda w,g:(round(w),tuple(sorted((round(a),round(b)) for a,b in g.coords)))
pads={key(cap[c][1][0],line(s)) for c,s in cs if cap[c][1][0]>40}; fl={(round(x),round(y)) for _,x,y in cf}
rewrite('GTO',lambda a,k,g:is_outline(a,k,g) or (k=='line' and a[1][0]>40 and key(a[1][0],g) in pads)
        or (k=='flash' and (round(g.x),round(g.y)) in fl))

# outline: closed contours only, one line width, without the drilled Pi holes
pi=[(x,y) for x,y,d,t in drills(IN+'TXT') if t=='T10']
segs=[]
for c,s in st:
    s=list(s)
    s=[(5192.09,b) if abs(a-5193.39)<.01 and b==18 else (a,b) for a,b in s]     # corner overshoot
    segs.append(s)
segs.append([(5192.09,18.0),(5192.09,23.0)])                                     # the gap
def polys(sg): return list(polygonize(unary_union([LineString(s) for s in sg if s[0]!=s[1]])))
from collections import Counter
deg=Counter(p for q in segs if q[0]!=q[-1] for p in(q[0],q[-1]))
ends=[p for p,k in deg.items() if k%2]                                           # arcs of the key holes end 1-3 mil beside the lines
near=sorted((LineString([p,q]).length,p,q) for i,p in enumerate(ends) for q in ends[i+1:])
used=set()
for d,p,q in near:
    if d<5 and p not in used and q not in used: segs.append([p,q]); used|={p,q}
print('offene Enden geschlossen',len(used),'von',len(ends),'groesste Luecke mil',max([d for d,p,q in near if p in used and q in used and d<5],default=0))
P=polys(segs)
P=[p for p in P if p.area>1000 and not any(p.contains(Point(q)) and p.area<20000 for q in pi)]
P.sort(key=lambda p:-p.area)
with open(OUT+'GKO','w',newline='\r\n') as f:
    f.write('G04 PIN2RPI V1.1 board outline and cutouts, route on line centre*\nG75*\n%MOIN*%\n%FSLAX25Y25*%\n%LPD*%\n%ADD10C,0.01000*%\nG01*\nD10*\n')
    for p in P:
        for i,(x,y) in enumerate(p.exterior.coords): f.write('X%07dY%07dD0%d*\n'%(round(x*100),round(y*100),1 if i else 2))
    f.write('M02*\n')
b=P[0].bounds
print('Umriss %.2f x %.2f mm, Ausschnitte %d'%((b[2]-b[0])*.0254,(b[3]-b[1])*.0254,len(P)-1),[(round(p.bounds[0]),round(p.bounds[1]),round((p.bounds[2]-p.bounds[0])*.0254,2),round((p.bounds[3]-p.bounds[1])*.0254,2)) for p in P[1:]])

# drills: plated and not plated in separate files, decimal coordinates
D=drills(IN+'TXT')
for name,sel in(('PTH.drl',lambda t:t!='T10'),('NPTH.drl',lambda t:t=='T10')):
    tools=sorted({(t,d) for _,_,d,t in D if sel(t)})
    with open(OUT[:-1]+'-'+name,'w',newline='\r\n') as f:
        f.write('M48\n;TYPE=%s\nINCH\n'%('NON_PLATED' if 'NPTH' in name else 'PLATED'))
        for i,(t,d) in enumerate(tools): f.write('T%dC%.5f\n'%(i+1,d/1000))
        f.write('%\nG90\nG05\n')
        for i,(t,d) in enumerate(tools):
            f.write('T%d\n'%(i+1))
            for x,y,_,u in D:
                if u==t: f.write('X%.5fY%.5f\n'%(x/1000,y/1000))
        f.write('M30\n')
    print(name,sum(sel(t) for *_,t in D))
