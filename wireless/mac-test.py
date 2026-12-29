#!/usr/bin/env python3
"""Temporary fixed-response server for a user-selected Volvo hotspot address."""
import argparse
import ipaddress
import time
from http.server import HTTPServer, BaseHTTPRequestHandler

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('ip', help='Your Mac address on the Volvo hotspot (192.168.55.2–14)')
a = p.parse_args()
try:
    ip = ipaddress.IPv4Address(a.ip)
except ValueError:
    p.error('Specify the actual Mac IPv4 address.')
if not (ipaddress.IPv4Address('192.168.55.2') <= ip <= ipaddress.IPv4Address('192.168.55.14')):
    p.error('Only an address on the known Volvo hotspot subnet is allowed.')

class Handler(BaseHTTPRequestHandler):
    def setup(self):
        super().setup()
        self.connection.settimeout(3)
    def log_message(self, fmt, *args):
        pass
    def do_GET(self):
        if self.path not in ('/', '/sensus-test'):
            self.send_error(404)
            return
        payload = b'SENSUS MAC OK\n'
        self.send_response(200)
        self.send_header('Content-Type', 'text/plain')
        self.send_header('Content-Length', str(len(payload)))
        self.send_header('Cache-Control', 'no-store')
        self.end_headers()
        self.wfile.write(payload)
        print('Received test request and replied.', flush=True)

with HTTPServer((str(ip), 18765), Handler) as server:
    server.timeout = 0.5
    print(f'Ready: http://{ip}:18765/ — auto stops after 180s. Ctrl+C to stop.', flush=True)
    until = time.monotonic() + 180
    try:
        while time.monotonic() < until:
            server.handle_request()
    except KeyboardInterrupt:
        pass
