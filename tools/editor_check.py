from playwright.sync_api import sync_playwright
from pathlib import Path
import json
import sys, tempfile
cache=tempfile.TemporaryDirectory()
d=Path(sys.argv[2] if len(sys.argv)>2 else cache.name)
d.mkdir(parents=True,exist_ok=True)

with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=sys.argv[1] if len(sys.argv)>1 else None)
 p=b.new_page(viewport={'width':1560,'height':980})
 errors=[]
 p.on('pageerror',lambda e: errors.append(str(e)))
 p.set_default_timeout(18000)
 p.goto(Path('Studio.html').resolve().as_uri())
 def shot(name):p.screenshot(path=d/(name+'26.png'))
 def click(s):p.locator(s).first.click()
 def tab(i):p.locator('nav button').nth(i).click()
 def export(f):
  with p.expect_download() as e:click('#export')
  e.value.save_as(f)
 print(p.locator('#msg').inner_text(),flush=True)
 shot('studio')
 export(d/'valley.json')
 src=Path('mods/valley.json').read_bytes()
 assert src==(d/'valley.json').read_bytes()
 for i in range(11):
  tab(i)
  if i in (2,3,4,5,6):shot(['','','banner','family','law','town','graph'][i])
 tab(0)
 click('aside button');export(d/'same.json')
 assert src==(d/'same.json').read_bytes()
 p.locator('aside input').nth(2).fill('8332')
 p.keyboard.press('Tab');click('aside button');export(d/'new.json')
 assert json.load(open(d/'new.json'))['terrain']!=json.loads(src)['terrain']
 p.locator('#upload').set_input_files('mods/valley.json');p.wait_for_timeout(200)
 export(d/'round.json');assert src==(d/'round.json').read_bytes()
 p.locator('#tools select').first.select_option('4')
 p.locator('canvas').click(position={'x':278,'y':245})
 click('#undo');export(d/'restore.json');assert src==(d/'restore.json').read_bytes()
 tab(6);click('#tools button');p.reload();tab(6);assert p.locator('#graph button').count()==6
 p.locator('#lang').select_option('SK');tab(5);p.locator('#lang').select_option('EN');tab(1)
 tab(10)
 for i,path in enumerate(['assets/models/lantern.obj','assets/models/sun.png','assets/sound/studio.wav','assets/sound/leaf.wav']):
  p.locator('aside input').nth(i).set_input_files(path)
  p.wait_for_function('n => document.querySelectorAll("aside button").length===n',arg=i+1)
 export(d/'media.json')
 media=json.loads((d/'media.json').read_bytes())
 print('mesh vertices / RGB / PCM / FX hex',*[len(media[v]) for v in ['mesh','texture','music','effect']])
 assert len(media['texture'])==24576 and len(media['music'])==1323000
 assert not errors,errors
 print('OK browser roundtrip, map, history, persistence, languages, media, 11 tabs')
 b.close()
