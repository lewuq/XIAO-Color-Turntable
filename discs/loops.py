"""Generate three original optical record cards. Requires reportlab, resvg-py, Pillow and Microsoft YaHei."""
from pathlib import Path
from math import sin, cos, pi
from io import BytesIO
import resvg_py
from PIL import Image
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.lib.pagesizes import A4
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
import colorsys,os
BASE=Path(__file__).resolve().parent
OUT=BASE/'svg'
OUT.mkdir(exist_ok=True)
for name,face in [('CN','msyh'),('Bold','msyhbd')]:
 pdfmetrics.registerFont(TTFont(name,str(Path(os.getenv('WINDIR','C:/Windows'))/'Fonts'/(face+'.ttc')),subfontIndex=0))
colors=['EE2545','FF752E','FFDB33','26B960','00C9D8','264DEE','9639DB']
# Independent, original loops: optical band, duration in 16ths of a revolution.
cards=[
 ('雨窗微光','RAIN ON GLASS','空灵',6,'173866','78EAEB','FFE177',[(0,2),(2,1),(4,1),(5,2),(4,1),(2,1),(1,2),(3,1),(4,1),(2,3),(1,1)]),
 ('草木切分','BOTANICAL BEAT','嘻哈',9,'0C493E','A7E484','FFD64B',[(0,2),(2,1),(1,1),(4,1),(0,2),(5,1),(4,2),(2,1),(0,1),(1,1),(4,2),(2,1)]),
 ('暮色缓落','AFTER THE SUN','R&B',5,'412463','F6A3BD','FFCC72',[(5,2),(4,1),(2,2),(1,1),(0,2),(2,1),(4,1),(3,2),(2,1),(1,3)])]
def xy(a,r):return r*sin(a),-r*cos(a)
def point(a,r):return '%.4f %.4f'%xy(a,r)
def svg(i):
 title,en,style,rpm,ink,sky,sun,score=cards[i]
 assert sum(n for k,n in score)==16
 out=['<svg xmlns="http://www.w3.org/2000/svg" width="120mm" height="120mm" viewBox="-300 -300 600 600"><defs><clipPath id="label"><circle r="156"/></clipPath></defs>']
 add=out.append
 def circ(x,y,r,c):add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="#{c}"/>')
 def ring(x,y,r,c,w):add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="none" stroke="#{c}" stroke-width="{w}"/>')
 def path(d,c):add(f'<path d="{d}" fill="#{c}"/>')
 def line(d,c,w=2):add(f'<path d="{d}" stroke="#{c}" fill="none" stroke-width="{w}" stroke-linecap="round"/>')
 def start(x,y,a=0,k=1):add(f'<g transform="translate({x} {y}) rotate({a}) scale({k})">')
 def end():add('</g>')
 def star(x,y,r,c):
  start(x,y,0,r/10);path('M0 -12Q1 -1 10 0Q1 1 0 12Q-1 1 -10 0Q-1 -1 0 -12',c);end()
 def leaf(x,y,a,k,c):
  start(x,y,a,k);path('M0 0Q-38 -35 0 -77Q36 -22 0 0',c)
  line('M0 0Q-6 -28 0 -67M-2 -18L10 -38M-3 -32L-12 -47',ink,1.65);end()
 cream='FFF6D9';circ(0,0,299.55,ink)
 for r in [297,286,261,256,166,161]:ring(0,0,r,sky,1.3)
 for j in range(128):
  a=j*pi/64
  line('M'+point(a,289)+'L'+point(a,294 if j%4==0 else 291),sun if j%8==0 else sky,1.35)
 for j in range(32):
  a=j*pi/16
  x,y=xy(a,273);start(x,y,j*11.25)
  if j%2: circ(0,0,2.7,sky)
  elif i==0:path('M0 -9Q12 7 0 8Q-12 7 0 -9',sun)
  elif i==1:leaf(-3,7,24,.21,sun);leaf(0,8,-43,.19,sky)
  else:star(0,0,7,sun)
  end()
 # Solid uninterrupted annulus from r=34 to 50 mm. Tiny overlaps prevent seams.
 u=0
 for j,(k,n) in enumerate(score):
  a=u*pi/8; b=(u+n)*pi/8+.0008;u+=n
  path('M'+point(a,169)+'L'+point(a,252)+'A252 252 0 0 1 '+point(b,252)+'L'+point(b,169)+'A169 169 0 0 0 '+point(a,169)+'Z',colors[k])
  x,y=xy(a,257);circ(x,y,2.8,cream)
 path('M-7 -282H7L0 -266Z',cream)
 add('<g clip-path="url(#label)">')
 circ(0,0,157,ink)
 if i==0:
  circ(38,-51,81,'215895');circ(50,-71,49,sun);circ(32,-83,43,'215895')
  for j in range(56):
   x=(j*89)%326-163;y=(j*37)%190-160
   if (x-45)**2+(y+74)**2>2900:line(f'M{x} {y}l-5 14',sky,1.8)
  for j,c in enumerate(['3285B8','14678A','183454']):
   y=32+29*j
   path(f'M-171 {y}Q-100 {y-45} -8 {y}T171 {y-14}V168H-171Z',c)
  for x,y in [(-84,64),(84,91),(-17,127)]:
   for r in [13,27,41]:add(f'<ellipse cx="{x}" cy="{y}" rx="{r}" ry="{r/5}" stroke="#{sky}" stroke-width="1.8" fill="none"/>')
  start(-48,-30,-13)
  line('M0 -28V54C0 74 20 72 20 55',cream,5)
  path('M-74 0Q-65 -48 0 -51Q67 -46 74 0Q53 -13 36 0Q18 -14 0 0Q-17 -14 -36 0Q-55 -12 -74 0','FA5A56')
  path('M-36 0Q-36 -33 0 -51Q32 -34 36 0Q18 -14 0 0Q-17 -14 -36 0',sun)
  end()
  for x,y in [(103,-25),(-62,-116),(8,-99),(64,16)]:star(x,y,8,cream)
 elif i==1:
  circ(0,0,154,'F7E7BB');circ(0,0,120,'F9C54F');circ(0,0,95,ink)
  for j in range(10):
   start(0,0,j*36)
   line('M0 -15Q-23 -66 2 -136',ink,3)
   leaf(0,-55,21,.97,['228861','64B77A'][j%2])
   leaf(-6,-64,-23,.84,sky)
   leaf(3,-88,7,.72,ink)
   for x,y in [(-11,-121),(0,-131),(9,-117)]:
    circ(x,y,8,'E6522C');circ(x-1.5,y-2,2.3,cream)
   end()
  for j in range(8):
   start(0,0,45*j);leaf(0,-18,33,.57,'78CF9C');end()
  circ(0,0,34,sun)
 else:
  circ(0,0,156,'58397F')
  circ(0,0,126,'B85589')
  circ(0,-8,94,'FF805F')
  circ(0,-23,62,sun)
  for y in (-60,-49,-38,-27,-16,-5):
   line(f'M-87 {y}H87','FF805F',2.4)
  path('M-162 -48L-102 -3L-59 -29L15 20L79 -20L111 -9L165 -58V163H-162Z','714394')
  path('M-160 -8L-90 27L-54 11L9 36L117 -11L164 3V168H-160Z',ink)
  for j in range(10):
   y=43+10*j; dx=80-j*6
   line(f'M{-dx+8*sin(j)} {y}q{dx/2} -7 {dx} 0t{dx} 0',sky if j%2 else sun,3)
  for x,y,r in [(-89,-85,10),(-45,-110,6),(92,-79,7),(55,-117,11),(119,-42,4),(-115,-54,5)]:
   star(x,y,r,cream)
  for x,y in [(29,-59),(56,-81),(-44,-36)]:
   line(f'M{x-12} {y-5}q7 -1 12 5q5 -6 12 -5',ink,3)
 end()
 ring(0,0,156,cream,2);circ(0,0,24,ink);ring(0,0,22,sun,1.2)
 circ(0,0,18,'FFFFFF');ring(0,0,18,ink,1)
 ring(0,0,299.5,ink,1)
 return ''.join(out)+'</svg>'

def build():
 pdf=canvas.Canvas(str(BASE/'原创唱片_16-18_A4.pdf'),pagesize=A4)
 pdf.setTitle('XIAO | 光谱唱片 16–18 · 原创短句')
 preview=Image.new('RGB',(1870,650),'#FAF6EC')
 for i,(title,en,style,rpm,ink,sky,sun,score) in enumerate(cards):
  src=svg(i)
  (OUT/f'{i+16}.svg').write_text(src,encoding='utf8')
  raw=resvg_py.svg_to_bytes(svg_string=src.replace('120mm','600'),width=2400,height=2400)
  im=Image.open(BytesIO(raw)).convert('RGBA')
  thumb=im.resize((570,570),Image.Resampling.LANCZOS)
  preview.paste(thumb,(40+i*610,40),thumb)
  expected=[k for k,n in score for _ in range(n)]
  for r in range(36,49):
   for j in range(16):
    for f in [.025,.125,.25,.5,.75,.875,.975]:
     x,y=xy(pi*(j+f)/8,r*20)
     rr,g,b,alpha=im.getpixel((int(1200+x),int(1200+y)))
     h,s,v=colorsys.rgb_to_hsv(rr/255,g/255,b/255)
     h=int(h*360)
     k=0 if h<16 or h>=335 else 1 if h<43 else 2 if h<75 else 3 if h<165 else 4 if h<205 else 5 if h<260 else 6
     assert alpha==255 and s>.5 and expected[j]==k,(i,j,r,f,h,k)
  def t(x,y,s,size=10,font='CN',c=ink,align='left'):
   pdf.setFont(font,size);pdf.setFillColor('#'+c)
   {'left':pdf.drawString,'center':pdf.drawCentredString,'right':pdf.drawRightString}[align](x*mm,(297-y)*mm,s)
  def rect(x,y,w,h,c):
   pdf.setFillColor('#'+c);pdf.rect(x*mm,(297-y-h)*mm,w*mm,h*mm,fill=1,stroke=0)
  def rule(x,y,w,c=ink):rect(x,y,w,.21,c)
  t(16,16,'XIAO    /    PAPER RECORDS',10,'Helvetica-Bold')
  t(194,16,'ORIGINAL LOOPS      +      VOL. 02',9,'Helvetica-Bold',ink,'right')
  rule(16,20,178)
  t(16,35,title,27,'Bold')
  t(16,43,en,10,'Helvetica-Bold')
  t(194,38,str(i+16),42,'Helvetica-Bold',ink,'right')
  pdf.drawImage(ImageReader(BytesIO(raw)),45*mm,(297-113-60)*mm,width=120*mm,height=120*mm,mask='auto')
  for side in [1,-1]:
   x=105+side*62
   rule(x if side==1 else x-6,113,6)
  t(105,182,'沿外圆剪下   /   直径 120 mm      ·      挖空中心孔   /   直径 7.2 mm',9,'CN',ink,'center')
  rule(16,190,178)
  for j,(label,value) in enumerate([('音色预设',style),('目标转速',f'{rpm} RPM'),('读色半径','42 mm'),('每圈时长',f'{60/rpm:.2f} 秒')]):
   t(16+46*j,199,label,9)
   t(16+46*j,209,value,16,'Bold')
  t(16,223,'原创短句   /   从顶部三角标记顺时针读谱',10,'Bold')
  t(194,223,'16 EQUAL STEPS',8,'Helvetica-Bold',ink,'right')
  x=16
  for k,n in score:
   w=178*n/16
   rect(x,228,w-.35,6,colors[k])
   t(x+w/2,240,['Do','Re','Mi','Fa','Sol','La','Si'][k],9,'Helvetica-Bold',ink,'center')
   x+=w
  t(16,252,'每段色块越宽，音符越长。用默认七色映射，先在同一张纸的白边采集白平衡。',9.5)
  t(16,259,'将读头对准彩色环的中线，选择「有色自动」。旋转方向相反时，音序也会反过来。',9.5)
  rule(16,269,178)
  t(16,280,'A4 彩印   /   实际大小 100%   /   关闭适应页面',9,'Bold')
  t(138,281,'50 mm',9,'Helvetica',ink,'right');rule(144,280,50)
  for x in [144,193.82]:rect(x,278.6,.18,3,ink)
  pdf.showPage()
  print('Validated',title,'1456 samples')
 pdf.save();preview.save(BASE/'三张原创唱片_预览.png')
if __name__=='__main__':build()
