import sys; sys.path.insert(0,'tools')
from gbr import *
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
from matplotlib.collections import LineCollection
x0,y0,x1,y1=map(float,sys.argv[1:5]); out=sys.argv[5]; layers=sys.argv[6].split(','); sc=float(sys.argv[7])
f=plt.figure(figsize=((x1-x0)/1000*sc,(y1-y0)/1000*sc),dpi=100); a=f.add_axes([0,0,1,1]); a.set_xlim(x0,x1);a.set_ylim(y0,y1);a.axis('off')
col=dict(GTO='k',GTL='#e08080',GBL='#80a0e0',GBO='g')
for L in layers:
    ap,st,fl,rg=parse('gerb/pin2rpi.'+L)
    a.add_collection(LineCollection([s for c,s in st],colors=col[L],linewidths=[max(ap[c][1][0]*sc*72/1000,.4) for c,s in st],alpha=.7 if L!='GTO' else 1))
    for c,x,y in fl:
        if x0<x<x1 and y0<y<y1:
            p=shape(ap,c,x,y); a.fill(*p.exterior.xy,color=col[L],alpha=.6)
for x,y,d,t in drills('gerb/pin2rpi.TXT'):
    if x0<x<x1 and y0<y<y1: a.add_patch(plt.Circle((x,y),d/2,fill=False,color='b',lw=.6))
f.savefig(out)
