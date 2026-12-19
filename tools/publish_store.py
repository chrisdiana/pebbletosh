#!/usr/bin/env python3
"""Live publication via the official Pebble CLI and dashboard API."""
from pathlib import Path
import hashlib,io,json,os,subprocess,zipfile
import requests
from PIL import Image,ImageChops,ImageStat
from pebble_tool.account import get_account
ROOT=Path(__file__).resolve().parents[1];BASE='https://appstore-api.repebble.com'
def main():
 os.chdir(ROOT);report=json.loads(Path('store/release.json').read_text());release=Path(report['pbw'])
 assert hashlib.sha256(release.read_bytes()).hexdigest()==report['pbw_sha256']
 token=get_account(auth_provider='firebase').get_access_token();auth={'Authorization':'Bearer '+token}
 def app_id():
  r=requests.get(BASE+'/api/v1/developer/me',headers=auth,timeout=30);r.raise_for_status()
  return next((v for k,v in r.json().get('app_lookup',{}).get('by_app_uuid',{}).items() if k.lower()==report['uuid'].lower()),None)
 session=requests.Session();r=session.post(BASE+'/api/auth/firebase/session',json={'idToken':token},timeout=30);r.raise_for_status()
 def get_app(identifier):
  r=session.get(BASE+'/api/dashboard/apps/'+identifier,timeout=30);r.raise_for_status();return r.json()['app']
 current=app_id();existing=get_app(current) if current else None
 already=existing and existing.get('latest_release',{}).get('version')==report['version'] and existing['latest_release'].get('is_published')
 if not already:
  command=['pebble','publish','--pbw',str(release),'--non-interactive','--name','Pebbletosh','--description',Path('store/description.txt').read_text(),'--release-notes',Path('store/release-notes.txt').read_text(),'--category','tools','--source',' ','--icon-small','resources/store/icon_80x80.png','--icon-large','resources/store/icon_144x144.png','--no-gif-all-platforms','--screenshots',*report['selected_screenshots']]
  if existing:command=command[:command.index('--screenshots')]
  with Path('artifacts/store-publish-'+report['version']+'.txt').open('w') as log:result=subprocess.run(command,stdout=log,stderr=subprocess.STDOUT,timeout=360)
  if result.returncode:raise RuntimeError('Publication failed; inspect artifacts/store-publish.txt')
 current=app_id();assert current;url=BASE+'/api/dashboard/apps/'+current;app=get_app(current)
 data={'title':app['title'],'description':app['description'],'website':app.get('website') or '','source':app.get('source') or '','visibility':'unlisted' if app.get('unlisted') else 'listed' if app['visible'] else 'hidden','iconTintable':str(bool(app.get('icon_tintable'))).lower(),'bannerPlatform':'emery'}
 with Path('screenshots/banner.png').open('rb') as f:r=session.patch(url,data=data,files={'banner':('banner.png',f,'image/png')},timeout=60)
 r.raise_for_status();app=get_app(current);live=app['latest_release'];assert live['version']==report['version'] and live['is_published'];assert app['title']=='Pebbletosh';assert app['description'].strip()==Path('store/description.txt').read_text().strip()
 def absolute(u):return u if u.startswith('https://') else BASE+u
 r=requests.get(absolute(live['pbw_url']),timeout=60);r.raise_for_status();assert r.content==release.read_bytes(),'Published PBW differs'
 with zipfile.ZipFile(io.BytesIO(r.content)) as z:assert hashlib.sha256(z.read(report['source_in_pbw'])).hexdigest()==report['source_sha256']
 Path('artifacts/store-downloaded-'+report['version']+'.pbw').write_bytes(r.content)
 asset=next(a for a in app['assets'] if a['platform']=='emery');assert len(asset['screenshots'])==5
 report['selected_screenshots']=[s for s in report['selected_screenshots'] if s.endswith('.gif')]+[s for s in report['selected_screenshots'] if not s.endswith('.gif')]
 pairs=[*zip(report['selected_screenshots'],asset['screenshots']),('screenshots/banner.png',asset['banner']),('resources/store/icon_80x80.png',app['icon_small']),('resources/store/icon_144x144.png',app['icon_large'])];verified=[]
 for name,u in pairs:
  r=requests.get(absolute(u),timeout=45);r.raise_for_status();remote=Image.open(io.BytesIO(r.content));local=Image.open(name);assert remote.size==local.size
  error=ImageStat.Stat(ImageChops.difference(remote.convert('RGB'),local.convert('RGB'))).mean;assert max(error)<3,(name,error)
  verified.append({'path':name,'url':absolute(u),'mean_absolute_rgb_error':error})
 publication={'app_id':current,'listing_url':'https://apps.repebble.com/'+current,'version':live['version'],'published_at':live.get('published_date'),'visibility':data['visibility'],'download_url':absolute(live['pbw_url']),'download_sha256':report['pbw_sha256'],'download_matches_release':True,'source_in_download_verified':True,'verified_assets':verified}
 Path('store/published.json').write_text(json.dumps(publication,indent=2)+'\n');report['publication']=publication;report['status']='published; PBW, source and artwork verified'
 for path in ['store/release.json','releases/validation-'+report['version']+'.json']:Path(path).write_text(json.dumps(report,indent=2)+'\n')
 kit=Path('artifacts/Pebbletosh-'+report['version']+'-store-kit.zip')
 with zipfile.ZipFile(kit,'w',zipfile.ZIP_DEFLATED) as z:
  for name in [report['pbw'],report['source_archive'],'store/release.json','store/description.txt','store/release-notes.txt','PUBLISHING.md',*report['assets']]:z.write(name,name)
 print('Published and verified: '+publication['listing_url'])
if __name__=='__main__':main()
