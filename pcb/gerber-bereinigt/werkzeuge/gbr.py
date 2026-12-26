import re,math
from shapely.geometry import LineString,Point,Polygon,box
from shapely.ops import unary_union
from shapely.affinity import rotate
U=100.0 # -> mil
def parse(fn):
    s=open(fn).read(); ap={}
    for n,t,p in re.findall(r'%ADD(\d+)([A-Z]+\d*),([^*]+)\*%',s):
        ap[int(n)]=(t,[float(x)*1000 for x in p.split('X')])
    body=re.sub(r'%[^%]*%','',s)
    x=y=0;d=None;mode=1;reg=False;pts=[];cur=None
    strokes=[];flashes=[];regions=[]
    for w in body.replace('\n','').split('*'):
        if not w: continue
        g=re.match(r'^G0?(\d+)(?=[XYIJD]|$)',w)
        if g:
            c=int(g.group(1))
            if c in(1,2,3): mode=c
            elif c==36: reg=True;pts=[]
            elif c==37:
                reg=False
                if len(pts)>2: regions.append(pts)
                pts=[]
            if c==4: continue
        w2=re.sub(r'^G\d+','',w)
        m=re.match(r'^D(\d+)$',w2)
        if m and int(m.group(1))>=10: cur=int(m.group(1)); continue
        co=dict(re.findall(r'([XYIJ])(-?\d+)',w2)); m=re.search(r'D0?([123])$',w2)
        if m: d=int(m.group(1))
        if not co and not m: continue
        nx=int(co['X'])/U if 'X' in co else x; ny=int(co['Y'])/U if 'Y' in co else y
        if d==1:
            seg=[(x,y),(nx,ny)]
            if mode in(2,3):
                cx=x+int(co.get('I',0))/U; cy=y+int(co.get('J',0))/U
                r=math.hypot(x-cx,y-cy);a0=math.atan2(y-cy,x-cx);a1=math.atan2(ny-cy,nx-cx)
                if mode==3 and a1<=a0+1e-9:a1+=2*math.pi
                if mode==2 and a1>=a0-1e-9:a1-=2*math.pi
                k=max(8,int(abs(a1-a0)*8)); seg=[(cx+r*math.cos(a0+(a1-a0)*i/k),cy+r*math.sin(a0+(a1-a0)*i/k)) for i in range(k+1)]
            if reg:
                if not pts: pts=[seg[0]]
                pts+=seg[1:]
            else: strokes.append((cur,seg))
        elif d==2:
            if reg and len(pts)>2: regions.append(pts); pts=[]
        elif d==3: flashes.append((cur,nx,ny))
        x,y=nx,ny
    return ap,strokes,flashes,regions
def shape(ap,c,x,y):
    t,p=ap[c]
    if t=='C': return Point(x,y).buffer(p[0]/2)
    if t=='R': return box(x-p[0]/2,y-p[1]/2,x+p[0]/2,y+p[1]/2)
    r=p[0]*1.08239/2
    return Polygon([(x+r*math.cos(math.radians(22.5+45*i)),y+r*math.sin(math.radians(22.5+45*i))) for i in range(8)])
def drills(fn):
    tool={};o=[];c=None
    for l in open(fn):
        l=l.strip(); m=re.match(r'^(T\d+)C([\d.]+)',l)
        if m: tool[m[1]]=float(m[2])*1000; continue
        if re.match(r'^T\d+$',l): c=l
        m=re.match(r'^X(-?\d+)Y(-?\d+)',l)
        if m: o.append((int(m[1])/U,int(m[2])/U,tool[c],c))
    return o
