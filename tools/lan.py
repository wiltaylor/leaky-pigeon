"""Serve only the game directory and accept clients on the named local subnet."""
import argparse
import functools
import errno
import json
import subprocess
import sys
import webbrowser
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from ipaddress import ip_address, ip_interface
from pathlib import Path
from threading import Thread

class GameFiles(SimpleHTTPRequestHandler):
    extensions_map = {**SimpleHTTPRequestHandler.extensions_map,
                      '.mjs': 'text/javascript', '.wasm': 'application/wasm',
                      '.iso': 'application/octet-stream', '.woff2': 'font/woff2'}
    def list_directory(self, path):
        self.send_error(404)
    def end_headers(self):
        self.send_header("X-Content-Type-Options","nosniff")
        self.send_header("Cache-Control","no-cache")
        super().end_headers()

class LocalServer(ThreadingHTTPServer):
    request_queue_size=32
    def verify_request(self, request, peer):
        return ip_address(peer[0]) in self.subnet

def launch(url):
    try:
        webbrowser.open(url)
    except webbrowser.Error:
        print('Open the address above in a browser.',file=sys.stderr)

def primary_lan():
    """Read Linux routing information without contacting a remote host."""
    desc=json.loads(subprocess.check_output(['ip','-j','-4','route','show','default']))
    link=min(desc,key=lambda item:item.get('metric',0))
    info=json.loads(subprocess.check_output(['ip','-j','-4','addr','show','dev',link['dev']]))
    addresses=[addr for addr in info[0]['addr_info'] if addr['scope']=='global']
    match=next((a for a in addresses if a['local']==link.get('prefsrc')),addresses[0])
    return ip_interface(f"{match['local']}/{match['prefixlen']}")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('address',nargs='?',default='127.0.0.1/32',help='Host IPv4 address with subnet prefix, or auto')
    parser.add_argument('--port',type=int,default=8765)
    parser.add_argument('--open',action='store_true',help='Launch the default browser')
    args=parser.parse_args()
    try:
        addr=primary_lan() if args.address=='auto' else ip_interface(args.address)
    except (ValueError,IndexError,KeyError,OSError,subprocess.CalledProcessError):
        parser.error('Pass your LAN address and prefix, for example just lan 192.168.1.10/24')
    if addr.version!=4 or not addr.network.is_private:
        parser.error('Please specify a private IPv4 subnet')
    root=Path(__file__).resolve().parent.parent/'web'
    if not (root/'LeakyPigeon.iso').exists():
        sys.exit('Missing web/LeakyPigeon.iso. Run just build to rebuild it.')
    handler=functools.partial(GameFiles,directory=str(root))
    host=str(addr.ip)
    try:
        service=LocalServer((host,args.port),handler)
    except OSError as exc:
        if exc.errno!=errno.EADDRINUSE: raise
        if not addr.ip.is_loopback:
            sys.exit(f'{host}:{args.port} is already in use. Pass another port to just lan.')
        service=LocalServer((host,0),handler)
    with service as server:
        server.subnet=addr.network
        url=f'http://{host}:{server.server_port}/'
        print(f'Leaky Pigeon  {url}   Press Ctrl+C to stop.',flush=True)
        if args.open:
            # Some browser commands stay attached until their window closes.
            # Accept requests immediately even when the launcher blocks.
            Thread(target=launch,args=(url,),daemon=True).start()
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass

if __name__=='__main__':
    main()
