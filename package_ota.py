"""Build role-bound, authenticated OTA packages. Run after BOTH PlatformIO builds."""
from pathlib import Path
import hmac,hashlib,struct,re
root=Path(__file__).resolve().parent
keys=dict(re.findall(r'(\w+)\[\]="(\w+)"',(root/'shared/private.h').read_text()))
key=keys['OTA_KEY'].encode()
def verify(data,role):
    if len(data)<40 or data[:4]!=b'RW1'+role or len(data)!=40+int.from_bytes(data[4:8],'little'):return False
    return hmac.compare_digest(data[8:40],hmac.digest(key,data[:8]+data[40:],'sha256'))
def release(name,role):
    d=root/name/'.pio/build/seeed-xiao-esp32-s3-plus'
    app=(d/'firmware.bin').read_bytes()
    assert app[0]==0xe9 and len(app)<=0x330000 and b'X-Ring' in app and b'Ringwood-'+role in app
    assert b'seeed' in app and keys['AP_KEY'].encode() in app
    assert keys['OTA_KEY'].encode() in app and keys['WEB_KEY'].encode() in app
    header=b'RW1'+role+struct.pack('<I',len(app))
    data=header+hmac.digest(key,header+app,'sha256')+app
    assert verify(data,role) and not verify(data,b'S' if role==b'A' else b'A')
    assert not verify(data[:-1],role) and not verify(data[:-1]+bytes([data[-1]^1]),role)
    folder=root/'release';folder.mkdir(exist_ok=True)
    (folder/(name+'.ota')).write_bytes(data)
    print(name,len(app),hashlib.sha256(data).hexdigest())
if __name__=='__main__':
    release('audio',b'A');release('STEP',b'S')
    (root/'本机连接信息.txt').write_text('Ring-Audio   http://192.168.41.1/\nRing-Step    http://192.168.42.1/\n两热点共用无线密码 '+keys['AP_KEY']+'\n网页账号 seeed\n网页密码 '+keys['WEB_KEY']+'\n仅供设备所有者使用，请勿公开。',encoding='utf-8-sig')
