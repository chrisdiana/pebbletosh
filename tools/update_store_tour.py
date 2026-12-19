#!/usr/bin/env python3
"""Replace the first store screenshot with the verified four-page native tour."""
from pathlib import Path
import hashlib,io,json,requests
from PIL import Image,ImageSequence
from pebble_tool.account import get_account
ROOT=Path(__file__).resolve().parents[1];BASE='https://appstore-api.repebble.com';APP='2741e985674d4c54a4f19550'
def main():
 path=ROOT/'screenshots/emery_overview.gif';payload=path.read_bytes();gif=Image.open(path)
 names=['desktop','paint','editor','clock'];durations=[2500,2000,2500,2000]
 assert gif.size==(200,228) and gif.n_frames==4
 for i,frame in enumerate(ImageSequence.Iterator(gif)):
  assert frame.info.get('duration')==durations[i]
  assert frame.convert('RGB').tobytes()==Image.open(ROOT/f'screenshots/tour_{names[i]}.png').convert('RGB').tobytes()
 s=requests.Session();r=s.post(BASE+'/api/auth/firebase/session',json={'idToken':get_account(auth_provider='firebase').get_access_token()},timeout=30);r.raise_for_status();url=BASE+'/api/dashboard/apps/'+APP
 def app():
  r=s.get(url,timeout=30);r.raise_for_status();return r.json()['app']
 def fields(a):return {'title':a['title'],'description':a['description'],'website':a.get('website') or '','source':a.get('source') or '','visibility':'unlisted' if a.get('unlisted') else 'listed' if a['visible'] else 'hidden','iconTintable':str(bool(a.get('icon_tintable'))).lower()}
 before=app();asset=next(a for a in before['assets'] if a['platform']=='emery');existing=asset['screenshots'];assert len(existing)==5
 def absolute(u):return u if u.startswith('https://') else BASE+u
 first=requests.get(absolute(existing[0]),timeout=30);first.raise_for_status()
 if first.content!=payload:
  assert existing[0].endswith('.gif');data=fields(before);data['deletedScreenshots']=json.dumps({'emery':[existing[0]]})
  r=s.patch(url,data=data,files={'screenshots_emery':('emery_overview.gif',payload,'image/gif')},timeout=60);r.raise_for_status()
  middle=app();shots=next(a for a in middle['assets'] if a['platform']=='emery')['screenshots'];new=[u for u in shots if u not in existing];assert len(new)==1 and len(shots)==5
  data=fields(middle);data['screenshotOrder']=json.dumps({'emery':[new[0],*existing[1:]]});r=s.patch(url,data=data,timeout=45);r.raise_for_status()
 after=app();live=next(a for a in after['assets'] if a['platform']=='emery');assert live['screenshots'][1:]==existing[1:];assert live['banner']==asset['banner'];assert after['description']==before['description'];assert after['latest_release']['id']==before['latest_release']['id']
 r=requests.get(absolute(live['screenshots'][0]),timeout=45);r.raise_for_status();assert r.content==payload
 record={'path':'screenshots/emery_overview.gif','url':absolute(live['screenshots'][0]),'order':names,'durations_ms':durations,'size':[200,228],'sha256':hashlib.sha256(payload).hexdigest(),'first_frame_verified':'desktop','published_bytes_match':True}
 report=json.loads((ROOT/'store/release.json').read_text());report['selected_screenshots']=[record['path'],*[p for p in report['selected_screenshots'] if not p.endswith('.gif')]];report['assets'].pop('screenshots/emery_code.gif',None);report['assets'][record['path']]={'size':[200,228],'bytes':len(payload),'sha256':record['sha256']}
 report['publication']['verified_assets'][0]={'path':record['path'],'url':record['url'],'mean_absolute_rgb_error':[0,0,0]};report['publication']['tour']=record
 for p in [ROOT/'store/release.json',ROOT/f'releases/validation-{report["version"]}.json']:p.write_text(json.dumps(report,indent=2)+'\n')
 (ROOT/'store/published.json').write_text(json.dumps(report['publication'],indent=2)+'\n');(ROOT/'store/tour.json').write_text(json.dumps(record,indent=2)+'\n')
 print('Published tour verified: desktop -> Paint -> editor -> Clock; 9 seconds; frame0 desktop.')
if __name__=='__main__':main()
