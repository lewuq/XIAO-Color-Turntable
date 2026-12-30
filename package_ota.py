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
    assert app[0]==0xe9 and len(app)<=0x330000 and b'Ringwood-'+role in app
    assert keys['OTA_KEY'].encode() in app and keys['LINK_KEY'].encode() in app
    if role==b'S':
        assert b'X-Ring' in app and b'Ring-Audio' in app
        assert all(keys[k].encode()+bytes(1) in app for k in ('AP_KEY','WEB_KEY'))
    else:
        assert b'X-Ring' not in app and b'Ring-Audio' not in app
        # Short numeric passwords also occur inside standard digit tables.
        assert all(keys[k].encode()+bytes(1) not in app for k in ('AP_KEY','WEB_KEY'))
        assert b'WebServer' not in app and b'esp_wifi_init' not in app
    header=b'RW1'+role+struct.pack('<I',len(app))
    data=header+hmac.digest(key,header+app,'sha256')+app
    assert verify(data,role) and not verify(data,b'S' if role==b'A' else b'A')
    assert not verify(data[:-1],role) and not verify(data[:-1]+bytes([data[-1]^1]),role)
    folder=root/'release';folder.mkdir(exist_ok=True)
    (folder/(name+'.ota')).write_bytes(data)
    print(name,len(app),hashlib.sha256(data).hexdigest())
if __name__=='__main__':
    release('audio',b'A');release('STEP',b'S')
    (root/'本机连接信息.txt').write_text('电机板 Ring-Audio   http://192.168.41.1/\n板间 UART 115200 8N1，音频板不启用 Wi-Fi。\n无线密码 '+keys['AP_KEY']+'\n网页账号 seeed\n网页密码 '+keys['WEB_KEY']+'\n仅供设备所有者使用，请勿公开。',encoding='utf-8-sig')
