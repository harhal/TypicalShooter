import sys; from PIL import Image
o,c,w=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); I=[Image.open(p).convert('RGB') for p in sys.argv[4:]]; I=[i.resize((w,int(i.height*w/i.width))) for i in I]; h=max(i.height for i in I); r=-(-len(I)//c); S=Image.new('RGB',(w*c,h*r)); [S.paste(i,(k%c*w,k//c*h)) for k,i in enumerate(I)]; S.save(o)
