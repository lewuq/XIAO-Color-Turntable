"""Regenerate the artwork and print sheets with Python 3, resvg-py and reportlab."""
from pathlib import Path
from math import sin, cos, pi
from io import BytesIO
from random import Random
import resvg_py
from reportlab.pdfgen import canvas
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfbase.cidfonts import UnicodeCIDFont
import os

BASE=Path(__file__).resolve().parent
out=BASE/'svg'
out.mkdir(exist_ok=True)
names=[
 ('潮汐月','Tidal Moon','Air'),('晚风花田','Wildflower Radio','Pop'),('蓝山日出','First Light','Classical'),
 ('柑橘电台','Citrus FM','Hip-hop'),('流星邮局','Meteor Mail','Western'),('睡莲池','Lily Pond','R&B'),
 ('糖果星球','Candy Orbit','Music Box'),('海底漫游','Coral Club','Air'),('落日公路','Sunset Drive','Western'),
 ('纸风车','Paper Pinwheel','Pop'),('雨夜霓虹','Neon Rain','R&B'),('火鸟之舞','Firebird','Hip-hop'),
 ('琉璃花窗','Rose Window','Classical'),('雪山极光','Aurora','Air'),('蘑菇森林','Tiny Forest','Music Box')]
red,orange,yellow,green,cyan,blue,violet='EE2545 FF752E FFDB33 26B960 00C9D8 264DEE 9639DB'.split()
ink,cream,pink,mint,sky,plum='202469 FFF6D7 FF6099 80F0B4 68DFFA 562794'.split()
colors=[red,orange,yellow,green,cyan,blue,violet]
art=[]
def add(x):art.append(x)
def circ(x,y,r,c):add(f'<circle cx="{x:g}" cy="{y:g}" r="{r:g}" fill="#{c}"/>')
def oval(x,y,w,h,c,a=0):add(f'<ellipse rx="{w:g}" ry="{h:g}" fill="#{c}" transform="translate({x:g} {y:g}) rotate({a:g})"/>')
def path(d,c):add(f'<path d="{d}" fill="#{c}"/>')
def line(d,c,w=3):add(f'<path d="{d}" stroke="#{c}" stroke-width="{w:g}" fill="none" stroke-linecap="round" stroke-linejoin="round"/>')
def box(x,y,w,h,c):add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="#{c}"/>')
def group(x=0,y=0,a=0,k=1):add(f'<g transform="translate({x:g} {y:g}) rotate({a:g}) scale({k:g})">')
def end():add('</g>')
def dot(t,r):return r*cos(t),r*sin(t)
def shape(pts):return 'M'+' '.join(f'{x:.2f},{y:.2f}' for x,y in pts)
def star(x,y,r,c):
 group(x,y,0,r/30);path('M0 -30 Q3 -3 25 0 Q3 3 0 30 Q-3 3 -25 0 Q-3 -3 0 -30',c);end()
def skybits(n,col,limit=300):
 for i in range(n):
  x,y=rng.randint(-290,290),rng.randint(-290,limit)
  if i%6:circ(x,y,rng.randint(1,4),col)
  else:star(x,y,rng.randint(8,20),col)
def wave(y,amp,c,phase=0,period=80,tilt=0):
 path(shape([(x,y+tilt*x+amp*sin(x/period+phase)+amp*.3*sin(x/28+phase)) for x in range(-330,331,6)])+' L330 340 H-330Z',c)
def petal(x,y,k,c,n=7,mid=yellow):
 group(x,y,0,k)
 for j in range(n):
  group(a=j*360/n);oval(0,-24,12,23,c);end()
 circ(0,0,14,mid);circ(-4,-5,4,cream);end()
def leaf(x,y,k,a,c):
 group(x,y,a,k);path('M0 0 Q-52 -64 0 -109 Q54 -49 0 0',c);line('M0 0 V-80',ink,2);end()
def moon(x,y,r,c,bg):
 circ(x,y,r,c);circ(x+r*.36,y-r*.28,r*.81,bg)
def peak(x,y,w,h,c,ice):
 group(x,y);path(f'M{-w} {h} L0 0 {w} {h}Z',c)
 path(f'M0 0 L{w} {h} H0Z',ink)
 path(shape([(-.31*w,.31*h),(0,0),(.35*w,.35*h),(.13*w,.24*h),(.05*w,.37*h),(-.09*w,.19*h)])+' Z',ice);end()
def trees(y,c):
 for x in range(-310,311,32):
  group(x,y+rng.randint(-15,15),0,rng.uniform(.55,1.35))
  path('M0 -90 L-17 -49 H-10 L-24 -21 H-16 L-31 10 H31 L16 -21 H24 L10 -49 H17Z',c)
  box(-4,0,8,22,c);end()
def ridge(y,c):
 path(shape([(x,y+rng.randint(-80,25)) for x in range(-320,321,40)])+' V310 H-320Z',c)
def bands(cols,offset=0):
 for i,c in enumerate(cols):box(-320,-320+i*640/len(cols)+offset,640,641/len(cols),c)

def scene(i):
 global rng
 rng=Random(117+i)
 art.clear()
 circ(0,0,311,[blue,mint,orange,red,ink,blue,pink,cyan,red,cream,plum,plum,ink,ink,green][i])
 if i==0:
  skybits(72,sky,0);moon(-72,-122,118,yellow,blue)
  for x,y in [(89,-159),(170,-65),(-213,-89),(47,-212)]:star(x,y,22,cream)
  for j,c in enumerate([cyan,mint,green,blue,sky,ink,cyan]):
   wave(-22+j*49,30,c,j*.93,74,-.15)
  for j in range(27):
   x=rng.randint(-240,240);y=rng.randint(30,250)
   line(f'M{x} {y} q15 -6 32 -2',cream,2)
  path('M107 13 L107 -78 L46 13Z',cream);path('M115 13 L115 -56 L160 13Z',pink);path('M44 21 H173 L151 43 H59Z',orange)
 if i==1:
  circ(138,-137,82,yellow);wave(-38,55,green);wave(28,26,cyan,2);wave(112,42,green,1)
  for x,y,k,c in [(-178,-108,1.74,red),(19,-175,1.35,orange),(164,18,2.14,cream),(-49,45,1.73,pink),(-231,96,1.1,yellow),(42,192,2.08,red),(222,142,1.02,orange),(-112,200,1.02,violet)]:
   line(f'M{x} {y} q55 84 14 280',ink,5);leaf(x+16,y+112,k*.62,-55,ink);leaf(x+18,y+122,k*.59,54,mint)
   petal(x,y,k,c,8,orange if c==yellow else yellow)
  for x,y in [(100,-97),(-73,-158),(226,-90),(-153,90)]:petal(x,y,.45,blue,5,cream)
 if i==2:
  bands([pink,red,orange,yellow,cyan,blue,violet])
  circ(-45,-97,138,yellow)
  for x,y in [(-165,-179),(146,-98),(30,-209)]:oval(x,y,72,6,cream);oval(x+53,y+16,36,3,cream)
  peak(-174,-78,203,232,violet,cream);peak(115,-145,234,302,blue,cream)
  peak(-28,-36,210,238,cyan,cream);wave(90,39,green,1)
  path('M-30 93 C290 148 -260 186 174 338 H-43 C-272 135 173 167 -30 93',sky)
  for x,y in [(58,-164),(92,-191),(125,-172)]:line(f'M{x} {y} q11 0 15 9 q5 -9 16 -9',ink,4)
 if i==3:
  for x in range(-300,310,45):
   for y in range(-300,310,45):circ(x,y,3,pink)
  for j,(x,y,r,c,d) in enumerate([(-196,-175,136,orange,yellow),(125,-157,140,green,mint),(-38,48,151,orange,yellow),(209,108,109,red,pink),(-190,225,102,green,mint),(74,267,90,yellow,orange)]):
   group(x,y,j*17,r/100);circ(0,0,100,c);circ(0,0,91,cream)
   for a in range(9):
    group(a=a*40);path('M0 -8 L-26 -79 Q0 -90 26 -79Z',c if a%3 else d);oval(0,-53,2,8,cream,5);end()
   end()
  for x,y,a in [(0,-120,-37),(166,0,-60),(-196,12,-70),(-77,235,21)]:leaf(x,y,.98,a,green)
 if i==4:
  skybits(136,sky)
  group(a=-34)
  for j,(x,y,c) in enumerate([(-90,-215,red),(75,-137,orange),(-159,-54,yellow),(167,21,cyan),(-18,97,violet),(81,195,pink)]):
   path(f'M{x} {y-35} L{x+325} {y} L{x} {y+35}Z',c);circ(x,y,35,c);star(x,y,27,cream)
   line(f'M{x+42} {y+1}h84',cream,2)
  end()
  for x,y,r,c in [(121,-140,55,violet),(-131,174,45,orange)]:
   group(x,y,-25);circ(0,0,r,c);line(f'M{-r} -4 C-177 25 181 19 {r} -5',yellow,9);end()
 if i==5:
  for j in range(13):wave(-315+54*j,22,[blue,cyan,sky][j%3],j)
  for x,y,k,a in [(-172,-124,1.14,-35),(115,-170,.94,91),(214,45,1.1,-54),(-39,101,1.28,59),(-214,147,.71,-22),(139,208,.83,26)]:
   group(x,y,a,k);circ(0,0,95,green);path('M0 0 L80 -72 L98 -20Z',cyan)
   for b in [15,65,115,165,215,265]:line(shape([(0,0),dot(b*pi/180,88)]),mint,2)
   end()
  for x,y,k in [(-128,-105,1.5),(142,45,1.6),(-33,181,1.17),(46,-203,.8)]:
   petal(x,y,k,pink,10);petal(x,y,k*.68,cream,7,orange)
 if i==6:
  skybits(60,cream)
  for a,c in [(-32,violet),(48,orange),(90,red)]:
   group(a=a);add(f'<ellipse rx="283" ry="154" stroke="#{c}" stroke-width="12" fill="none"/>');end()
  group(a=-26);circ(0,0,163,blue)
  for i2 in range(5):
   y=-115+i2*55
   line(f'M-116 {y}q100 41 232 -4',[yellow,cyan,green,sky,violet][i2],24)
  line('M-169 -47 C-520 94 481 127 167 -40',yellow,30);end()
  for x,y,r,c in [(134,-172,48,orange),(-192,-81,45,mint),(52,210,60,violet),(-162,153,24,blue),(240,80,34,red)]:
   circ(x,y,r,c);circ(x-r*.34,y-r*.45,r*.17,cream)
 if i==7:
  for j,c in enumerate([sky,cyan,blue,ink]):wave(-200+j*131,26,c,j)
  for x in range(-280,300,60):
   c=rng.choice([green,mint,violet])
   for a in [-30,6,30]:leaf(x,279,rng.uniform(1,2.1),a,c)
  for x,y,k,a,c,d in [(-69,-144,1.32,14,orange,yellow),(89,23,-1.35,-16,pink,red),(-99,116,.83,9,yellow,orange),(157,-160,-.68,-31,green,mint)]:
   group(x,y,a);add(f'<g transform="scale({k} {abs(k)})">')
   path('M-50 0 L-109 -44 L-105 41Z',d);oval(0,0,71,42,c);oval(-12,0,12,40,d);oval(-37,0,6,33,cream)
   circ(38,-8,9,cream);circ(41,-7,5,ink);line('M51 9 Q57 13 62 8',ink,3);end();end()
  for _ in range(37):
   x,y=rng.randint(-275,275),rng.randint(-245,160)
   circ(x,y,6,cream);circ(x,y,4,cyan)
 if i==8:
  bands([plum,violet,pink,red,orange,yellow])
  circ(2,-70,145,yellow)
  for y in range(-90,60,27):box(-152,y,310,6,orange)
  ridge(48,red);ridge(96,violet);wave(103,28,plum)
  path('M-4 75 Q-90 78 -285 340 H305 Q150 126 36 75Z',ink)
  path('M-4 75 Q-134 121 -292 340 H-262 Q-138 136 -4 75',cyan)
  path('M36 75 Q181 138 303 340 H272 Q156 145 36 75',pink)
  for y in [83,100,130,182,258]:path(f'M10 {y}h{y/17}l6 {y/5}h{-y/12}Z',cream)
  for x,y,k,a in [(-171,160,1.26,-12),(177,142,1.05,17),(-124,96,.58,-6)]:
   group(x,y,a,k);path('M-12 0 Q13 -105 0 -185 Q34 -96 8 0',ink)
   for b in [-110,-70,-23,46,87,127]:
    group(0,-178,b);path('M0 0 Q-32 -61 0 -110 Q-5 -47 14 -16Z',ink);end()
   end()
 if i==9:
  for j in range(14):
   group(a=j*360/14)
   path('M0 0 Q-144 -144 -39 -347 L128 -329 Q-101 -240 0 0',colors[(j*3)%7])
   path('M0 0 Q-82 -131 54 -350 L146 -340 Q-18 -198 0 0',colors[(j*3+1)%7])
   line('M-21 -86 Q-22 -171 48 -254',cream,3)
   star(19,-217,14,cream);end()
  petal(0,0,1.67,cream,12,orange)
 if i==10:
  circ(-91,-127,134,pink);moon(92,-158,66,yellow,plum)
  for j in range(58):
   x,y=rng.randint(-280,280),rng.randint(-280,0);line(f'M{x} {y}l-10 23',sky,2)
  for j in range(12):
   x=-301+j*51;h=rng.randint(36,195);c=[ink,blue,violet][j%3];box(x,53-h,53,h,c)
   for y in range(65-h,32,19):
    for cx in (x+8,x+30):box(cx,y,11,8,rng.choice([yellow,cyan,pink,plum]))
  box(-310,53,620,260,ink)
  for j in range(178):
   x=rng.randint(-295,295);y=rng.randint(65,294)
   line(f'M{x} {y}h{rng.randint(9,40)}',[red,violet,orange,pink,cyan,blue][int((x+300)/50)%6],rng.randint(3,12))
  line('M-48 41 V112 q-20 29 -33 0',cream,7)
  group(-48,37,-12);path('M-124 0 Q0 -197 124 0 Q90 -24 56 0 Q0 -21 -58 0 Q-92 -21 -124 0',red)
  path('M-58 0 Q0 -194 56 0 Q0 -21 -58 0',orange);end()
 if i==11:
  skybits(88,orange)
  for a in [-112,-87,-61,-34,-10,15,41]:
   group(0,115,a);path('M0 0 Q-161 -126 0 -322 Q-46 -146 0 0',red);path('M0 0 Q-116 -125 -21 -281 Q-87 -125 0 0',orange);end()
  for k,c in enumerate([pink,orange,yellow,red,cream]):
   group(0,119,-35+k*19,.85-.08*k)
   path('M0 0 Q-174 -139 32 -365 Q-27 -216 24 -144 Q116 -35 0 0',c);end()
  path('M-211 187 Q45 184 84 -72 Q110 -208 195 -131 L252 -107 L185 -91 Q127 207 -211 187',cyan)
  path('M-253 231 Q89 48 136 -31 Q92 209 -253 231',blue)
  path('M184 -131 L252 -107 L185 -91Z',yellow);circ(158,-130,10,ink);circ(155,-134,3,cream)
  for j in range(5):line(f'M-100 {204+j*11} Q95 {179+j*12} 162 66',pink,4)
 if i==12:
  for j in range(12):
   group(a=30*j)
   path('M0 -116 Q-78 -201 0 -290 Q78 -201 0 -116',colors[(j*2)%7])
   path('M0 -154 Q-39 -205 0 -257 Q39 -205 0 -154',colors[(j+3)%7])
   circ(0,-216,13,yellow);star(0,-185,10,cream);group(a=15)
   path('M0 -160 L-24 -253 L0 -292 L24 -253Z',colors[(j+5)%7]);circ(0,-254,11,cream);end()
   end()
  circ(0,0,134,yellow);circ(0,0,126,ink);petal(0,0,2.51,red,12,orange);petal(0,0,1.71,orange,12,yellow);petal(0,0,.97,cream,7,blue)
 if i==13:
  skybits(92,cream)
  for j,c in enumerate([violet,blue,cyan,green,mint,cyan,blue,plum]):
   wave(-221+j*33,61,c,j*.24,79,-.28)
  for x,y in [(-167,-131),(85,-72),(225,-94),(-22,-153)]:star(x,y,22,cream)
  peak(-158,-50,188,203,blue,cream);peak(41,-74,159,217,violet,sky);peak(202,-42,169,242,blue,cream)
  wave(110,18,sky);trees(164,ink);wave(169,25,cream,1);wave(212,26,cyan,1);trees(282,blue);wave(277,12,ink)
 if i==14:
  circ(0,-58,210,yellow)
  for j in range(21):
   group(a=j*360/21);leaf(0,-126,rng.uniform(1.15,1.8),rng.randint(-32,32),[mint,cyan,green,ink][j%4]);end()
  wave(101,33,green)
  for x,y,k,a,c in [(-130,136,.85,-23,orange),(0,117,1.52,8,red),(165,167,.72,21,violet),(-51,236,.53,-13,pink)]:
   group(x,y,a,k)
   path('M-23 0 Q-57 -32 -20 -120 H20 Q10 -80 37 -27 Q38 2 -23 0',cream)
   path('M-115 -114 Q-26 -295 76 -165 Q102 -129 115 -114 Q0 -72 -115 -114',c)
   oval(-3,-113,102,12,orange)
   for u,v,r in [(-76,-139,10),(-38,-178,17),(11,-151,13),(30,-190,9),(72,-142,9)]:circ(u,v,r,cream)
   end()
  for x,y in [(-143,191),(69,237),(200,123),(-186,81)]:petal(x,y,.68,cream,6,orange)
  for x,y in [(-145,-155),(132,-135),(-206,-88)]:star(x,y,22,cream)
 return ''.join(art)

def tile(i):
 return f'<g clip-path="url(#disc{i})">'+scene(i)+f'</g><circle r="299.5" fill="none" stroke="#1b2443" stroke-width="1"/><circle r="18" fill="white" stroke="#1b2443" stroke-width="1"/>'

def make():
 fontfile=Path(os.environ.get('CJK_FONT','C:/Windows/Fonts/msyh.ttc'))
 if fontfile.exists():pdfmetrics.registerFont(TTFont('CJK',str(fontfile),subfontIndex=0))
 else:pdfmetrics.registerFont(UnicodeCIDFont('STSong-Light'))
 pdf=canvas.Canvas(str(BASE/'Color-Records-A4.pdf'),pagesize=A4,pageCompression=1)
 pdf.setTitle('XIAO Color Turntable | Paper Records 01 - 15')
 pdf.setAuthor('XIAO Color Turntable')
 def text(x,y,s,size=10,font='Helvetica',col='1B2443'):
  pdf.setFillColor('#'+col);pdf.setFont('CJK' if fontfile.exists() and font=='STSong-Light' else font,size)
  pdf.drawString(x*mm,(297-y)*mm,s)
 def rule(x,y,l):
  pdf.setStrokeColor('#1B2443');pdf.setLineWidth(.52)
  for a,b,c,d in [(x,y,x+l,y),(x,y-1,x,y+1),(x+l,y-1,x+l,y+1)]:
   pdf.line(a*mm,(297-b)*mm,c*mm,(297-d)*mm)
 def header():
  text(12,11,'XIAO   /   PAPER RECORDS',10,'Helvetica-Bold')
  text(79,11,'120 mm    /    7.2 mm',9)
  text(146,11,'A4     100%     '+str(i//2+1).zfill(2)+'  /  08',9,'Helvetica-Bold')
 def footer():
  text(12,288,'按实际大小打印，关闭缩放。沿圆周剪下并挖空中孔。',9,'STSong-Light')
  text(116,288,'50 mm',9);rule(140,287,50)
  pdf.showPage()
 gallery=['<svg xmlns="http://www.w3.org/2000/svg" width="1500" height="1070" viewBox="0 0 1500 1070"><rect width="100%" height="100%" rx="29" fill="#10132a"/>']
 for i,(cn,en,style) in enumerate(names):
  clip=f'<defs><clipPath id="disc{i}"><circle r="300"/></clipPath></defs>'
  obj=tile(i)
  src='<svg xmlns="http://www.w3.org/2000/svg" width="120mm" height="120mm" viewBox="-300 -300 600 600">'+clip+obj+'</svg>'
  (out/f'{i+1:02d}.svg').write_text(src,encoding='utf-8')
  x=150+(i%5)*300;y=158+(i//5)*350
  gallery.append(clip+f'<g transform="translate({x} {y}) scale(.435)">{obj}</g><text x="{x}" y="{y+171}" text-anchor="middle" fill="#eff3ff" font-family="Arial" font-size="22" font-weight="bold">{i+1:02d}   {en}</text>')
  if not i%2:header()
  y=79+(i%2)*133
  image=BytesIO(resvg_py.svg_to_bytes(svg_string=src.replace('120mm','600'),width=1800,height=1800,skip_system_fonts=True))
  pdf.drawImage(ImageReader(image),45*mm,(297-y-60)*mm,width=120*mm,height=120*mm,mask='auto')
  text(12,y-10,f'{i+1:02d}',20,'Helvetica-Bold')
  text(12,y,cn,12,'STSong-Light')
  text(12,y+7,en,9)
  text(169,y-5,'PRESET',8,'Helvetica-Bold')
  text(169,y+3,style,10)
  if i%2:footer()
 gallery.append('</svg>')
 (BASE/'gallery.png').write_bytes(resvg_py.svg_to_bytes(svg_string=''.join(gallery)))
 text(21,173,'COLOR CHECK    /    07',15,'Helvetica-Bold')
 text(21,184,'先在相同距离用白色区域校准，再逐个测试色块。',12,'STSong-Light')
 for j,c in enumerate(colors):
  pdf.setFillColor('#'+c);pdf.rect((21+24*j)*mm,68*mm,21*mm,33*mm,fill=1,stroke=0)
  text(27+24*j,236,['Do','Re','Mi','Fa','Sol','La','Si'][j],9,'Helvetica-Bold')
 pdf.setStrokeColor('#99A6C0');pdf.rect(21*mm,26*mm,50*mm,26*mm,stroke=1,fill=0)
 text(78,253,'WHITE BALANCE',10,'Helvetica-Bold')
 text(78,262,'白平衡采样区。请使用与唱片相同的纸和补光亮度。',10,'STSong-Light')
 footer();pdf.save()
if __name__=='__main__':make()
