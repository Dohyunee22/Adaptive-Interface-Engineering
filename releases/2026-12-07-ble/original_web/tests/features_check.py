from pathlib import Path
from playwright.sync_api import sync_playwright
import os
root=Path(__file__).resolve().parents[1];out=Path(os.environ.get('SCREENSHOT_DIR','/tmp/ad-features'));out.mkdir(exist_ok=True,parents=True)
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.environ.get('CHROMIUM_PATH','/usr/bin/chromium'),args=['--no-sandbox']);page=b.new_page(viewport={'width':1440,'height':1000});errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 page.set_content((root/'site/index.html').read_text());page.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')")
 page.locator("#shortcutMode").check()
 def select(n):page.locator(f'[data-screen="{n}"]').click()
 def action(v):page.locator('#actions').get_by_role('button',name=v,exact=True).click()
 select(4);action('현재 밝기 학습');assert '75%' in page.locator('#featureDetail').inner_text();assert page.locator('#featureDetail .sample-row').count()==1;page.screenshot(path=str(out/'preference.png'),full_page=True)
 select(8);action('Preset 1 저장');action('Capsule 1 저장');assert 'Preset 75%' in page.locator('#featureDetail').inner_text();assert 'Audio ON' in page.locator('#featureDetail').inner_text();page.screenshot(path=str(out/'profiles.png'),full_page=True)
 select(12);page.locator('#featureAudio').click();assert 'MUTED' in page.locator('#featureDetail').inner_text();page.locator('#featureAudio').click();action('Sound Sculpture');assert page.locator('#featureDetail .active').count()==1;assert 'C5' in page.locator('#featureDetail .active').inner_text();page.screenshot(path=str(out/'audio.png'),full_page=True);page.locator('#featureArtExit').click();assert page.locator('#featureDetail .active').count()==0
 assert not errors,errors
 b.close()
print('PASS: browser feature data, preference observation, capsule preset snapshot, audio mute and sculpture note/exit')
