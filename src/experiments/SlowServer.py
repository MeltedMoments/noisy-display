# SlowServer.py

from http.server import BaseHTTPRequestHandler, HTTPServer
import time


class SlowHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        time.sleep(20)

        self.send_response(200)
        self.end_headers()
        self.wfile.write(b'{"test": true}')


HTTPServer(("0.0.0.0", 8085), SlowHandler).serve_forever()