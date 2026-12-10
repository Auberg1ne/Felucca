#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Private package review. Writes JSON only; uses the unchanged production packer."""
import argparse,ast,hashlib,json,pathlib,struct,sys
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
import fm1pkg_make as m

def verify(path,expected):
 raw=path.read_bytes();assert len(raw)==610090;assert hashlib.sha256(raw).hexdigest()==expected
 logical=bytearray();identity=''
 for i in range(20):
  block=raw[i*48:(i+1)*48];logical+=block[:47]
  if block[47]!=0x7d:identity+=chr((block[47]-i-1)&255)
 logical+=raw[960:];assert identity=='FM-1_900'
 h=bytearray(logical[:64]);m.enc(h,0,64)
 assert struct.unpack_from('<H',h)[0]==m.crc16(h[2:64])
 total,n=struct.unpack_from('<IH',h,4);assert total==len(logical) and n==2
 table=logical[64:64+n*80];assert struct.unpack_from('<H',h,2)[0]==m.crc16(table)
 payload={}
 for i in range(n):
  e=bytearray(table[i*80:(i+1)*80]);m.enc(e,0,80)
  typ,index,crc,zero,off,size,padded=struct.unpack_from('<HHHHIII',e)
  name=e[64:].split(b'\0')[0].decode();d=bytes(logical[off:off+size]);assert len(d)==size and m.crc16(d)==crc
  payload[name]=d
 flash=payload['flash.bin'];assert len(flash)==m.FLASH_SIZE
 def entry(buf,off):
  e=buf[off:off+32];assert len(e)==32 and struct.unpack_from('<H',e)[0]==m.crc16(e[2:])
  return struct.unpack('<HHIIBBH16s',e)
 head=bytearray(flash[:160])
 for off in range(0,160,32):m.enc(head,off,32)
 assert struct.unpack_from('<H',head)[0]==m.crc16(head[2:32])
 top=[entry(head,off) for off in (32,64,96,128)]
 spl=flash[top[0][2]:top[0][2]+top[0][3]];isd=flash[top[1][2]:top[1][2]+top[1][3]]
 assert m.crc16(spl)==top[0][1] and m.crc16(isd)==top[1][1]
 key=m.chipkey_decode(isd[:32]);assert key==m.KEY
 region=bytearray(flash[0x4000:]);m.sfc(region,0,len(region),0,key)
 area=entry(region,0);assert m.crc16(region[32:area[3]])==area[1]
 appent=entry(region,32);cfgent=entry(region,64)
 app=bytes(region[appent[2]:appent[2]+appent[3]]);cfg=bytes(region[cfgent[2]:cfgent[2]+cfgent[3]])
 assert m.crc16(app)==appent[1] and m.crc16(cfg)==cfgent[1]
 eqdir=entry(region,area[3]);assert m.crc16(region[area[3]+32:area[3]+eqdir[3]])==eqdir[1]
 eqent=entry(region,area[3]+32);eq=bytes(region[area[3]+eqent[2]:area[3]+eqent[2]+eqent[3]])
 assert m.crc16(eq)==eqent[1]
 sdk={'uboot.boot':spl,'cfg_tool.bin':cfg,'cfg/eq_cfg_hw.bin':eq}
 source=ast.parse((pathlib.Path(__file__).resolve().parents[1]/'build.py').read_text())
 pins=next(ast.literal_eval(n.value) for n in source.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='SDK_SHA256' for t in n.targets))
 assert {k:hashlib.sha256(v).hexdigest() for k,v in sdk.items()}==pins
 old=m.sdk_file;m.sdk_file=lambda name:sdk[name]
 try:assert m.ufw(m.flash_image(app,key),payload['ota.bin'],identity)==raw
 finally:m.sdk_file=old
 assert app[517992:]==b'\xff'*(m.APP_SLOT-517992)
 return {'sha256':expected,'bytes':len(raw),'identity':identity,'crc_and_exact_repack':'PASS','application_bytes':517992},app[:517992],payload

def main():
 p=argparse.ArgumentParser();p.add_argument('--historical',type=pathlib.Path,required=True);p.add_argument('--u1',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();assert not a.out.exists()
 old,x,op=verify(a.historical,'e818da4da8c02b338d4407368195efae02c3d9cfdc8ceef657e7d2eda686d04f')
 new,y,np=verify(a.u1,'09cc0db9434aed90e09fbde0195056067a190c27ba0231499e79c4e1bd7b41fa')
 assert op['ota.bin']==np['ota.bin']
 differences=[i for i,(b,c) in enumerate(zip(x,y)) if b!=c];assert differences==[506300,506301]
 assert x[506296:506307]==b'Dec  8 2026' and y[506296:506307]==b'Dec 10 2026'
 rawdiff=[i for i,(b,c) in enumerate(zip(a.historical.read_bytes(),a.u1.read_bytes())) if b!=c]
 assert rawdiff==[*range(4),69,70,*range(17428,17432),*range(17460,17464),524016,524017]
 result={'status':'PASS_PACKAGE_REVIEW','historical':old,'u1':new,'application_differences':differences,'package_differences':rawdiff,'loader_identical':True,'date_only_application_change':True,'hardware_qualified':False,'ota1_repeat_build':'PENDING'}
 a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
