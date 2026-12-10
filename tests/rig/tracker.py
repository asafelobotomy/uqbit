# A tiny HTTP BitTorrent tracker on 127.0.0.1:6969 (compact peers), for the rig.
import http.server, urllib.parse, socket, struct, time
peers = {}
def be(x):
    if isinstance(x,int): return b'i%de'%x
    if isinstance(x,str): x=x.encode()
    if isinstance(x,bytes): return b'%d:'%len(x)+x
    if isinstance(x,dict): return b'd'+b''.join(be(k)+be(x[k]) for k in sorted(x))+b'e'
class H(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        q = urllib.parse.parse_qs(urllib.parse.urlparse(self.path).query, keep_blank_values=True, encoding='latin-1')
        ih = q.get('info_hash', [''])[0].encode('latin-1')
        port = int(q.get('port', ['0'])[0])
        swarm = peers.setdefault(ih, {})
        if q.get('event', [''])[0] != 'stopped': swarm[port] = time.time()
        others = b''.join(socket.inet_aton('127.0.0.1') + struct.pack('>H', p) for p in swarm if p != port)
        body = be({'interval': 30, 'complete': 1, 'incomplete': len(swarm) - 1, 'peers': others})
        self.send_response(200); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
    def log_message(self, *a): pass
http.server.ThreadingHTTPServer(('127.0.0.1', 6969), H).serve_forever()
