# The Starflex, original low-poly model, rendered to pixel sprites (roll x reel-spin)
import numpy as np,cv2,sys
O=np.array([222,86,18.]);OD=np.array([150,50,12.]);SI=np.array([188,184,194.]);SD=np.array([104,100,116.]);DK=np.array([44,38,52.]);CY=np.array([30,170,245.]);PK=np.array([235,3,148.]);SL=np.array([150,220,40.]);HOT=np.array([255,190,110.])
T=[]
def quad(a,b,c,d,col,em=0): T.append((a,b,c,col,em));T.append((a,c,d,col,em))
def ell(c,r,col,band=None,n=18):
    c=np.array(c,float);r=np.array(r,float);P=lambda i,j:c+r*np.array([np.sin(np.pi*i/n)*np.cos(2*np.pi*j/(2*n)),np.cos(np.pi*i/n),np.sin(np.pi*i/n)*np.sin(2*np.pi*j/(2*n))])
    for i in range(n):
        for j in range(2*n):
            q=P(i+.5,j+.5)-c; quad(P(i,j),P(i,j+1),P(i+1,j+1),P(i+1,j),band(q/r,q) if band else col)
def cyl(c,ax,r0,r1,L,col,cap=None,em=0,n=20,cap2=None):
    c=np.array(c,float);ax=np.array(ax,float);ax/=np.linalg.norm(ax);u=np.cross(ax,[0,0,1.]); u=u/np.linalg.norm(u) if np.linalg.norm(u)>.1 else np.array([1.,0,0]);v=np.cross(ax,u)
    R=lambda t,r,j:c+ax*L*t+r*(u*np.cos(2*np.pi*j/n)+v*np.sin(2*np.pi*j/n))
    for j in range(n):
        quad(R(0,r0,j),R(0,r0,j+1),R(1,r1,j+1),R(1,r1,j),col)
        if cap is not None: T.append((c,R(0,r0,j+1),R(0,r0,j),cap if not callable(cap) else cap(j),em))
        if cap2 is not None: T.append((c+ax*L,R(1,r1,j),R(1,r1,j+1),cap2 if not callable(cap2) else cap2(j),0))
def slab(p,t,cols,edge):   # p: 4 corners, thickness t in z
    p=[np.array(q,float) for q in p];n=6
    L=lambda u,v:(p[0]*(1-u)+p[1]*u)*(1-v)+(p[3]*(1-u)+p[2]*u)*v
    for i in range(n):
        for j in range(4):
            c=cols((i+.5)/n,(j+.5)/4)
            for s in (1,-1): quad(*[L(a/n,b/4)+np.array([0,0,s*t/2]) for a,b in ((i,j),(i+1,j),(i+1,j+1),(i,j+1))],c)
    for a,b in ((0,1),(1,2),(2,3),(3,0)): quad(p[a]+[0,0,t/2],p[b]+[0,0,t/2],p[b]-[0,0,t/2],p[a]-[0,0,t/2],edge)
GR=np.array([201,245,49.])
PN=np.array([58,52,68.])
def at(P,x): return np.interp(x,[p[0] for p in P],[p[1] for p in P])
# the wing as printed: slim, swept hard back to a point, its edges beveled. LE and TE are its front and back edges
LE=[(8,12),(12,11),(19,7.5),(31,-3.5),(37.5,-13),(39.5,-20),(39.5,-26.5)]
TE=[(8,-9),(17,-9),(25,-10.5),(32,-16),(36.5,-21),(39.5,-26.5)]
def wing(m,n=26):
    X=np.linspace(8,39.4,n+1);Z=lambda x:.8+max(0,x-14)*.20
    for i in range(n):
        x0,x1=X[i],X[i+1]
        for j in range(12):
            v0,v1=j/12,(j+1)/12;xm=(x0+x1)/2;le,te=at(LE,xm),at(TE,xm);vm=(v0+v1)/2;y=le+(te-le)*vm;d=le-y
            col=O
            if 23.5<xm<38 and .8<d<(3.2 if xm<32 else 4.6): col=PK                    # the light along the front edge
            elif 24.5<xm<36 and d>(4.0 if xm<32 else 5.4) and y-te>1.7: col=PN        # the dark panel behind it
            elif y-te<.9 and xm>14: col=OD
            em=1 if col is PK else 0
            def V(x,v,s):
                l,t=at(LE,x),at(TE,x);h=1.6*min(1,(40.2-x)/7);b=min(1,min(v,1-v)*5)
                return np.array([m*x,l+(t-l)*v,Z(x)+s*h*(.35+.65*b)])
            quad(V(x0,v0,1),V(x1,v0,1),V(x1,v1,1),V(x0,v1,1),col,em)
            quad(V(x0,v0,-1),V(x1,v0,-1),V(x1,v1,-1),V(x0,v1,-1),SD if col is PN else OD if col is not PK else PK)
        for v in (0,1): quad(*[ (lambda x,s:np.array([m*x,at(LE if v==0 else TE,x),Z(x)+s*1.6*.35*min(1,(40.2-x)/7)]))(x,q) for x,q in ((x0,1),(x1,1),(x1,-1),(x0,-1))],OD)
def build(sp):
    T.clear()
    # an armoured hull: a blunt nose, broad shoulders, flat at the tail where the engines sit
    HP=[(21.5,1.5,1.0),(19.5,5,3.0),(15,8.2,5.2),(8,11,7.2),(0,13.2,8.2),(-7,14,7.6),(-12,13.4,6.2),(-14.5,12.2,5.0)];Y=[p[0] for p in HP][::-1];n=40;K=32
    ys=np.linspace(21.5,-14.5,n+1)
    def H(y,j):
        w,h=np.interp(y,Y,[p[1] for p in HP][::-1]),np.interp(y,Y,[p[2] for p in HP][::-1]);t=2*np.pi*j/K;c,q=np.cos(t),np.sin(t);f=lambda v,e:np.sign(v)*abs(v)**e
        return np.array([w*f(c,.8),y,.6+(h if q>0 else h*.62)*f(q,.8)])
    def hc(y,x,z):
        if z<-1.4: return DK if abs(x)<4 else SD
        if z>1 and -9.3<y<2.5 and 4.0<abs(x)<5.3: return PK                             # two lights along its back
        if z>1 and abs(x)<2.6 and (-8.6<y<-7.2 or -5.6<y<-4.2 or -2.6<y<-1.2): return DK   # vents
        if abs(y+10.6)<.55 or (abs(abs(x)-8.6)<.5 and -10<y<5 and z>2): return OD
        return O
    for i in range(n):
        for j in range(K):
            q=(H(ys[i],j+.5)+H(ys[i+1],j+.5))/2;c=hc(*[q[1],q[0],q[2]]);quad(H(ys[i],j),H(ys[i],j+1),H(ys[i+1],j+1),H(ys[i+1],j),c,1 if c is PK else 0)
    for j in range(K): T.append((np.array([0,-14.5,.6]),H(-14.5,j),H(-14.5,j+1),SD,0))
    for m in (-1,1):
        wing(m)
        # engine tubes, and a silver bell on each, lit from inside
        cyl((m*7.5,-15.4,-.6),(0,1,0),4.3,4.3,4,DK)
        
        cyl((m*7.5,-18.5,-.6),(0,1,0),6.4,5.2,2.2,SI);cyl((m*7.5,-16.3,-.6),(0,1,0),5.2,4.3,2.4,SD)
        cyl((m*7.5,-18.0,-.6),(0,1,0),5.3,5.3,.5,PK,cap=PK,em=1); cyl((m*7.5,-18.3,-.6),(0,1,0),2.9,2.9,.5,HOT,cap=HOT,em=1)
        # tape reels at the wing roots, slime green: the ship runs on music
        zz=3.6;c=(m*18.6,-1.6,zz);ax=(-m*.12,-.22,1)
        cyl(c,ax,5.0,5.0,1.4,GR,cap2=lambda j:GR if j%2>=0 else DK,n=24)
        cyl((c[0],c[1],c[2]+.1),ax,3.7,3.7,1.5,DK,n=24,cap2=lambda j:GR if ((j+sp*4)%8)<2 else DK)
        cyl((c[0],c[1],c[2]+.2),ax,1.5,1.5,2.0,DK,cap2=GR,n=12)
    ell((0,7.5,6.0),(5.2,7.6,4.2),CY,lambda q,p:OD if q[1]<-.72 else CY)
W_,H_=96,98;SS=5
def render(roll,sp):
    build(sp);a=roll;pt=np.radians(30);yaw=0
    R=np.array([[np.cos(a),0,np.sin(a)],[0,1,0],[-np.sin(a),0,np.cos(a)]]);C=np.array([[1,0,0],[0,np.cos(pt),np.sin(pt)],[0,-np.sin(pt),np.cos(pt)]])
    w,h=W_*SS,H_*SS;img=np.zeros((h,w,3));zb=np.full((h,w),-1e9);al=np.zeros((h,w),bool);L=np.array([-.45,.35,.85]);L/=np.linalg.norm(L);sc=1.12*SS
    for a_,b_,c_,col,em in T:
        q=[C@(R@p) for p in (a_,b_,c_)];n=np.cross(q[1]-q[0],q[2]-q[0]);ln=np.linalg.norm(n)
        if ln<1e-9: continue
        n/=ln; n=n if n[2]>0 else -n
        l=.42+.75*max(0,n@(C@L)); s=np.array([[w/2+p[0]*sc*1.0,h/2-2.16*SS-p[1]*sc] for p in q])
        x0,y0=np.maximum(np.floor(s.min(0)).astype(int),0);x1,y1=np.minimum(np.ceil(s.max(0)).astype(int)+1,[w,h])
        if x1<=x0 or y1<=y0: continue
        X,Y=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5);A,B,D=s;den=(B[1]-D[1])*(A[0]-D[0])+(D[0]-B[0])*(A[1]-D[1])
        if abs(den)<1e-9: continue
        u=((B[1]-D[1])*(X-D[0])+(D[0]-B[0])*(Y-D[1]))/den;v=((D[1]-A[1])*(X-D[0])+(A[0]-D[0])*(Y-D[1]))/den;t=1-u-v;ins=(u>=-1e-6)&(v>=-1e-6)&(t>=-1e-6)
        z=u*q[0][2]+v*q[1][2]+t*q[2][2];m=ins&(z>zb[y0:y1,x0:x1]);zb[y0:y1,x0:x1][m]=z[m];img[y0:y1,x0:x1][m]=np.clip(col*(1.1 if em else l),0,255);al[y0:y1,x0:x1][m]=1
    cov=cv2.resize(al.astype(np.float32),(W_,H_),interpolation=cv2.INTER_AREA);c=cv2.resize(img.astype(np.float32),(W_,H_),interpolation=cv2.INTER_AREA);k=cov>.42;c[k]/=cov[k][:,None]
    e=cv2.dilate(k.astype(np.uint8),np.ones((3,3),np.uint8))>0;c[e&~k]=[24,12,26];return c,e
NR=24
fr=[render(r,s) for r in (-.42,-.21,0,.21,.42) for s in (0,1)]+[render(2*np.pi*k/NR,(k//2)%2) for k in range(NR)]
px=np.vstack([c[e] for c,e in fr]).astype(np.float32);_h=cv2.cvtColor((px[None]/255).astype(np.float32),cv2.COLOR_RGB2HSV)[0];_m=(_h[:,1]>.55)&(_h[:,2]>.5)&(((_h[:,0]>295)&(_h[:,0]<335))|((_h[:,0]>55)&(_h[:,0]<95)));px=np.vstack([px]+[px[_m]]*2);cv2.setRNGSeed(1);_,_,pal=cv2.kmeans(px,15,None,(3,40,.3),4,cv2.KMEANS_PP_CENTERS)
out=[];sheet=[]
for c,e in fr:
    i=np.argmin(((c.reshape(-1,1,3)-pal[None])**2).sum(2),1).reshape(H_,W_)+1;i[~e]=0;out.append(i)
    v=np.full((H_,W_,3),[40,20,60],float);v[e]=pal[i[e]-1];sheet.append(v)
f=np.array(out,np.uint8).reshape(-1);f=f[::2]<<4|f[1::2]
open('ship.h','w').write(f"#define SHW {W_}\n#define SHH {H_}\n#define SHR {NR}\nstatic const unsigned short SHPAL[]={{0,{','.join(str((int(r)>>3)<<11|(int(g)>>2)<<5|int(b)>>3) for r,g,b in pal)}}};\nstatic const unsigned char SHPX[]={{{','.join(map(str,f.tolist()))}}};\n");print('ship bytes',len(f))
cv2.imwrite('ship.png',cv2.resize(np.vstack([np.hstack(sheet[0:6:2]),np.hstack([sheet[6],sheet[8],sheet[5]])])[:,:,::-1].astype(np.uint8),None,fx=5,fy=5,interpolation=cv2.INTER_NEAREST))

cv2.imwrite('roll.png',cv2.resize(np.vstack([np.hstack(sheet[10+r*8:18+r*8]) for r in range(3)])[:,:,::-1].astype(np.uint8),None,fx=2,fy=2,interpolation=cv2.INTER_NEAREST))
