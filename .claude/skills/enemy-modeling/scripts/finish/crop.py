import sys; from PIL import Image
o=sys.argv[1]; I=[]
for a in sys.argv[2:]:
    p,b=a.rsplit('@',1); I.append(Image.open(p).convert('RGB').crop(tuple(int(x) for x in b.split(','))).resize((760,int(760*(lambda q:(q[3]-q[1])/(q[2]-q[0]))([int(x) for x in b.split(',')]))),Image.LANCZOS))
S=Image.new('RGB',(760*len(I),max(i.height for i in I))); [S.paste(i,(760*k,0)) for k,i in enumerate(I)]; S.save(o)
