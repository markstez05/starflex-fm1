from PIL import Image;import numpy as np
im=Image.open('logo.png').convert('RGBA'); im=im.crop(im.getbbox()); w=216; hh=round(im.height*w/im.width)
im=im.resize((w,hh),Image.LANCZOS); bg=Image.new('RGBA',im.size,(17,10,20,255)); bg.alpha_composite(im); a=np.array(bg)[:,:,:3].astype(int)
al=np.array(im)[:,:,3]
px=((a[:,:,0]>>3)<<11)|((a[:,:,1]>>2)<<5)|(a[:,:,2]>>3); px[al<40]=0x0821
open('logo.h','w').write(f"#define LOGO_W {w}\n#define LOGO_H {hh}\nstatic const unsigned short LOGO[]={{{','.join(map(str,px.flatten().tolist()))}}};\n"); print('logo',w,hh,w*hh*2)
