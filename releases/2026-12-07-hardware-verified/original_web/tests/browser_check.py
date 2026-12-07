from pathlib import Path
from playwright.sync_api import sync_playwright
import os, re
root=Path(__file__).resolve().parents[1]
output=Path(os.environ.get('SCREENSHOT_DIR','/tmp/ad-concept-preview'));output.mkdir(parents=True,exist_ok=True)
html=(root/'site/index.html').read_text()
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.environ.get('CHROMIUM_PATH','/usr/bin/chromium'),args=['--no-sandbox'])
 page=b.new_page(viewport={'width':1440,'height':1000});errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 page.set_content(html);page.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')")
 page.locator("#shortcutMode").check()
 def select(n):page.locator(f'[data-screen="{n}"]').click()
 def tab(n):page.locator(f'[data-tab="{n}"]').click()
 def text(n):return page.locator('#'+n).text_content()
 def expect(n,v):assert text(n)==v,(n,text(n),v)
 def action(v):page.locator('#actions').get_by_role('button',name=v,exact=True).click()
 expect('value','75%');expect('subtitle','SETTING APPLIED');page.screenshot(path=str(output/'control.png'),full_page=True)
 select(1);expect('value','DARK');expect('subtitle','LOW AMBIENT LIGHT')
 select(3);expect('value','1%');expect('subtitle','PRECISION MODE');action('25% · 빠름');expect('value','25%')
 select(0);action('+ 밝기');page.wait_for_timeout(260);expect('value','100%');expect('subtitle','UPPER LIMIT');expect('footerText','MAXIMUM BRIGHTNESS');page.screenshot(path=str(output/'maximum.png'),full_page=True)
 select(5);expect('value','SYNCED');select(12);expect('value','GUIDE');expect('subtitle','SOUND FEEDBACK')
 tab('lab');page.locator('#adc').fill('3000');tab('control');select(4);expect('value','10%');expect('subtitle','NORMAL MODE');action('추천 감도 적용');assert text('step')=='10%'
 tab('lab');page.locator('#connected').uncheck();tab('control');expect('value','NOT READY');expect('subtitle','CONTROL UNAVAILABLE');assert page.locator('#actions button').first.is_disabled();tab('lab');page.locator('#connected').check();page.locator('#sensor').uncheck();tab('control');expect('value','NOT READY');expect('footerText','CHECK SENSOR');tab('lab');page.locator('#sensor').check();page.locator('#ambientEnabled').uncheck();tab('control');select(4);assert page.locator('#actions').get_by_role('button',name='추천 감도 적용').is_disabled()
 tab('stopwatch');page.locator('#swToggle').click();page.wait_for_timeout(330);page.locator('#swToggle').click();paused=text('swValue');page.wait_for_timeout(250);expect('swValue',paused);page.locator('#swToggle').click();page.wait_for_timeout(330);assert text('swValue')>paused;page.locator('#swToggle').click();page.screenshot(path=str(output/'stopwatch.png'),full_page=True);tab('control');tab('stopwatch');assert text('swState')=='PAUSED';page.locator('#swReset').click();expect('swValue','00:00.0')
 tab('timer');page.locator('[data-minutes="5"]').click();expect('timerValue','05:00');page.locator('#timerToggle').click();page.wait_for_timeout(1150);assert text('timerValue')<'05:00';page.locator('#timerToggle').click();paused=text('timerValue');page.wait_for_timeout(1100);expect('timerValue',paused);page.locator('#timerToggle').click();assert text('timerState')=='RUNNING';page.screenshot(path=str(output/'timer.png'),full_page=True);page.locator('#timerReset').click();expect('timerValue','05:00')
 tab('gallery');assert page.locator('.board').evaluate('img=>img.complete&&img.naturalWidth>0');assert page.locator('video').count()==2
 assert not errors,errors
 mobile=b.new_page(viewport={'width':390,'height':844},is_mobile=True,has_touch=True);mobile.set_content(html);mobile.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')");assert mobile.evaluate('document.documentElement.scrollWidth<=innerWidth');mobile.screenshot(path=str(output/'mobile.png'),full_page=True);mobile.locator('[data-tab="timer"]').click();assert mobile.evaluate('document.documentElement.scrollWidth<=innerWidth');mobile.screenshot(path=str(output/'mobile_timer.png'),full_page=True)
 b.close()
print('PASS: all eight board states, real WASM actions/ACK, missing sensor guard, separate stopwatch resume and timer pause/resume, gallery and mobile')
