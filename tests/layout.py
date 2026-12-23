"""Check the player at desktop, tablet, landscape and portrait sizes."""
from pathlib import Path
import os
from playwright.sync_api import sync_playwright
from server import serve

desktop=[(1920,1080),(1440,900),(1366,768),(1200,700),(1024,600),(960,540),
         (800,450),(850,600),(768,1024),(720,550),(640,640),(700,500),(580,620),(501,550)]
touch=[(320,568),(360,640),(375,667),(390,844),(393,730),(430,932),(470,652),(540,720),
       (600,768),(740,910),(768,1024),(820,1180),(1024,1366),(768,700),(568,320),(640,360),
       (667,375),(812,375),(844,390),(1024,768),(1180,820),(1366,1024),(1920,1080)]

with serve() as url, sync_playwright() as pw:
    chrome=os.environ.get('CHROME','/opt/google/chrome/chrome')
    browser=pw.chromium.launch(executable_path=chrome if Path(chrome).exists() else None)
    for mobile,sizes in ((False,desktop),(True,touch)):
        page=browser.new_page(has_touch=mobile,is_mobile=mobile)
        page.goto(url)
        page.wait_for_selector('.ready')
        for w,h in sizes:
            page.set_viewport_size({'width':w,'height':h})
            measurements=page.evaluate("""() => {
                const r=s=>document.querySelector(s).getBoundingClientRect();
                const view=r('canvas'), pad=r('#dpad'), actions=r('.actions');
                const html=document.documentElement;
                const overlap=pad.width && pad.top<view.bottom && pad.bottom>view.top
                  ? Math.max(0, pad.right-view.left,view.right-actions.left):0;
                return {
                  aspect:view.width/view.height, overlap, pad:pad.width,
                  overflow:Math.max(html.scrollWidth-innerWidth,html.scrollHeight-innerHeight),
                  bottom:Math.max(r('.start').bottom,actions.bottom,pad.bottom,view.bottom),
                  download:r('#download').width || r('#disc-link').width
                };
            }""")
            case=(mobile,w,h,measurements)
            assert abs(measurements['aspect']-4/3)<.01,case
            assert not measurements['overlap'] and measurements['overflow']<=1,case
            assert measurements['bottom']<=h+1 and measurements['download']>0,case
            if mobile: assert measurements['pad']>0,case
        page.close()
    browser.close()
print(f'{len(desktop)+len(touch)} player layouts passed.')
