"""Replay a native PCSX campaign through WASM and compare the actual frames."""
from base64 import b64decode
from io import BytesIO
import json
import os
from pathlib import Path
from time import perf_counter

from PIL import Image, ImageChops, ImageStat
from playwright.sync_api import sync_playwright

from server import serve


def replay(url, script, out):
    with sync_playwright() as pw:
        chrome = os.environ.get('CHROME', '/opt/google/chrome/chrome')
        browser = pw.chromium.launch(executable_path=chrome if Path(chrome).exists() else None)
        page = browser.new_page()
        page.route('**/player.mjs*', lambda r: r.fulfill(
            status=200, content_type='application/javascript', body=''))
        page.goto(url)
        started = perf_counter()
        frames = page.evaluate("""async ({inputs, at}) => {
          const create = (await import('./emu/psx.mjs')).default;
          const m = await create({printErr: () => {}});
          const data = await (await fetch(document.getElementById('download').href)).arrayBuffer();
          m.FS.writeFile('/disc.iso',new Uint8Array(data));
          if (!m.ccall('boot','number',['string'],['/disc.iso'])) throw Error("Could not boot");
          const canvas = document.querySelector('canvas');
          const ctx = canvas.getContext('2d');
          const pix = new Uint8ClampedArray(m.HEAPU8.buffer,m._frame_pixels(),320*240*4);
          const fb = new ImageData(pix,320,240);
          const check = {};
          for(const [name, n] of Object.entries(at)) (check[n]??=[]).push(name);
          const frames = {};
          let index=0;
          for (const [pad, count] of inputs) {
            for (let i=0; i<count; i++) {
              m._frame(pad);
              const names=check[++index];
              if (!names) continue;
              if (m._frame_width()!==320 || m._frame_height()!==240) throw Error("Unexpected mode");
              ctx.putImageData(fb,0,0);
              const png = canvas.toDataURL().split(',')[1];
              for (const name of names) frames[name] = png;
              if (index===at.endless) return frames;
            }
          }
          return frames;
        }""",script)
        browser.close()
        print(f'Replayed {script["at"]["endless"]} frames in {perf_counter()-started:.2f}s')
    errors = {}
    for name, data in frames.items():
        got = Image.open(BytesIO(b64decode(data))).convert('RGB')
        expected = Image.open('build/campaign/'+name+'.png').resize((320,240), Image.Resampling.NEAREST)
        diff = max(ImageStat.Stat(ImageChops.difference(got,expected)).mean)
        errors[name] = round(diff,3)
        got.save(out/(name+'.png'))
    print('Mean differences in pixel values',errors)
    expected = {name for name,n in script['at'].items() if n<=script['at']['endless']}
    assert set(errors)==expected, expected-set(errors)
    assert {'title','intro','pause','delivery','splat1','paper1','paper2','boss','umbrella','paper3','endless'}<=expected
    for name in expected:
        assert errors[name] < 8, (name, errors[name])


if __name__ == '__main__':
    out = Path('build/wasm')
    out.mkdir(exist_ok=True)
    with serve() as url:
        replay(url, json.loads(Path('build/campaign/run.json').read_text()), out)
