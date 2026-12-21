"""NEXUS 008: local HTTP relay. No MIDI or firmware operations in Python."""
import math, argparse, json, secrets, socket, threading, time, ipaddress
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
ROOT=Path(__file__).resolve().parent
BLOCKS={'FX1','FX2','AMP','CAB','DEL','MOD','REV','EQ'}
class Relay:
    def __init__(self):
        self.keys={r:secrets.token_urlsafe(24) for r in ('desktop','phone')}
        self.lock=threading.Lock(); self.state=None; self.at=0; self.pending=None; self.inflight=None; self.result='No command sent'
    def expire(self):
        if self.pending and time.monotonic()>self.pending['deadline']:
            self.pending=None; self.result='Expired before delivery; no command sent'
        if self.inflight and time.monotonic()>self.inflight['deadline']+12:
            self.inflight=None; self.result='Desktop response lost; inspect pedal'; self.state=None
    def call(self,role,path,d):
        with self.lock:
            self.expire(); now=time.monotonic()
            if role=='desktop' and path=='/api/publish':
                s=d.get('state'); self.state=None
                if s is not None:
                    if not valid_state(s): raise ValueError('Invalid snapshot')
                    self.state=s; self.at=now
                if not self.state or not self.state['armed']:
                    if self.pending: self.result='Disarmed; no command sent'
                    self.pending=None
                return {'ok':True}
            if role=='desktop' and path=='/api/take':
                c=self.pending
                if c and self.state and (c['revision']!=self.state['revision'] or c['slot']!=self.state['slot']):
                    self.pending=None; self.result='Stale snapshot; no command sent'; c=None
                if c and not self.inflight and self.state and self.state['armed'] and now-self.at<5:
                    self.pending=None; self.inflight=c; return {'command':{k:v for k,v in c.items() if k!='deadline'}}
                return {'command':None}
            if role=='desktop' and path=='/api/result':
                if not self.inflight or d.get('id')!=self.inflight['id']: raise ValueError('Unknown command')
                self.inflight=None; self.state=None; self.result=str(d.get('result','Unknown'))[:160]; return {'ok':True}
            if role=='phone' and path=='/api/state':
                return {'state':self.state if now-self.at<5 else None,'busy':bool(self.pending or self.inflight),'result':self.result}
            if role=='phone' and path=='/api/command':
                if self.pending or self.inflight: raise ValueError('Command already pending')
                s=self.state
                if not s or not s['armed'] or now-self.at>=5 or d.get('revision')!=s['revision']: raise ValueError('Stale or disarmed; refresh')
                act=validate_action(d.get('action'),s)
                self.pending={'id':secrets.token_hex(8),'revision':s['revision'],'slot':s['slot'],'action':act,'deadline':now+4}; self.result='Queued; not yet verified'; return {'ok':True}
            raise ValueError('Not permitted')
def finite(v): return type(v) in (int,float) and math.isfinite(v)
def valid_state(s):
    if not (isinstance(s,dict) and type(s.get('armed')) is bool and type(s.get('slot')) is int and 0<=s['slot']<64 and isinstance(s.get('revision'),str) and 1<=len(s['revision'])<=100 and isinstance(s.get('chain'),list) and len(s['chain'])==8 and set(s['chain'])==BLOCKS and isinstance(s.get('blocks'),dict) and set(s['blocks'])==BLOCKS and all(type(v) is bool for v in s['blocks'].values())): return False
    details=s.get('details')
    if not isinstance(details,dict) or set(details)!=BLOCKS: return False
    for b in details.values():
        if not isinstance(b,dict) or type(b.get('variant')) is not int or not isinstance(b.get('title'),str) or not isinstance(b.get('params'),list) or len(b['params'])>16: return False
        for q in b['params']:
            if not isinstance(q,dict) or not isinstance(q.get('label'),str) or not isinstance(q.get('display'),str) or type(q.get('editable')) is not bool or not finite(q.get('t')) or not 0<=q['t']<=1: return False
    return True

def validate_action(a,s):
    if not isinstance(a,dict): raise ValueError('Invalid action')
    k=a.get('kind'); n=a.get('name')
    if k=='recall' and type(a.get('slot')) is int and 0<=a['slot']<64 and set(a)=={'kind','slot'}: return a
    if not isinstance(n,str) or n not in BLOCKS: raise ValueError('Invalid block')
    if k=='toggle' and type(a.get('on')) is bool and set(a)=={'kind','name','on'}: return a
    if k=='chain' and type(a.get('delta')) is int and a['delta'] in (-1,1) and 0<=s['chain'].index(n)+a['delta']<8 and set(a)=={'kind','name','delta'}: return a
    if k=='param' and set(a)=={'kind','name','index','t','variant','count'}:
        b=s['details'][n]; i=a['index']; t=a['t']
        if type(i) is int and 0<=i<len(b['params']) and b['params'][i]['editable'] and type(a['variant']) is int and a['variant']==b['variant'] and type(a['count']) is int and a['count']==len(b['params']) and finite(t) and 0<=t<=1: return a
    raise ValueError('Invalid action')
class Server(ThreadingHTTPServer):
    daemon_threads=True
class Handler(BaseHTTPRequestHandler):
    timeout=5
    def handle(self):
        try:
            super().handle()
        except (ConnectionAbortedError,ConnectionResetError,BrokenPipeError):
            pass  # Client closed its tab during polling. Never retry a command.

    def log_message(self,*a): pass # tokens are never logged
    def send(self,status,data,ctype):
        self.send_response(status); self.send_header('Content-Type',ctype); self.send_header('Cache-Control','no-store'); self.send_header('X-Content-Type-Options','nosniff'); self.send_header('Referrer-Policy','no-referrer'); self.send_header('Content-Length',str(len(data))); self.end_headers(); self.wfile.write(data)
    def out(self,status,d): self.send(status,json.dumps(d).encode(),'application/json')
    def do_GET(self):
        if self.path=='/': f='phone.html'
        elif self.path=='/desktop' and self.client_address[0]=='127.0.0.1': f='desktop.html'
        else: return self.out(404,{'error':'Not found'})
        self.send(200,(ROOT/f).read_bytes(),'text/html; charset=utf-8')
    def do_POST(self):
        auth=self.headers.get('Authorization',''); role=next((r for r,k in self.server.relay.keys.items() if secrets.compare_digest(auth,'Bearer '+k)),None)
        if role is None or (role=='desktop' and self.client_address[0]!='127.0.0.1'): return self.out(403,{'error':'Not authorised'})
        try:
            n=int(self.headers.get('Content-Length','0'))
            if not 0<n<=(32768 if role=='desktop' and self.path=='/api/publish' else 8192) or self.headers.get('Content-Type')!='application/json': raise ValueError('Invalid request')
            d=json.loads(self.rfile.read(n));
            if not isinstance(d,dict): raise ValueError('Invalid JSON')
            self.out(200,self.server.relay.call(role,self.path,d))
        except (ValueError,TypeError,KeyError): self.out(400,{'error':'Invalid, expired or disarmed request'})
def local_ip():
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as s:
        s.connect(('192.0.2.1',9)); return s.getsockname()[0]
def main():
    p=argparse.ArgumentParser(); p.add_argument('--ip',default=None,help='Desktop private LAN IPv4 address'); p.add_argument('--port',type=int,default=8765); a=p.parse_args()
    ip=a.ip or local_ip(); addr=ipaddress.ip_address(ip)
    if addr.version!=4 or not any(addr in ipaddress.ip_network(n) for n in ['10.0.0.0/8','172.16.0.0/12','192.168.0.0/16']): p.error('Use a private LAN IPv4 address, not a public interface')
    relay=Relay(); servers=[]
    try:
        for host in ('127.0.0.1',ip):
            server=Server((host,a.port),Handler); server.relay=relay; servers.append(server); threading.Thread(target=server.serve_forever,daemon=True).start()
        print('ABYSS / NEXUS 008 REMOTE\nTrusted home network only. HTTP is not encrypted. Do not port-forward.\n',flush=True)
        print(f'DESKTOP (Chrome): http://127.0.0.1:{a.port}/desktop#{relay.keys["desktop"]}\nPHONE (Safari): http://{ip}:{a.port}/#{relay.keys["phone"]}\n\nKeep this window open. Ctrl+C stops the relay and invalidates both links.',flush=True)
        while True: time.sleep(1)
    except KeyboardInterrupt: pass
    finally:
        for server in servers: server.shutdown(); server.server_close()
if __name__=='__main__': main()
