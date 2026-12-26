import sys; sys.path.insert(0,sys.argv[1]+'/tools')
from gbr import *
from shapely import STRtree
from collections import Counter
A=sys.argv[1]+'/gerbchk/pin2rpi.'; B=sys.argv[2]+'/pin2rpi.'; ok=True
def shp(f):
    ap,st,fl,_=parse(f)
    return unary_union([(LineString(s) if len(set(s))>1 else Point(s[0])).buffer(ap[c][1][0]/2) for c,s in st if ap[c][1][0]>0]+[shape(ap,c,x,y) for c,x,y in fl])
g=shp(A+'GML'); lay={}
ap,st,_,_=parse(B+'GKO'); from shapely.ops import polygonize
rings=sorted(polygonize([LineString(s) for c,s in st]),key=lambda p:-p.area)
gko=unary_union([LineString(s) for c,s in st]); a2,s2,_,_=parse(A+'GML')
cl=unary_union([LineString(s) for c,s in s2 if a2[c][1][0]>0 and len(set(s))>1])
print('outline: max deviation new->old %.2f, old->new %.2f mil'%(gko.hausdorff_distance(cl),cl.hausdorff_distance(gko)))
board=Polygon(rings[0].exterior,[r.exterior for r in rings[1:]])
for e in 'GTL GBL GTS GBS GBO GTO'.split():
    a,b=shp(A+e),shp(B+e); lost=a.difference(b.buffer(.02)).difference(g.buffer(.02)).area; new=b.difference(a.buffer(.02)).area
    print(e,'lost outside the outline %.1f'%lost,'added %.1f sq mil'%new)
    if e in('GTL','GBL'):
        lay[e]=list(b.geoms); print('   copper to board edge %.1f mil'%b.distance(board.boundary),'inside board',board.contains(b))
D0=drills(A+'TXT')
D=[]
for n in('PTH','NPTH'):
    t={};c=None
    for l in open(sys.argv[2]+'/pin2rpi-%s.drl'%n):
        m=re.match(r'(T\d+)C([\d.]+)',l)
        if m: t[m[1]]=float(m[2])*1000;continue
        if re.match(r'T\d+$',l.strip()): c=l.strip()
        m=re.match(r'X([\d.]+)Y([\d.]+)',l)
        if m: D.append((round(float(m[1])*1000,2),round(float(m[2])*1000,2),round(t[c],2)))
print('drills equal',sorted(D)==sorted((round(x,2),round(y,2),round(d,2)) for x,y,d,_ in D0),len(D))
print('drills outside board',sum(not board.contains(Point(x,y).buffer(d/2)) for x,y,d in D))
import networkx as nx
def nets(L):
    G=nx.Graph(); G.add_nodes_from(range(len(D0)))
    for k in L:
        T=STRtree(L[k])
        for i,(x,y,d,t) in enumerate(D0):
            for j in T.query(Point(x,y).buffer(d/2+3),predicate='intersects'): G.add_edge(i,(k,int(j)))
    return {frozenset(n for n in c if isinstance(n,int)) for c in nx.connected_components(G)}-{frozenset()}
old={k:list(shp(A+k).geoms) for k in lay}
n1,n0=nets(lay),nets(old); print('nets identical',n1==n0,len(n1))
