from pathlib import Path
from playwright.sync_api import sync_playwright
import os
root=Path(__file__).resolve().parents[1]
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox'])
 page=b.new_page(viewport={'width':1360,'height':940});errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 page.clock.install();page.set_content((root/'site/index.html').read_text());page.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')")
 knob=page.locator('#knob');knob.focus()
 def text(n):return page.locator('#'+n).text_content()
 def eq(n,v):assert text(n)==v,(n,text(n),v)
 def wait(ms):page.clock.run_for(ms)
 def turn(n):
  for _ in range(abs(n)):
   knob.press('ArrowRight' if n>0 else 'ArrowLeft');wait(140)
 def menu(p,option):
  eq('pageIndex',p);wait(1500);eq('phase','ROTATE TO SELECT');turn(option);wait(2100)
 assert not page.locator('#shortcutMode').is_checked();eq('pageIndex','Light');turn(1);eq('heading','TIMER');eq('value','00:00');menu('Timer',1);eq('timerState','RUNNING');eq('footerText','TURN L/R TO STOP');assert text('value') in ('05:00','04:59')
 page.clock.fast_forward(61000);eq('heading','TIMER');eq('subtitle','RUNNING');assert text('value').startswith('03:');eq('footerText','TURN L/R TO STOP');page.screenshot(path='/tmp/ad_timer_locked.png',full_page=True)
 turn(-1);eq('heading','TIMER');eq('subtitle','STOPPED');eq('footerText','TURN TO BROWSE');saved=text('value');page.clock.fast_forward(61000);eq('value',saved);turn(1);eq('pageIndex','Stopwatch');menu('Stopwatch',1);eq('swState','RUNNING');page.clock.fast_forward(62000);eq('heading','STOPWATCH');eq('footerText','TURN L/R TO STOP');assert text('value').startswith('01:');page.screenshot(path='/tmp/ad_watch_locked.png',full_page=True)
 turn(1);eq('subtitle','STOPPED');saved=text('value');page.clock.fast_forward(10000);eq('value',saved);turn(-1);eq('pageIndex','Timer');menu('Timer',1);eq('subtitle','RUNNING');page.clock.fast_forward(301000);eq('heading','TIMER');eq('value','00:00');eq('subtitle','COMPLETE');page.clock.fast_forward(65000);eq('subtitle','COMPLETE');page.screenshot(path='/tmp/ad_timer_complete.png',full_page=True)
 turn(-1);eq('pageIndex','Light');wait(1500);eq('phase','ROTATE TO ADJUST');turn(1);wait(250);eq('applied','76%');assert not errors,errors
 # Mobile time screen remains on main interface, without horizontal overflow.
 page.set_viewport_size({'width':390,'height':844});page.clock.fast_forward(9000);turn(1);eq('pageIndex','Timer');menu('Timer',1);eq('footerText','TURN L/R TO STOP');assert page.evaluate('document.documentElement.scrollWidth<=innerWidth');page.screenshot(path='/tmp/ad_time_mobile.png',full_page=True)
 b.close()
print('PASS: Chromium dial-only: main Timer/Stopwatch, running lock >61s, both stop directions, retained results, natural completion and Light ACK, mobile width')
