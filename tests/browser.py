"""Player integration checks against the real WebAssembly emulator."""
from base64 import b64decode
from io import BytesIO
from hashlib import sha256
from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image
from server import serve
import os, sys, time

root=Path(__file__).resolve().parent.parent
out=root/'build/browser'
out.mkdir(parents=True,exist_ok=True)
iso=(root/'web/LeakyPigeon.iso').read_bytes()

def canvas(page, name=None):
    data=page.evaluate("document.querySelector('canvas').toDataURL()")
    binary=b64decode(data.split(",")[1])
    if name: (out/f"{name}.png").write_bytes(binary)
    return Image.open(BytesIO(binary)).convert('RGB')

def compare(a,b):
    return sum(x!=y for x,y in zip(a.tobytes(),b.tobytes()))

def wait(page, ms):
    page.wait_for_timeout(ms)

def ready(page):
    page.wait_for_selector('.ready', timeout=10000)
    assert page.locator("#loading").is_hidden()
    assert page.evaluate("document.documentElement.scrollWidth<=innerWidth+1")
    assert page.evaluate("document.documentElement.scrollHeight<=innerHeight+1")
    w=page.locator("canvas").bounding_box()
    assert abs(w['width']/w['height']-4/3)<.01

def test(url,pw,engine):
    if engine=="chromium":
        chrome = os.environ.get("CHROME","/opt/google/chrome/chrome")
        b=pw.chromium.launch(executable_path=chrome if Path(chrome).exists() else None,headless=True)
    else: b=getattr(pw,engine).launch()
    errors=[]
    def watch(page):
        if url.startswith("file:"):
            page.context.set_offline(True)
        page.on("pageerror",lambda e: errors.append(str(e)))
        page.on("console",lambda m: errors.append(m.text) if m.type=="error" else None)
    desktop=b.new_page(viewport={"width":1366,"height":768})
    watch(desktop)
    desktop.add_init_script("""
        window.framesDrawn=0;window.audioCount=0;window.maxSample=0;
        const original=CanvasRenderingContext2D.prototype.putImageData;
        CanvasRenderingContext2D.prototype.putImageData=function(...args) {
            window.framesDrawn++;return original.apply(this,args);
        };
        const start=AudioBufferSourceNode.prototype.start;
        AudioBufferSourceNode.prototype.start=function(...args){
          window.audioCount++;
          for(const v of this.buffer.getChannelData(0)) window.maxSample=Math.max(window.maxSample,Math.abs(v));
          return start.apply(this,args);
        }
    """)
    desktop.goto(url)
    ready(desktop)
    wait(desktop,200)
    desktop.screenshot(path=out/f"{engine}-title.png")
    title=canvas(desktop,"title")
    assert title.size==(320,240) and len(title.getcolors(100000))>500
    desktop.keyboard.press("Enter")
    wait(desktop,550)
    assert compare(canvas(desktop,"intro"),title)>70000
    desktop.keyboard.press("Space")
    wait(desktop,450)
    assert desktop.evaluate("audioCount > 4 && maxSample > 0.005"),"audio not playing"
    initial,started,first=desktop.evaluate("[audioCount,performance.now(),framesDrawn]")
    desktop.keyboard.down("Space")
    desktop.keyboard.down("c")
    wait(desktop,1300)
    count,ended,blits=desktop.evaluate("[audioCount,performance.now(),framesDrawn]")
    rate=1000*(count-initial)/(ended-started)
    print("Emulated fields/s",round(rate,1),"repaints/s",round(1000*(blits-first)/(ended-started),1))
    assert 45<rate<65
    desktop.screenshot(path=out/f"{engine}-game.png")
    desktop.keyboard.up("c")
    desktop.keyboard.up("Space")
    desktop.keyboard.press("Enter")
    wait(desktop,180)
    pause=canvas(desktop,"pause")
    wait(desktop,270)
    assert compare(pause,canvas(desktop))==0, "pause did not stop gameplay"
    desktop.keyboard.press("Enter")
    wait(desktop,240)
    assert compare(pause,canvas(desktop))>23000
    desktop.locator("#controls").click()
    assert desktop.locator("#help").is_visible()
    # Emulation stops synchronously. A repaint already queued for the last
    # emulated field can still arrive at the next display refresh.
    stopped=desktop.evaluate("audioCount")
    desktop.evaluate("new Promise(resolve=>requestAnimationFrame(resolve))")
    helpFrame=canvas(desktop)
    wait(desktop,330)
    assert desktop.evaluate("audioCount")==stopped, "emulation advanced during help"
    assert compare(helpFrame,canvas(desktop))==0
    desktop.screenshot(path=out/"help.png")
    desktop.keyboard.press("Escape")
    wait(desktop,300)
    assert compare(helpFrame,canvas(desktop))>1000
    desktop.keyboard.press("Enter")
    wait(desktop,180)
    assert desktop.locator("#help").is_hidden(), "help stole controller input"
    paused=canvas(desktop)
    wait(desktop,240)
    assert compare(paused,canvas(desktop))==0
    desktop.keyboard.press("Enter")
    desktop.locator("#volume").click()
    assert "Unmute" in desktop.locator("#volume").get_attribute("aria-label")
    desktop.keyboard.press("m")
    assert desktop.locator("#volume").get_attribute("aria-label").startswith("Mute")
    desktop.locator("#fullscreen").click()
    wait(desktop,320)
    assert desktop.locator("#player.full").is_visible()
    desktop.screenshot(path=out/"fullscreen.png")
    desktop.locator("#exit").click(force=True)
    wait(desktop,180)
    assert desktop.locator("#mast, .mast").is_visible()
    desktop.locator("#reset").click()
    desktop.locator("#confirm .cancel").click()
    desktop.locator("#reset").click()
    desktop.locator("#reboot").click()
    wait(desktop,700)
    delta=compare(title,canvas(desktop,"reboot"))
    print("Title variation after restart",delta)
    assert delta<8000
    desktop.locator("canvas").click()
    wait(desktop,340)
    assert compare(title,canvas(desktop))>70000
    with desktop.expect_download() as info:
        desktop.locator("#download").click()
    download=info.value
    assert download.suggested_filename=="LeakyPigeon.iso"
    assert Path(download.path()).read_bytes()==iso
    print("Download matches disc:",sha256(iso).hexdigest())
    if url.startswith("file:"):
        desktop.locator("#controls").click()
        with desktop.expect_download() as info:
            desktop.locator("#source").click()
        assert Path(info.value.path()).read_bytes()==(root/'web/emu/source.tar.gz').read_bytes()
    desktop.close()
    if engine=="chromium":
        mobile=b.new_page(viewport={"width":390,"height":844},is_mobile=True,has_touch=True)
        watch(mobile)
        mobile.goto(url)
        ready(mobile)
        mobile.screenshot(path=out/"portrait.png")
        mobile.locator(".start").tap()
        wait(mobile,500)
        assert compare(title,canvas(mobile))>70000
        mobile.locator(".actions button").first.tap()
        wait(mobile,300)
        session=mobile.context.new_cdp_session(mobile)
        d=mobile.locator("#dpad").bounding_box()
        action=mobile.locator('.actions button').first.bounding_box()
        fingers=[{'x':d['x']+.85*d['width'],'y':d['y']+.5*d['height'],'id':1},
                 {'x':action['x']+20,'y':action['y']+18,'id':2}]
        session.send("Input.dispatchTouchEvent",{"type":"touchStart","touchPoints":fingers})
        wait(mobile,460)
        mobile.screenshot(path=out/"touch.png")
        assert mobile.locator(".actions button.pressed").count()==1
        assert mobile.locator('#dpad [data-mask="128"].pressed').count()==1
        session.send("Input.dispatchTouchEvent",{"type":"touchEnd","touchPoints":[]})
        mobile.set_viewport_size({"width":844,"height":390})
        wait(mobile,300)
        ready(mobile)
        mobile.screenshot(path=out/"landscape.png")
        assert mobile.locator("#disc-link").is_visible()
        with mobile.expect_download() as info:
            mobile.locator("#disc-link").tap()
        assert Path(info.value.path()).read_bytes()==iso
        assert mobile.locator(".pressed").count()==0
        mobile.close()
        gamepad=b.new_page()
        watch(gamepad)
        gamepad.add_init_script("""
        window.down=false;
        navigator.getGamepads=()=>[{connected:true,axes:[0,0],buttons:Array.from({length:16},(_,i)=>({pressed:i===9&&window.down}))}]
        """)
        gamepad.goto(url)
        ready(gamepad)
        gamepad.evaluate("window.down=true")
        wait(gamepad,140)
        gamepad.evaluate("window.down=false")
        wait(gamepad,360)
        assert compare(title,canvas(gamepad))>70000, "gamepad start not mapped"
        gamepad.close()
    b.close()
    assert not errors, errors
    print(f"{engine} tests passed.")

if __name__=='__main__':
    with serve() as url,sync_playwright() as pw:
        test(sys.argv[1] if len(sys.argv)>1 and sys.argv[1]!='local' else url,pw,sys.argv[2] if len(sys.argv)>2 else 'chromium')
