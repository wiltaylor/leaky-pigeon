"""Pack the identical ISO, PCSX core and player as a double-clickable HTML file."""
import base64
import re
from pathlib import Path
from archive import pack

web = Path("web")
out = Path("release")
out.mkdir(exist_ok=True)
def read(name):
    return (web/name).read_text()
def b64(name):
    return base64.b64encode((web/name).read_bytes()).decode("ascii")
def url(name, mime):
    return f"data:{mime};base64,{b64(name)}"

css = read("player.css")
for f in ["fonts/Barlow.woff2","fonts/BarlowCondensed.woff2"]:
    css = css.replace(f"url({f})",f"url({url(f, 'font/woff2')})")
css = css.replace("url(symbols.svg)",f"url({url('symbols.svg','image/svg+xml')})")
html = read("index.html").replace('pigeon.png',url("pigeon.png","image/png"))
html = html.replace('<link rel="stylesheet" href="player.css?v=2">',f"<style>{css}</style>")
html = html.replace('href="emu/COPYING.txt" target="_blank" rel="noopener"',
                    'href="'+url("emu/COPYING.txt","text/plain")+'" download="COPYING.txt"')
html = html.replace('href="emu/source.tar.gz" download', 'id="source" href="#" download="source.tar.gz"')
html = html.replace("</head>",f'<!--\n{read("fonts/OFL.txt")}\n-->\n</head>')
code = """
function decode(id) {
  const node = document.getElementById(id);
  const data = Uint8Array.from(atob(node.textContent),c=>c.charCodeAt(0));
  node.remove();
  return data;
}
window.embedded = { disc:decode("iso-bytes"), wasm:decode("wasm-bytes") };
const source = document.getElementById("source");
source.onclick = () => {
  source.href=URL.createObjectURL(new Blob([decode("source-bytes")],{type:"application/gzip"}));
  source.onclick=null;
};
"""
code += read("emu/psx.mjs").replace("export default createPSX;","")
code += re.sub(r'^import .+?;','',read("console.mjs"),flags=re.M).replace("export class Console","class Console")
code += re.sub(r'^import .+?;','',read("player.mjs"),flags=re.M)
assert "</script" not in code.lower()
bundles = [("iso","LeakyPigeon.iso"),("wasm","emu/psx.wasm"),("source","emu/source.tar.gz")]
embedded="".join(f'<script id="{key}-bytes" type="application/octet-stream">{b64(file)}</script>\n' for key,file in bundles)
html = html.replace('<script type="module" src="player.mjs?v=2"></script>',
                    embedded+f'<script type="module">{code}</script>')
assert "iso-bytes" in html and "player.css?" not in html and "player.mjs?" not in html
(out/"LeakyPigeon.html").write_text(html)
pack(out/"LeakyPigeon-web.zip",[(f.relative_to(web),f) for f in web.rglob("*") if f.is_file()])
