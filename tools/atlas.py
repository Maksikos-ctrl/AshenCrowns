"""Rebuild paired cartographic layers, province ID mask and starting data from the project root."""
import random, math,json
import numpy as np
from scipy.ndimage import gaussian_filter,distance_transform_edt
from PIL import Image,ImageDraw,ImageFont
random.seed(847); rng=np.random.default_rng(847)
W,H=1080,792
Y,X=np.mgrid[:H,:W]
sites=[None]*60
grid=[range(21,31),[31,32,1,2,3,4,5,51,52,53],[33,34,6,7,8,9,10,54,55,56],[35,36,37,11,12,13,14,15,57,58],[38,39,40,16,17,18,19,20,59,60],range(41,51)]
for a,row in enumerate(grid):
 for b,id in enumerate(row):
  sites[id-1]=(84+b*101+random.randint(-8,8),90+a*122+random.randint(-12,12))
names='Ветрогор Листвен Гранитный Яр Сайгат Ургун Белая Гавань Ровенгард Вереск Алтын Карасай Лесогор Тихий_Брод Кезен Ордахан Тургай Камыши Сольвейн Тумар Кашар Аксай'.replace('Гранитный Яр','Гран-Яр').replace('Белая Гавань','Белогор').split()
terrain='глгсс ррлсг лрсрс ргрсг'.replace(' ','')
names+='Скарн Фьорд Илва Нордхолм Виндаль Рогн Вестур Снежный Ледар Бьерн Лирос Мистра Порто Велин Марента Купол Севра Долина Талер Сора Лумен Жарен Златов Нимб Соларис Пламя Элион Обет Сафра Аурис Дорн Кряж Сланец Феррум Дурн Холм Камень Страж Клинок Гром'.split()
terrain+='лглрглрлглррлррлррлрсррсрлсрсргглггглггг'
landtypes=dict(г='Горы',л='Леса',р='Равнины',с='Степь')
resources=dict(г=['Железо','Камень'],л=['Меха','Древесина'],р=['Зерно','Лён'],с=['Кони','Шерсть'])
provs=[]
for i,(x,y) in enumerate(sites):
 t=terrain[i];cap=i in [6,13,24,34,44,54]
 provs.append(dict(id=i+1,name=names[i].replace('_',' '),owner='arden' if i in [0,1,2,5,6,7,10,11,15,16] else 'karhan' if i<20 else ['skeld','velmar','solaris','durn'][i//10-2],x=x,y=y,terrain=landtypes[t],resource=random.choice(resources[t]),population=19200 if cap else random.randrange(48,151)*100,loyalty=random.randint(54,85),rate=10,building='Крепость' if cap else {'г':'Рудник','л':'Лесопилка','р':'Мельница','с':'Конный двор'}[t]))
json.dump(provs,open('data/provinces.json','w'),ensure_ascii=False,indent=2)
def noise(s):
 a=gaussian_filter(rng.normal(size=X.shape),s);return a/a.std()
n=noise(26);m=noise(7);f=noise(2);grain=rng.normal(size=X.shape)
x=X+10*n+4*m+1.6*f;y=Y+11*noise(22)+5*noise(6)+2*noise(2)
ids=np.zeros(X.shape,dtype=np.uint8);dist=X*0+1e10
for i,(cx,cy) in enumerate(sites):
 d=(x-cx)**2+(y-cy)**2;ids[d<dist]=i+1;dist=np.minimum(d,dist)
land=(((x-535)/500)**4+((y-395)/350)**4+.048*n+.027*m+.009*f<1)|(dist<54**2)
for a,b in sites:
 for c,d in sites:
  if math.hypot(a-c,b-d)<151: land|=((X-(a+c)/2)**2+(Y-(b+d)/2)**2<39**2)
land=gaussian_filter(land.astype(float),3)>.5
from scipy.ndimage import label
coasts,_=label(land)
land=coasts==coasts[320,493]
ids[~land]=0
for i,(a,b) in enumerate(sites):
 parts,_=label(ids==i+1)
 ids[(parts>0)&(parts!=parts[b,a])]=0
nearest=distance_transform_edt(ids==0,return_distances=False,return_indices=True)
ids[land]=ids[tuple(nearest)][land]
Image.fromarray(ids).save('assets/regions.png')
depth=distance_transform_edt(~land);shore=distance_transform_edt(land)
def field(c):return np.array(c,dtype=float)[None,None,:]+np.zeros((H,W,1))
sea=field([30,62,72])+(np.exp(-depth/53)*40+grain*3+n*3+m*1.7)[:,:,None]
for k in [4,10,18,31]:sea[abs(depth-k)<.55]+=18
sea[(X%72==0)|(Y%72==0)]+=6
colors={'г':[164,151,126],'л':[122,150,106],'р':[192,185,124],'с':[210,177,106]}
for mode in ['political','terrain']:
 random.seed(131)
 base=field([206,183,140])
 for i,p in enumerate(provs):
  base[ids==i+1]=colors[terrain[i]] if mode=='terrain' else [206,183,140]
 base=gaussian_filter(base,(3,3,0)) if mode=='terrain' else base
 base+=(grain*5+n*6+m*4+f*2+np.clip(12-shore,0,12)*2.5)[:,:,None]
 base[~land]=sea[~land];base[shore==1]=[239,209,149]
 im=Image.fromarray(np.uint8(np.clip(base,0,255))).resize((W*2,H*2),Image.Resampling.BICUBIC)
 dr=ImageDraw.Draw(im,'RGBA')
 def pts(P):return [(round(a*2),round(b*2)) for a,b in P]
 def line(P,c,w=1):dr.line(pts(P),c,width=max(1,int(2*w)),joint='curve')
 def poly(P,c):dr.polygon(pts(P),fill=c)
 def valid(a,b,margin=15):
  a=int(a);b=int(b)
  return 0<a<W and 0<b<H and shore[b,a]>margin and all(abs(a-cx)>40 or abs(b-cy)>27 for cx,cy in sites)
 for _ in range(900):
  a=random.randrange(W);b=random.randrange(H)
  if depth[b,a]>18:line([(a-4,b),(a,b+1),(a+5,b)],(190,216,198,45),.5)
  elif valid(a,b):line([(a-2,b),(a,b+1),(a+3,b-1)],(74,58,32,55),.55)
 for i,(cx,cy) in enumerate(sites):
  for j,(xx,yy) in enumerate(sites[:i]):
   if math.hypot(xx-cx,yy-cy)<145:
    for k in range(0,100,4):
     def at(t):return (cx+(xx-cx)*t,cy+(yy-cy)*t+9*math.sin(6.28*t))
     if shore[int(at(k/100)[1]),int(at(k/100)[0])]>4:line([at(k/100),at((k+2)/100)],(62,42,27,118),1)
 for path in [[(458,60),(439,158),(422,220),(457,270),(419,386),(462,464),(482,549),(526,607),(493,720),(486,758)],[(67,410),(215,384),(316,400),(419,386)],[(792,42),(791,231),(809,294),(773,366),(831,460),(835,545),(810,708)]]:
  P=[]
  for a,b in zip(path,path[1:]):
   for k in range(40):
    t=k/40;xx=a[0]+(b[0]-a[0])*t+math.sin(t*12)*4;yy=a[1]+(b[1]-a[1])*t+math.sin(t*8)*3
    if land[int(yy),int(xx)]:P.append((xx,yy))
  line(P,'#c7c594',4);line(P,'#3a7884',2.6);line(P,'#8dc1bf',.85)
 for a,b in sorted([(random.randrange(30,W-30),random.randrange(40,H-30)) for _ in range(2350)],key=lambda p:p[1]):
  if not valid(a,b,18):continue
  t=terrain[ids[b,a]-1]
  if t=='г' and random.random()<.39:
   h=random.randrange(10,25);u=h*.78
   poly([(a-u,b),(a,b-h),(a+u,b)],'#635b48');poly([(a-u+2,b-1),(a,b-h+2),(a+2,b-4)],'#b9aa86')
   poly([(a-h*.38,b-h*.5),(a,b-h),(a+h*.35,b-h*.55),(a,b-h*.69),(a-2,b-h*.55)],'#efdfb9')
  elif t=='л' or random.random()<.055:
   for j in range(3):
    xx=a+random.randrange(-7,8);yy=b+random.randrange(-5,5);h=random.randrange(6,13)
    poly([(xx-4,yy),(xx,yy-h),(xx+4,yy)],'#314d3d');line([(xx,yy),(xx,yy+2)],'#574936');line([(xx-2,yy-2),(xx,yy-h+2)],'#668061')
 # Engraved compass
 a,b=36,375
 for rad in [26,30]:dr.ellipse(pts([(a-rad,b-rad),(a+rad,b+rad)]),outline='#a89f7f',width=2)
 for j in range(8):
  ang=j*math.pi/4
  def polar(r,t):return a+math.cos(t)*r,b+math.sin(t)*r
  tip=polar(38 if j%2==0 else 21,ang)
  for s in [-1,1]:poly([(a,b),tip,polar(8,ang+s*.52)],'#f5d492' if s==1 else '#997c55')
 dr.text((72,670),'С',font=ImageFont.truetype('assets/DejaVuSerif-Bold.ttf',26),anchor='mm',fill='#f5d492')
 im.resize((W,H),Image.Resampling.LANCZOS).save('assets/'+mode+'.png')
