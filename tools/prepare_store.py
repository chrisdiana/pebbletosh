#!/usr/bin/env python3
"""Validate and package a Pebbletosh release locally. Never publishes."""
from pathlib import Path
import hashlib,json,shutil,subprocess,zipfile
from PIL import Image
from prepare_github import sanitize
ROOT=Path(__file__).resolve().parents[1]
SHOTS=['screenshots/emery_overview.gif','screenshots/emery_system3.png','screenshots/emery_paint.png','screenshots/emery_terminal.png','screenshots/emery_fonts.png']
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=ROOT;meta=json.loads((p/'package.json').read_text());v=meta['version'];releases=p/'releases';releases.mkdir(exist_ok=True)
 build=p/'build/pebble-macintosh.pbw'
 if not build.exists():
  candidates=list((p/'build').glob('*.pbw'));assert len(candidates)==1,'Build the project first';build=candidates[0]
 with zipfile.ZipFile(build) as z:
  info=json.loads(z.read('appinfo.json'));assert info['versionLabel']==v and info['longName']=='Pebbletosh';assert info['uuid']==meta['pebble']['uuid'];assert info['targetPlatforms']==['emery'];assert not info['watchapp']['watchface']
 specs={**{s:(200,228) for s in SHOTS},'screenshots/banner.png':(720,320),'screenshots/banner-social-square.png':(1254,1254),'resources/store/icon_80x80.png':(80,80),'resources/store/icon_144x144.png':(144,144)}
 assets={}
 for name,size in specs.items():
  path=p/name;assert Image.open(path).size==size,(name,Image.open(path).size);assert path.stat().st_size<4_400_000
  assets[name]={'size':list(size),'bytes':path.stat().st_size,'sha256':digest(path)}
 for name in ['store/description.txt','store/release-notes.txt','LICENSE','THIRD_PARTY_NOTICES.md']:assert (p/name).read_text().strip()
 # Only distributable sources: no user documents, emulator flash, tokens or build caches.
 source=releases/f'pebbletosh-{v}-source.zip'
 files=list(p.glob('*.md'))+[p/n for n in ['.gitignore','.gitattributes','package.json','wscript','README.md','LICENSE','THIRD_PARTY_NOTICES.md','PUBLISHING.md','SOURCE_NOTICE.txt'] if (p/n).exists()]
 for directory in ['src','resources','tests','tools','store','docs']:
  files.extend(f for f in (p/directory).rglob('*') if f.is_file() and f.suffix not in ('.pyc','.pbw','.zip') and not any(x in f.parts for x in ['__pycache__','node_modules']) and f.name not in ('release.json','published.json','tour.json'))
 with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED) as z:
  for f in sorted(set(files)):z.write(f,'pebbletosh-'+v+'/'+str(f.relative_to(p)))
 target=releases/f'pebbletosh-{v}.pbw';sanitized=[]
 with zipfile.ZipFile(build) as original,zipfile.ZipFile(target,'w') as dest:
  for info in original.infolist():
   payload=original.read(info.filename)
   if info.filename.endswith('.map'):
    before=json.loads(payload);after=sanitize(before)
    if before!=after:payload=json.dumps(after,separators=(',',':')).encode();sanitized.append(info.filename)
   dest.writestr(info,payload)
 # Extra ZIP entries do not alter binaries/resources. Supply corresponding source with every download.
 with zipfile.ZipFile(target,'a',zipfile.ZIP_DEFLATED) as z:
  z.write(source,'source/'+source.name);z.write(p/'LICENSE','source/LICENSE');z.write(p/'THIRD_PARTY_NOTICES.md','source/THIRD_PARTY_NOTICES.md');z.write(p/'SOURCE_NOTICE.txt','SOURCE_NOTICE.txt')
 with zipfile.ZipFile(build) as a,zipfile.ZipFile(target) as b:
  assert all(a.read(n)==b.read(n) for n in a.namelist() if n not in sanitized)
  assert all(n.endswith('.map') for n in sanitized)
  assert not any('/Users/' in b.read(n).decode('utf-8',errors='ignore') for n in b.namelist())
 assert target.stat().st_size<4_400_000
 size_tool=Path.home()/'Library/Application Support/Pebble SDK/SDKs/4.44/toolchain/arm-none-eabi/bin/arm-none-eabi-size'
 values=subprocess.check_output([str(size_tool),str(p/'build/emery/pebble-app.elf')],text=True).splitlines()[1].split();footprint=sum(map(int,values[:3]))
 report={'name':'Pebbletosh','version':v,'uuid':meta['pebble']['uuid'],'category':'tools','platforms':['emery'],'status':'prepared; not published','pbw':str(target.relative_to(p)),'pbw_sha256':digest(target),'pbw_bytes':target.stat().st_size,'binary_bundle_sha256':digest(build),'sanitized_metadata_entries':sanitized,'source_archive':str(source.relative_to(p)),'source_sha256':digest(source),'source_in_pbw':'source/'+source.name,'static_footprint_bytes':footprint,'heap_capacity_bytes':131072-footprint,'selected_screenshots':SHOTS,'assets':assets,'checks':['PBW identity/version/platform','Runtime binary and resource ZIP entries unchanged; debug source-map SDK paths sanitized','Complete distributable source included in PBW','Artwork dimensions and hashes'],'physical_phone_checks_remaining':['Native settings webview file import/export acceptance','Alarm delivery and snooze on physical watch']}
 for dest in [p/'store/release.json',releases/f'validation-{v}.json']:dest.write_text(json.dumps(report,indent=2)+'\n')
 kit=p/f'artifacts/Pebbletosh-{v}-store-kit.zip';kit.parent.mkdir(exist_ok=True)
 with zipfile.ZipFile(kit,'w',zipfile.ZIP_DEFLATED) as z:
  for f in [target,source,p/'store/release.json',p/'store/description.txt',p/'store/release-notes.txt',p/'PUBLISHING.md',*[p/x for x in specs]]:z.write(f,str(f.relative_to(p)))
 print(json.dumps({'release':str(target),'pbw_bytes':target.stat().st_size,'heap_bytes':131072-footprint,'source_included':True,'kit':str(kit)},indent=2))
if __name__=='__main__':main()
