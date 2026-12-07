from pathlib import Path
from playwright.sync_api import sync_playwright
import os
root=Path(__file__).resolve().parents[1]/'site'
html=(root/"index.html").read_text()
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.environ.get('CHROMIUM_PATH','/usr/bin/chromium'),args=['--no-sandbox'])
 page=b.new_page(viewport={'width':1440,'height':1050});errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.clock.install();page.set_content(html);page.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')")
 def tab(x):page.locator(f'[data-tab="{x}"]').click()
 def text(x):return page.locator('#'+x).text_content()
 def turn(n):
  for _ in range(abs(n)):
   page.locator('#knob').press('ArrowRight' if n>0 else 'ArrowLeft');page.clock.run_for(140)
 assert not page.locator('#shortcutMode').is_checked();assert page.locator('[data-screen="11"]').is_disabled();assert page.locator('#actions').is_hidden()
 turn(-1);assert text('pageIndex')=='System';page.clock.run_for(1500);turn(-2);assert 'MATRIX STATUS' in text('option');page.clock.run_for(2100);assert 'VIRTUAL MATRIX READY' in text('actionNotice')
 tab('lab');page.locator('#matrixAvailable').uncheck();page.locator('#audioAvailable').uncheck();tab('control');assert text('matrixMode')=='OFF';assert 'UNAVAILABLE' in text('featureDetail');turn(1);turn(-1);page.clock.run_for(1500);turn(-1);assert 'AUDIO STATUS' in text('option');page.clock.run_for(2100);assert 'VIRTUAL AUDIO OFF' in text('actionNotice')
 tab('lab');page.locator('#connected').uncheck();tab('control');assert 'STATE UNCONFIRMED' in text('featureDetail');assert text('value')=='NOT READY';tab('lab');page.locator('#connected').check();page.locator('#matrixAvailable').check();page.locator('#audioAvailable').check();tab('control');page.locator('#shortcutMode').check();assert not page.locator('[data-screen="11"]').is_disabled();page.locator('[data-screen="12"]').click();assert text('pageIndex')=='Audio';assert not errors,errors
 tab('gallery');assert page.locator('video').count()==2
 mobile=b.new_page(viewport={'width':390,'height':844},is_mobile=True,has_touch=True);mobile.set_content(html);mobile.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')");assert mobile.evaluate('document.documentElement.scrollWidth<=innerWidth');mobile.screenshot(path='/tmp/ad_updated_mobile.png',full_page=True)
 b.close()
print('PASS: in-memory Chromium, rotary-only default, 2 new status routes, output faults, unknown link, optional shortcuts, gallery presence and mobile width')
