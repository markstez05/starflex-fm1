import sys
from PIL import Image,ImageDraw,ImageFont
import numpy as np
def font(name,path,size,chars):
    f=ImageFont.truetype(path,size); asc,desc=f.getmetrics(); h=asc+desc
    adv=[];off=[];data=[];bw=[]
    for c in chars:
        a=int(round(f.getlength(c))); im=Image.new('L',(a+2,h),0); ImageDraw.Draw(im).text((0,0),c,font=f,fill=255)
        q=(np.array(im).astype(int)+8)//17; off.append(len(data)); adv.append(a); bw.append(a+2)
        v=q.flatten().tolist(); v+= [0]*(len(v)%2)
        data+= [v[i]<<4|v[i+1] for i in range(0,len(v),2)]
    s=f"static const unsigned char {name}_d[]={{{','.join(map(str,data))}}};\nstatic const unsigned char {name}_a[]={{{','.join(map(str,adv))}}};\nstatic const unsigned short {name}_o[]={{{','.join(map(str,off))}}};\n"
    s+=f"static const font_t {name}={{{h},{name}_a,{name}_o,{name}_d}};\n"; print(name,h,len(data),file=sys.stderr); return s
chars=''.join(chr(i) for i in range(32,127))+'€•↑'
big,small=sys.argv[1:3]
o='typedef struct{unsigned char h;const unsigned char*a;const unsigned short*o;const unsigned char*d;}font_t;\n'
o+=font('F_BIG',big,int(sys.argv[3]),chars)+font('F_SM',small,11,chars)+font('F_MD',small,14,chars)
open('assets.h','w').write(o)
