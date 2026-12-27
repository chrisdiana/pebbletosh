#!/usr/bin/env python3
"""Prepare public GitHub release assets. Does not upload or alter store bundles."""
from pathlib import Path
import hashlib,json,re,shutil,zipfile
ROOT=Path(__file__).resolve().parents[1]
def sha(data):return hashlib.sha256(data).hexdigest()
def sanitize(value):
 if isinstance(value,str):
  return re.sub(r'/Users/[^\r\n]+',lambda m:'PebbleSDK/'+Path(m.group()).name,value)
 if isinstance(value,list):return [sanitize(v) for v in value]
 if isinstance(value,dict):return {k:sanitize(v) for k,v in value.items()}
 return value

def main():
 meta=json.loads((ROOT/'package.json').read_text());v=meta['version'];original=ROOT/f'releases/pebbletosh-{v}.pbw';out=ROOT/'artifacts/github'/v;out.mkdir(parents=True,exist_ok=True);target=out/original.name;changed=[]
 with zipfile.ZipFile(original) as source,zipfile.ZipFile(target,'w') as dest:
  for info in source.infolist():
   payload=source.read(info.filename);updated=payload
   if info.filename.endswith('.map'):
    before=json.loads(payload);after=sanitize(before)
    if before!=after:updated=json.dumps(after,separators=(',',':')).encode();changed.append(info.filename)
   dest.writestr(info,updated)
 with zipfile.ZipFile(original) as a,zipfile.ZipFile(target) as b:
  assert a.namelist()==b.namelist()
  assert all(a.read(n)==b.read(n) for n in a.namelist() if n not in changed)
  assert not any('/Users/' in b.read(n).decode('utf-8',errors='ignore') for n in b.namelist())
 assert all(n.endswith('.map') for n in changed)
 if not changed:shutil.copy2(original,target)
 source_zip=ROOT/f'releases/pebbletosh-{v}-source.zip';shutil.copy2(source_zip,out/source_zip.name)
 for name in ['banner.png','banner-social-square.png','emery_overview.gif','emery_terminal.png','emery_fonts.png','emery_system3.png','emery_macos9.png','emery_icons.png']:shutil.copy2(ROOT/'screenshots'/name,out/name)
 report={'version':v,'github_pbw_sha256':sha(target.read_bytes()),'store_pbw_sha256':sha(original.read_bytes()),'sanitized_metadata_entries':changed,'runtime_payload_matches_store':True,'note':('GitHub and store PBWs are byte-identical; portable debug metadata was prepared before publication.' if not changed else 'Only debug source-map metadata differs; all runtime files and embedded source match the store PBW.')}
 (ROOT/f'releases/github-{v}.json').write_text(json.dumps(report,indent=2)+'\n');shutil.copy2(ROOT/f'releases/github-{v}.json',out/f'github-{v}.json')
 assets=sorted(p for p in out.iterdir() if p.is_file() and p.name!='SHA256SUMS.txt')
 (out/'SHA256SUMS.txt').write_text(''.join(sha(p.read_bytes())+'  '+p.name+'\n' for p in assets))
 print(json.dumps(report,indent=2))
if __name__=='__main__':main()
