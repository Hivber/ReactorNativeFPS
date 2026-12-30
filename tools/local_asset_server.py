#!/usr/bin/env python3
"""Loopback-only HTTP server with a generated SHA-256 manifest."""
from __future__ import annotations
import argparse, hashlib, json
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote, urlsplit

IMAGE_SUFFIXES = (".png", ".jpg", ".jpeg", ".webp", ".tif", ".tiff")
MODEL_SUFFIXES = IMAGE_SUFFIXES + (".glb", ".gltf", ".bin")

def is_external_asset(path: str) -> bool:
 suffix = Path(path).suffix.lower()
 if path.startswith("models/"):
  return suffix in MODEL_SUFFIXES
 return path.startswith(("environment/", "textures/")) and suffix in IMAGE_SUFFIXES

class Handler(SimpleHTTPRequestHandler):
 server_version="ReactorAssetServer/1.1"
 def __init__(self,*args,directory,**kwargs):
  self.root=Path(directory).resolve()
  super().__init__(*args,directory=str(self.root),**kwargs)
 def do_GET(self):
  request_path=unquote(urlsplit(self.path).path).lstrip("/")
  if request_path=="manifest.json":
   self.manifest(); return
  candidate=(self.root/request_path).resolve()
  try: rel=candidate.relative_to(self.root).as_posix()
  except ValueError:
   self.send_error(403,"Path outside resource root"); return
  if not rel or not is_external_asset(rel):
   self.send_error(404,"Resource namespace not allowed"); return
  super().do_GET()
 def manifest(self):
  files={}
  for path in sorted(self.root.rglob("*")):
   if not path.is_file() or path.name.endswith(".part") or path.name=="manifest.json": continue
   try: resolved=path.resolve(strict=True); rel=resolved.relative_to(self.root).as_posix()
   except (OSError,ValueError): continue
   if not is_external_asset(rel): continue
   digest=hashlib.sha256()
   with resolved.open("rb") as f:
    for block in iter(lambda:f.read(1024*1024),b""): digest.update(block)
   files[rel]={"size":resolved.stat().st_size,"sha256":digest.hexdigest()}
  body=json.dumps({"version":1,"files":files},separators=(",",":")).encode()
  self.send_response(200); self.send_header("Content-Type","application/json; charset=utf-8")
  self.send_header("Content-Length",str(len(body))); self.send_header("Cache-Control","no-store")
  self.end_headers(); self.wfile.write(body)
 def log_message(self,fmt,*args): print("%s - %s"%(self.address_string(),fmt%args))

def main():
 p=argparse.ArgumentParser()
 p.add_argument("--root",type=Path,default=Path.home()/"ReactorNativeFPS-Assets")
 p.add_argument("--port",type=int,default=8080)
 a=p.parse_args(); root=a.root.expanduser().resolve()
 if not root.is_dir(): p.error(f"resource directory not found: {root}")
 server=ThreadingHTTPServer(("127.0.0.1",a.port),lambda *x,**y:Handler(*x,directory=str(root),**y))
 print("ReactorNativeFPS local resource server")
 print(f"Root: {root}"); print(f"Listening: http://127.0.0.1:{a.port}")
 print("Loopback only. Press Ctrl+C to stop.")
 try: server.serve_forever()
 except KeyboardInterrupt: print("\nStopping...")
 finally: server.server_close()
if __name__=="__main__": main()
