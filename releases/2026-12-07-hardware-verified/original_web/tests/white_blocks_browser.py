from pathlib import Path
from playwright.sync_api import sync_playwright
import os
from local_site import serve
url=serve()
root=Path(__file__).resolve().parents[1]
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.environ.get('CHROMIUM_PATH') or ('/usr/bin/chromium' if Path('/usr/bin/chromium').exists() else None),args=['--no-sandbox'])
 page=b.new_page(viewport={'width':1360,'height':940});errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 page.clock.install();page.goto(url);page.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')")
 def text(n):return page.locator('#'+n).text_content()
 def eq(n,v):assert text(n)==v,(n,text(n),v)
 def wait(ms):page.clock.fast_forward(ms)
 def turn(n):
  for _ in range(abs(n)):
   page.locator('#rotateRight' if n>0 else '#rotateLeft').click();wait(160)
 def select(n):page.locator(f'[data-screen="{n}"]').click()
 def action(v):page.locator('#actions').get_by_role('button',name=v,exact=True).click()
 assert page.locator('#shortcutMode').is_checked();assert page.locator('#sections button').count()==16;eq('pageIndex','Light');assert page.locator('#lcdBg').get_attribute('fill')=='#f3f0e7'
 select(13);eq('heading','TIMER');action('5분 시작');eq('subtitle','RUNNING');assert page.locator('[data-screen="15"]').is_disabled();wait(61000);eq('heading','TIMER');eq('footerText','TURN L/R TO STOP');turn(-1);eq('subtitle','STOPPED');saved=text('value');wait(5000);eq('value',saved);turn(1);eq('pageIndex','Stopwatch');action('시작 / 이어서 시작');wait(61000);eq('heading','STOPWATCH');eq('subtitle','RUNNING');turn(1);eq('subtitle','STOPPED');wait(800);turn(1)
 select(15);action('게임 시작');assert page.locator('#gameScreen').is_visible();eq('phase','BLOCKS · PLAYING');assert page.locator('[data-screen="0"]').is_disabled();before=page.locator('#gameScreen').inner_html();turn(1);assert page.locator('#gameScreen').inner_html()!=before;turn(-1);wait(8200);eq('phase','BLOCKS · RESULT');wait(800);turn(1);assert not page.locator('#gameScreen').is_visible()
 select(0);action('+ 밝기');wait(350);eq('applied','76%');page.locator('[data-tab="gallery"]').click();assert page.locator('#gallery video').count()==2;assert page.locator('#gallery .board').count()==1;page.wait_for_function("document.querySelector('#gallery .board').naturalWidth>0");assert page.locator('#gallery video source').evaluate_all('els=>els.map(e=>e.getAttribute("src"))')==['assets/media/studio-groove-16x9.mp4','assets/media/studio-groove-9x16.mp4'];assert not errors,errors
 mobile=b.new_page(viewport={'width':390,'height':844},is_mobile=True,has_touch=True);mobile.goto(url);mobile.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')");assert mobile.evaluate('document.documentElement.scrollWidth<=innerWidth');assert mobile.locator('#rotateLeft').is_visible() and mobile.locator('#rotateRight').is_visible();mobile.locator('#rotateRight').tap();assert mobile.locator('#pageIndex').text_content()=='Timer';b.close()
print('PASS: Chromium default White and shortcuts, 16 sidebar pages, click/tap directions, persistent timer/stopwatch and locks, game movement and idle exit, Light ACK, three-item gallery, mobile width')
