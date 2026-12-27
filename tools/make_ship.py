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
def wing(P,w0,w1,t,cols,edge,n=22,m=6):   # a crescent: 3d bezier spine, the blade lies across it and tapers to the tip
    P=[np.array(q,float) for q in P]
    def V(i,j,s):
        u=i/n;c=P[0]*(1-u)**3+3*P[1]*u*(1-u)**2+3*P[2]*u*u*(1-u)+P[3]*u**3;d=3*(P[1]-P[0])*(1-u)**2+6*(P[2]-P[1])*u*(1-u)+3*(P[3]-P[2])*u*u;d[2]=0;d/=np.linalg.norm(d)+1e-9
        k=np.array([-d[1],d[0],0]);k=k if P[0][0]>0 else -k;v=j/m-.5;w=(w0*(1-u)+w1*u)*(1 if u<.68 else np.sqrt(max(0.02,1-((u-.68)/.32)**2)));q=c+k*v*w;return q+[0,0,s*t*np.sqrt(max(0,1-4*v*v*.9))/2]
    for i in range(n):
        for j in range(m):
            for s_ in (1,-1): quad(V(i,j,s_),V(i+1,j,s_),V(i+1,j+1,s_),V(i,j+1,s_),cols((i+.5)/n,(j+.5)/m))
        for j in (0,m): quad(V(i,j,1),V(i+1,j,1),V(i+1,j,-1),V(i,j,-1),edge)
def build(sp):
    T.clear()
    # one round armoured hull
    ell((0,0,.8),(14.5,16.5,10.8),O,lambda q,p:SD if q[2]<-.62 else DK if (q[2]<-.5 and abs(p[0])<4) else (OD if abs(p[1]+9)<.8 or abs(p[1]-2.5)<.6 else (SI if abs(p[0])<.9 and -8<p[1]<1 and q[2]>0 else O)),n=22)
    for m in (-1,1):
        ell((m*10.5,-6,-.6),(6.0,10,5.0),O,lambda q,p:SD if q[2]<-.3 else (OD if abs(p[1]+2)<.7 else O))
        # one wing a side: wide, round at the end, lifting a little like a manta's
        w1=lambda u,v,m=m:(DK if (m<0 and .44<u<.58 and .34<v<.62) else SL if (m>0 and .40<u<.54 and .5<v<.8) else SI if .70<u<.735 else OD if .27<u<.30 or .10<v<.16 else O)
        wing([(m*6,-2.5,.2),(m*18,-1.5,.7),(m*30,-4,1.2),(m*39,-9,1.4)],27,17,2.0,w1,OD,n=30,m=14)
        # engines
        cyl((m*7.5,-17.5,-.6),(0,1,0),3.6,3.6,2,PK,cap=HOT,em=1); cyl((m*7.5,-16,-.6),(0,1,0),5.0,5.8,10,SD,cap=PK,em=1); cyl((m*7.5,-16.2,-.6),(0,1,0),5.5,5.5,2.2,SI)
        # tape reels on its back: the ship runs on music
        cyl((m*4.6,-7,9.6),(0,-.32,1),4.3,4.3,1.8,SD,cap2=DK); cyl((m*4.6,-7,9.7),(0,-.32,1),3.5,3.5,2.2,SI,n=24,cap2=lambda j:SI if ((j+sp*4)%8)<4 else DK); cyl((m*4.6,-7,9.8),(0,-.32,1),1.1,1.1,2.6,O,cap2=O)
    ell((0,7.5,8.0),(6.4,6.6,4.6),CY,lambda q,p:OD if q[1]<-.72 else CY)
W_,H_=92,72;SS=5
def render(roll,sp):
    build(sp);a=roll;pt=np.radians(30);yaw=0
    R=np.array([[np.cos(a),0,np.sin(a)],[0,1,0],[-np.sin(a),0,np.cos(a)]]);C=np.array([[1,0,0],[0,np.cos(pt),np.sin(pt)],[0,-np.sin(pt),np.cos(pt)]])
    w,h=W_*SS,H_*SS;img=np.zeros((h,w,3));zb=np.full((h,w),-1e9);al=np.zeros((h,w),bool);L=np.array([-.45,.35,.85]);L/=np.linalg.norm(L);sc=1.12*SS
    for a_,b_,c_,col,em in T:
        q=[C@(R@p) for p in (a_,b_,c_)];n=np.cross(q[1]-q[0],q[2]-q[0]);ln=np.linalg.norm(n)
        if ln<1e-9: continue
        n/=ln; n=n if n[2]>0 else -n
        l=.42+.75*max(0,n@(C@L)); s=np.array([[w/2+p[0]*sc*1.0,h*.47-p[1]*sc] for p in q])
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
px=np.vstack([c[e] for c,e in fr]).astype(np.float32);cv2.setRNGSeed(1);_,_,pal=cv2.kmeans(px,15,None,(3,40,.3),4,cv2.KMEANS_PP_CENTERS)
out=[];sheet=[]
for c,e in fr:
    i=np.argmin(((c.reshape(-1,1,3)-pal[None])**2).sum(2),1).reshape(H_,W_)+1;i[~e]=0;out.append(i)
    v=np.full((H_,W_,3),[40,20,60],float);v[e]=pal[i[e]-1];sheet.append(v)
f=np.array(out,np.uint8).reshape(-1);f=f[::2]<<4|f[1::2]
open('ship.h','w').write(f"#define SHW {W_}\n#define SHH {H_}\n#define SHR {NR}\nstatic const unsigned short SHPAL[]={{0,{','.join(str((int(r)>>3)<<11|(int(g)>>2)<<5|int(b)>>3) for r,g,b in pal)}}};\nstatic const unsigned char SHPX[]={{{','.join(map(str,f.tolist()))}}};\n");print('ship bytes',len(f))
cv2.imwrite('ship.png',cv2.resize(np.vstack([np.hstack(sheet[0:6:2]),np.hstack([sheet[6],sheet[8],sheet[5]])])[:,:,::-1].astype(np.uint8),None,fx=5,fy=5,interpolation=cv2.INTER_NEAREST))

cv2.imwrite('roll.png',cv2.resize(np.vstack([np.hstack(sheet[10+r*8:18+r*8]) for r in range(3)])[:,:,::-1].astype(np.uint8),None,fx=2,fy=2,interpolation=cv2.INTER_NEAREST))
