from math import pi,sin,cos
from pathlib import Path
out=['<svg xmlns="http://www.w3.org/2000/svg" width="210mm" height="297mm" viewBox="0 0 210 297"><g font-family="Arial,Microsoft YaHei" fill="#193947">']
def label(x,y,text,size=4):
 out.append(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="middle">{text}</text>')
label(105,19,'RINGWOOD    /    07',6)
label(105,29,'七色读音测试唱片    Ø120 mm    中心孔 Ø7.2 mm')
rgb=['ED203A','FF7816','FFDC11','22BC56','11CCD5','2448E8','AB2CE0']
names='红橙黄绿青蓝紫'
for i,col in enumerate(rgb):
 a=i*pi*2/7-pi/2;b=a+2*pi/7+.001
 out.append(f'<path d="M105 101 L{105+60*cos(a)} {101+60*sin(a)} A60 60 0 0 1 {105+60*cos(b)} {101+60*sin(b)}Z" fill="#{col}"/>')
 x=24+i*24
 out.append(f'<rect x="{x}" y="187" width="18" height="20" fill="#{col}"/>')
 label(x+9,214,names[i]+' '+['Do','Re','Mi','Fa','Sol','La','Si'][i])
out.append('<circle cx="105" cy="101" r="60" fill="none" stroke="#234" stroke-width=".17"/><circle cx="105" cy="101" r="3.6" fill="white" stroke="#234" stroke-width=".18"/><rect x="25" y="232" width="45" height="38" fill="white" stroke="#999" stroke-width=".2"/>')
label(47,228,'白平衡区')
label(134,237,'按原尺寸打印，关闭适应页面。')
label(134,245,'沿圆周剪下，挖空中心小圆。')
label(134,253,'将下方校验线与直尺对照。')
label(134,264,'50 mm')
out.append('<path d="M109 267v4m0-2h50m0-2v4" stroke="#193947" stroke-width=".25"/></g></svg>')
Path('七色唱片_A4.svg').write_text(''.join(out),encoding='utf8')
