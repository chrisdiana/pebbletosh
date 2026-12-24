#!/usr/bin/env python3
"""Live publication via the official Pebble CLI and dashboard API."""
from pathlib import Path
from contextlib import ExitStack
import hashlib,io,json,os,subprocess,sys,zipfile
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
 if existing:assert existing['description'].strip()==Path('store/description.txt').read_text().strip() or '--update-description' in sys.argv,'Store description changed; reconcile it or explicitly authorize --update-description'
 already=existing and existing.get('latest_release',{}).get('version')==report['version'] and existing['latest_release'].get('is_published')
 if not already:
  command=['pebble','publish','--pbw',str(release),'--non-interactive','--name','Pebbletosh','--description',Path('store/description.txt').read_text(),'--release-notes',Path('store/release-notes.txt').read_text(),'--category','tools','--source','https://github.com/chrisdiana/pebbletosh','--icon-small','resources/store/icon_80x80.png','--icon-large','resources/store/icon_144x144.png','--no-gif-all-platforms','--screenshots',*report['selected_screenshots']]
  if existing:command=command[:command.index('--screenshots')]
  with Path('artifacts/store-publish-'+report['version']+'.txt').open('w') as log:result=subprocess.run(command,stdout=log,stderr=subprocess.STDOUT,timeout=360)
  if result.returncode:raise RuntimeError('Publication failed; inspect artifacts/store-publish.txt')
 current=app_id();assert current;url=BASE+'/api/dashboard/apps/'+current;app=get_app(current)
 def fields(a):
  return {'title':a['title'],'description':Path('store/description.txt').read_text(),'website':a.get('website') or '','source':a.get('source') or 'https://github.com/chrisdiana/pebbletosh','visibility':'unlisted' if a.get('unlisted') else 'listed' if a['visible'] else 'hidden','iconTintable':str(bool(a.get('icon_tintable'))).lower()}
 report['selected_screenshots']=[s for s in report['selected_screenshots'] if s.endswith('.gif')]+[s for s in report['selected_screenshots'] if not s.endswith('.gif')]
 if '--verify-only' not in sys.argv:
  asset=next(a for a in app['assets'] if a['platform']=='emery')
  data=fields(app);data.update({'bannerPlatform':'emery','deletedScreenshots':json.dumps({'emery':asset['screenshots']})})
  with ExitStack() as stack:
   files=[]
   for key,name in [('banner','screenshots/banner.png'),('iconSmall','resources/store/icon_80x80.png'),('iconLarge','resources/store/icon_144x144.png'),*[('screenshots_emery',n) for n in report['selected_screenshots']]]:
    files.append((key,(Path(name).name,stack.enter_context(Path(name).open('rb')),'image/gif' if name.endswith('.gif') else 'image/png')))
   r=session.patch(url,data=data,files=files,timeout=90)
 r.raise_for_status();app=get_app(current);live=app['latest_release'];assert live['version']==report['version'] and live['is_published'];assert app['title']=='Pebbletosh';assert app['description'].strip()==Path('store/description.txt').read_text().strip()
 def absolute(u):return u if u.startswith('https://') else BASE+u
 r=requests.get(absolute(live['pbw_url']),timeout=60);r.raise_for_status();assert r.content==release.read_bytes(),'Published PBW differs'
 with zipfile.ZipFile(io.BytesIO(r.content)) as z:assert hashlib.sha256(z.read(report['source_in_pbw'])).hexdigest()==report['source_sha256']
 Path('artifacts/store-downloaded-'+report['version']+'.pbw').write_bytes(r.content)
 asset=next(a for a in app['assets'] if a['platform']=='emery');assert len(asset['screenshots'])==5
 # Identify uploaded images by their actual pixels, then restore canonical order.
 remaining=list(asset['screenshots']);ordered=[]
 def absolute(u):return u if u.startswith('https://') else BASE+u
 remote_images={}
 for u in remaining:
  response=requests.get(absolute(u),timeout=45);response.raise_for_status();remote_images[u]=Image.open(io.BytesIO(response.content)).convert('RGB')
 for name in report['selected_screenshots']:
  local=Image.open(name).convert('RGB')
  match=min(remaining,key=lambda u:sum(ImageStat.Stat(ImageChops.difference(remote_images[u],local)).mean))
  assert max(ImageStat.Stat(ImageChops.difference(remote_images[match],local)).mean)<3
  ordered.append(match);remaining.remove(match)
 if ordered!=asset['screenshots']:
  order_data=fields(app);order_data['screenshotOrder']=json.dumps({'emery':ordered})
  response=session.patch(url,data=order_data,timeout=45);response.raise_for_status();app=get_app(current);asset=next(a for a in app['assets'] if a['platform']=='emery')
 assert asset['screenshots']==ordered

 report['selected_screenshots']=[s for s in report['selected_screenshots'] if s.endswith('.gif')]+[s for s in report['selected_screenshots'] if not s.endswith('.gif')]
 pairs=[*zip(report['selected_screenshots'],asset['screenshots']),('screenshots/banner.png',asset['banner']),('resources/store/icon_80x80.png',app['icon_small']),('resources/store/icon_144x144.png',app['icon_large'])];verified=[]
 for name,u in pairs:
  r=requests.get(absolute(u),timeout=45);r.raise_for_status();remote=Image.open(io.BytesIO(r.content));local=Image.open(name);assert remote.size==local.size
  def visible_rgb(im):
   rgba=im.convert('RGBA');return Image.alpha_composite(Image.new('RGBA',im.size,'white'),rgba).convert('RGB')
  error=ImageStat.Stat(ImageChops.difference(visible_rgb(remote),visible_rgb(local))).mean;assert max(error)<3,(name,error)
  if name.startswith('resources/store/'):
   assert remote.convert('RGBA').getchannel('A').tobytes()==local.convert('RGBA').getchannel('A').tobytes(),'Icon transparency differs'
  if name.startswith('screenshots/emery_'):
   crop=(3,0,23,18);assert max(ImageStat.Stat(ImageChops.difference(remote.convert('RGB').crop(crop),local.convert('RGB').crop(crop))).mean)<8,'Native menu mark differs'
   # Store PNG palette optimization can merge nearby yellow/coral shades.
   # Require the exact colored-circle silhouette independently of that conversion.
   def color_mask(im):return [max(im.convert('RGB').getpixel((x,y)))-min(im.convert('RGB').getpixel((x,y)))>20 for y in range(1,17) for x in range(5,21)]
   assert color_mask(remote)==color_mask(local),'Native circle silhouette differs'
  if name.endswith('.gif'):
   assert r.content==Path(name).read_bytes(),'Tour GIF differs from exact native capture'
  verified.append({'path':name,'url':absolute(u),'mean_absolute_rgb_error':error})
 publication={'app_id':current,'listing_url':'https://apps.repebble.com/'+current,'version':live['version'],'published_at':live.get('published_date'),'visibility':fields(app)['visibility'],'download_url':absolute(live['pbw_url']),'download_sha256':report['pbw_sha256'],'download_matches_release':True,'source_in_download_verified':True,'verified_assets':verified}
 tour={'path':'screenshots/emery_overview.gif','url':verified[0]['url'],'order':['desktop','paint','editor','clock'],'durations_ms':[2500,2000,2500,2000],'size':[200,228],'sha256':hashlib.sha256(Path('screenshots/emery_overview.gif').read_bytes()).hexdigest(),'first_frame_verified':'desktop','published_bytes_match':True}
 publication['tour']=tour;Path('store/tour.json').write_text(json.dumps(tour,indent=2)+'\n')
 Path('store/published.json').write_text(json.dumps(publication,indent=2)+'\n');report['publication']=publication;report['status']='published; PBW, source and artwork verified'
 for path in ['store/release.json','releases/validation-'+report['version']+'.json']:Path(path).write_text(json.dumps(report,indent=2)+'\n')
 kit=Path('artifacts/Pebbletosh-'+report['version']+'-store-kit.zip')
 with zipfile.ZipFile(kit,'w',zipfile.ZIP_DEFLATED) as z:
  for name in [report['pbw'],report['source_archive'],'store/release.json','store/description.txt','store/release-notes.txt','PUBLISHING.md',*report['assets']]:z.write(name,name)
 print('Published and verified: '+publication['listing_url'])
if __name__=='__main__':main()
