import sys
import hashlib, pathlib, struct, zipfile, json
def sha(b): return hashlib.sha256(b).hexdigest()
iso=pathlib.Path(sys.argv[1]).read_bytes()
assert sha(iso)=='b3c45d0b3b52cf328865aafa9e16ef026477b9a048073405ac5e2f7926222c2c'
def member(name):
 marker=name.split("/")[-1].encode("utf-16be")
 if marker not in iso[:150000]: marker=name.split("/")[-1].upper().encode("utf-16be")
 pos=iso.index(marker)-33
 assert iso[pos+32]==len(marker)
 start=struct.unpack_from('<I',iso,pos+2)[0]*2048
 size=struct.unpack_from('<I',iso,pos+10)[0]
 return iso[start:start+size]
def profile(data):
 p=8
 while p+4<=len(data):
  k,n=struct.unpack_from('<HH',data,p);p+=4
  if k==7 and n==12 and struct.unpack_from('<H',data,p+2)[0]==0x2bd:
   return struct.unpack_from('<HH',data,p+8)
  p+=n
out={}
manifest=json.loads(pathlib.Path(__file__).resolve().parents[1].joinpath("reference-hashes.json").read_text())
def audit(read,version):
 for name,ref in manifest.items():
  if sha(read(name))!=ref[version]:raise ValueError(name)
 lists={name:read(name).decode('ascii').splitlines() for name in manifest if name.lower().endswith('.lst') and name!='loadimg.lst'}
 for files in lists.values():
  for file in files:
   if file not in manifest:raise ValueError(file)
 return dict(application=version,hardware_and_version=profile(read('Garmin/gupdate.gcd')),lists=lists)
if __name__=='__main__':
 with zipfile.ZipFile(sys.argv[2]) as z:
  reports=[audit(member,'50.00.07'),audit(z.read,'50.01.01')]
 assert [r['hardware_and_version'] for r in reports]==[(1420,407),(1420,511)]
 pathlib.Path('media.json').write_text(json.dumps(reports,indent=2))
 print("PASS both reference sets. No install or recovery verification.")

