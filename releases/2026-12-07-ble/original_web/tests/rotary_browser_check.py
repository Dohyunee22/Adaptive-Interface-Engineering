from pathlib import Path
from playwright.sync_api import sync_playwright
import os
root=Path(__file__).resolve().parents[1]
out=Path(os.environ.get('SCREENSHOT_DIR','/tmp/ad-rotary-restored'));out.mkdir(exist_ok=True,parents=True)
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.environ.get('CHROMIUM_PATH','/usr/bin/chromium'),args=['--no-sandbox'])
 page=b.new_page(viewport={'width':1440,'height':1050});errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 page.clock.install();page.set_content((root/'site/index.html').read_text());page.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')")
 # Time is accelerated deterministically; keyboard is the only dial input.
 knob=page.locator('#knob');knob.focus()
 def t(n):return page.locator('#'+n).text_content()
 def wait(ms):page.clock.run_for(ms)
 def turn(n):
  for _ in range(abs(n)):
   knob.press('ArrowRight' if n>0 else 'ArrowLeft');wait(140)
 def eq(n,v):assert t(n)==v,(n,t(n),v)
 eq('pageIndex','Light');eq('phase','ROTATE TO BROWSE');turn(1);eq('pageIndex','Activity');eq('phase','STOP TO ENTER');wait(1500);eq('phase','ROTATE TO SELECT')
 turn(-4);assert 'STOPWATCH TOGGLE' in t('option');eq('heading','STOPWATCH');page.screenshot(path=str(out/'rotary_stopwatch.png'),full_page=True);wait(2100);assert 'RUNNING' in t('featureDetail');wait(1600)
 # Browse away and return; no tab click to operate stopwatch.
 turn(1);turn(-1);wait(1500);turn(-4);wait(2100);assert 'READY / PAUSED' in t('featureDetail');saved=t('swValue');wait(500);eq('swValue',saved)
 # Timer also accessible from the same physical-style Activity menu.
 turn(1);turn(-1);wait(1500);turn(2);assert 'FOCUS 5 MIN' in t('option');eq('heading','FOCUS TIMER');page.screenshot(path=str(out/'rotary_timer.png'),full_page=True);wait(2100);eq('timerState','RUNNING');assert t('timerValue').startswith('04:') or t('timerValue')=='05:00';assert page.locator('[data-minutes="5"]').get_attribute('aria-pressed')=='true'
 # Exit to Light, enter by dwell, adjust once and wait for ACK.
 turn(-1);eq('pageIndex','Light');wait(1500);eq('phase','ROTATE TO ADJUST');turn(1);wait(220);eq('applied','76%');wait(8100);eq('phase','ROTATE TO BROWSE');turn(1);eq('pageIndex','Activity')
 # Independent tab reflects same timer; no duplicated clock.
 page.locator('[data-tab="timer"]').click();eq('timerState','RUNNING');assert t('timerValue')<'05:00'
 assert not errors,errors
 b.close()
print('PASS: browser keyboard rotation only: Activity entry, stopwatch start/pause, timer 5 min, shared tab state, Light adjustment/ACK and idle return')
