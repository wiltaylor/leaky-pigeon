"""Optional Linux compatibility check. Uses Xvfb and an isolated DuckStation profile."""
from pathlib import Path
from time import monotonic, sleep
import os, shutil, subprocess, sys

from PIL import Image, ImageChops, ImageStat
from Xlib import X, display, XK
from Xlib.ext import xtest

app=Path(os.environ.get('DUCKSTATION','.tools/duck/squashfs-root/AppRun')).resolve()
bios=Path(os.environ.get('OPENBIOS','.tools/redux/squashfs-root/usr/share/pcsx-redux/resources/openbios.bin'))
xvfb=shutil.which('Xvfb') or '.tools/headless/usr/bin/Xvfb'
disc=Path(sys.argv[1] if len(sys.argv)>1 else 'release/LeakyPigeon.iso').resolve()
assert app.exists() and bios.exists() and disc.exists(), 'Set DUCKSTATION and OPENBIOS to the emulator and ROM paths'
root=Path('build/duckstation').resolve()
cfg=root/'config'/'duckstation'
for folder in (cfg/'bios',root/'home',root/'run'):
    folder.mkdir(parents=True,exist_ok=True,mode=0o700)
shutil.copyfile(bios,cfg/'bios/openbios.bin')
(cfg/'settings.ini').write_text("""[Main]
SettingsVersion = 3
SetupWizardIncomplete = false
PauseOnFocusLoss = false
InhibitScreensaver = false
ConfirmPowerOff = false
SaveStateOnExit = false
EmulationSpeed = 3

[AutoUpdater]
CheckAtStartup = false

[BIOS]
PathNTSCU = openbios.bin
PathNTSCJ = openbios.bin
PathPAL = openbios.bin

[GPU]
Renderer = OpenGL

[Audio]
Backend = Null

[Pad1]
Type = DigitalController
Start = Keyboard/Enter
Cross = Keyboard/K
Circle = Keyboard/L

[Logging]
LogLevel = Verbose
LogToConsole = true
""")

env={**os.environ,'HOME':str(root/'home'),'XDG_CONFIG_HOME':str(root/'config'),
     'XDG_DATA_HOME':str(root/'home/.local/share'),'XDG_RUNTIME_DIR':str(root/'run'),
     'XDG_CACHE_HOME':str(root/'home/.cache'),'QT_QPA_PLATFORM':'xcb',
     'LIBGL_ALWAYS_SOFTWARE':'1','SDL_AUDIODRIVER':'dummy'}
for k in ['WAYLAND_DISPLAY','XAUTHORITY','DBUS_SESSION_BUS_ADDRESS','SESSION_MANAGER']:
    env.pop(k,None)

def verify(d, process):
    until=monotonic()+45
    while 'Game started at entry point' not in (root/'log.txt').read_text(errors='replace'):
        assert process.poll() is None and monotonic()<until, 'Check build/duckstation/log.txt'
        sleep(.2)
    sleep(1.1)
    window=next(w for w in d.screen().root.query_tree().children
                if w.get_attributes().map_state==X.IsViewable and w.get_geometry().width>480)
    window.set_input_focus(X.RevertToParent,X.CurrentTime)
    d.sync()
    def capture(name):
        area=window.get_geometry()
        region=window.get_image(0,0,area.width,area.height,X.ZPixmap,0xffffffff)
        im=Image.frombytes('RGB',(area.width,area.height),region.data,'raw','BGRX')
        im.save(root/(name+'.png'))
        return im
    def send(name,pressed):
        xtest.fake_input(d,X.KeyPress if pressed else X.KeyRelease,
                         d.keysym_to_keycode(XK.string_to_keysym(name)))
        d.sync()
    def start():
        send('Return',True)
        sleep(.12)
        send('Return',False)
    title=capture('title')
    start()
    sleep(1.2)
    street=capture('street')
    send('k',True)
    send('l',True)
    sleep(2.2)
    game=capture('game')
    send('k',False)
    send('l',False)
    start()
    sleep(.4)
    pause=capture('pause')
    assert len(title.getcolors(1000000))>500
    for first,second in ((title,street),(street,game),(game,pause)):
        assert max(ImageStat.Stat(ImageChops.difference(first,second)).mean)>9
    print(f'DuckStation loaded {disc.name} and responded to the virtual pad. Captures in {root}.')

with (root/'xvfb.log').open('w') as server_log:
    x=subprocess.Popen([xvfb,'-displayfd','1','-screen','0','1024x768x24','-nolisten','tcp','-noreset'],
                       env=env,stdout=subprocess.PIPE,stderr=server_log)
    try:
        number=x.stdout.readline().decode().strip()
        assert number.isdigit(), 'Private Xvfb session did not start'
        env['DISPLAY']=':'+number
        d=display.Display(env['DISPLAY'])
        with (root/'log.txt').open('w') as log:
            p=subprocess.Popen([app,'-nogui','-batch','-earlyconsole','-slowboot',disc],
                               env=env,cwd=root,stdout=log,stderr=log)
            try:
                verify(d,p)
            finally:
                p.terminate()
                try: p.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    p.kill()
                    p.wait()
                d.close()
    finally:
        x.terminate()
        x.wait()
