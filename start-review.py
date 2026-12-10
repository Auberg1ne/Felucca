#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Local-only launcher for silent offline editor review. Python standard library."""
import argparse,functools,webbrowser
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--port',type=int,default=8765);p.add_argument('--no-browser',action='store_true');p.add_argument('--review',action='store_true',help='open separate visual review index');a=p.parse_args()
s=ThreadingHTTPServer(('127.0.0.1',a.port),functools.partial(SimpleHTTPRequestHandler,directory=str(Path(__file__).resolve().parent/'site')))
u=f'http://127.0.0.1:{s.server_port}/'+('review.html' if a.review else 'editor.html?mock=1')
print('OFFLINE / SILENT — COFFEE GRAINS LABORATORY: '+u,flush=True)
print(f'Visual index: http://127.0.0.1:{s.server_port}/review.html',flush=True)
print('Press Load offline editor to load the offline mock. No simulator or audio is bundled. Ctrl+C stops the server.',flush=True)
if not a.no_browser:webbrowser.open(u)
try:s.serve_forever()
except KeyboardInterrupt:pass
finally:s.server_close()
