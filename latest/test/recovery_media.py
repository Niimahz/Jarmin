"""Inventory only, without invoking any update code."""
import json,sys,zipfile,re
from pathlib import Path
from stock_media import member,audit
if not __debug__:raise RuntimeError('Enable assertions')
def collect(read,app):
 result=audit(read,app)
 evidence={}
 for name in ('SLOADER.mbi','MAIN_APL_CPU0.mbi','SWDL_CPU0.mbi','SWDL_CPU0_APL.mbi','SWDL_CPU0_HDD.mbi'):
  raw=read(name)
  evidence[name]=[dict(offset=m.start(),text=m.group().decode('ascii')) for m in re.finditer(rb'[ -~]{6,}',raw) if re.search(rb'GUPDATE.GCD|RecoveryUpdateStart|recover BootInfo|Boot Information#|HDD Recovery due|SWDL loading failed|LOADMOD_RHB.*lst|SWDL_RHB.*lst',m.group(),re.I)]
 result.update(markers=evidence,boot_restore_verified=False)
 return result
with zipfile.ZipFile(sys.argv[2]) as z:
 info=[collect(member,'50.00.07'),collect(z.read,'50.01.01')]
Path('recovery-media.json').write_text(json.dumps(info,indent=2))
print('Reference lists and recovery strings only. No boot test.')

