from contextlib import contextmanager
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from threading import Thread

class Quiet(SimpleHTTPRequestHandler):
    def log_message(self,*args):
        pass

@contextmanager
def serve(root="web"):
    handler=partial(Quiet,directory=root)
    with ThreadingHTTPServer(("127.0.0.1",0),handler) as httpd:
        thread=Thread(target=httpd.serve_forever,daemon=True)
        thread.start()
        try: yield "http://127.0.0.1:%d/"%httpd.server_port
        finally:
            httpd.shutdown()
            thread.join()
