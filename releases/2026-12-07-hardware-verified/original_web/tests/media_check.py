from pathlib import Path
from playwright.sync_api import sync_playwright
import os
from local_site import serve
url=serve()
with sync_playwright() as p:
    b=p.chromium.launch(executable_path=os.environ.get('CHROMIUM_PATH') or ('/usr/bin/chromium' if Path('/usr/bin/chromium').exists() else None),args=['--no-sandbox'])
    page=b.new_page(viewport={'width':1440,'height':1000}); errors=[]; page.on('pageerror',lambda e:errors.append(str(e)))
    page.goto(url);page.wait_for_function("document.querySelector('#ready').textContent.includes('VIRTUAL ONLY')")
    page.get_by_role('button',name='Design Gallery').click(); videos=page.locator('.studio-films video'); assert videos.count()==2
    for v in videos.all(): assert v.evaluate('v=>v.controls&&!v.autoplay&&v.paused')
    page.wait_for_function("Array.from(document.querySelectorAll('.studio-films video')).every(v=>v.readyState>=1)",timeout=10000)
    for i,dims in enumerate([(1920,1080),(1080,1920)]):assert tuple(videos.nth(i).evaluate('v=>[v.videoWidth,v.videoHeight]'))==dims
    for v in videos.all():v.evaluate('v=>v.muted=true')
    videos.nth(0).evaluate('v=>v.play()');page.wait_for_function("!document.querySelectorAll('.studio-films video')[0].paused")
    videos.nth(1).evaluate('v=>v.play()');page.wait_for_function("document.querySelectorAll('.studio-films video')[0].paused && !document.querySelectorAll('.studio-films video')[1].paused")
    page.get_by_role('button',name='Control',exact=True).click();assert all(v.evaluate('v=>v.paused') for v in videos.all())
    page.get_by_role('button',name='Design Gallery').click();page.screenshot(path=os.environ.get('MEDIA_SCREENSHOT','/tmp/AccessibleDial_Studio_Groove_Gallery.png'),full_page=True)
    mobile=b.new_page(viewport={'width':390,'height':844},is_mobile=True,has_touch=True);mobile.goto(url);mobile.get_by_role('button',name='Design Gallery').click();assert mobile.evaluate('document.documentElement.scrollWidth<=innerWidth');assert not errors,errors
    print('PASS: Chromium HTTP-served MP4: native controls, dimensions, no autoplay, playback, mutual pause, tab pause, mobile no overflow.')
    b.close()
