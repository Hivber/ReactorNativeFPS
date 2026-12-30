#!/usr/bin/env python3
"""Loopback-only direct asset server; resolves canonical runtime paths into Download/."""
from __future__ import annotations

import argparse
import mimetypes
import shutil
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote, urlsplit

import prepare_local_assets as asset_map

IMAGE_SUFFIXES = asset_map.IMAGE_SUFFIXES
MODEL_SUFFIXES = asset_map.MODEL_SUFFIXES


def is_external_asset(path: str) -> bool:
    if not path.startswith(("models/", "environment/", "textures/")):
        return False
    return asset_map.is_external_asset_path(path)


def safe_relative(path: str) -> bool:
    return bool(path) and not path.startswith("/") and "\\" not in path and all(
        part not in ("", ".", "..") for part in path.split("/")
    )


class Handler(BaseHTTPRequestHandler):
    server_version = "ReactorAssetServer/2.0"

    def __init__(self, *args, root: Path, download: Path, index: dict, **kwargs):
        self.root = root
        self.download = download
        self.index = index
        super().__init__(*args, **kwargs)

    def resolve_asset(self, request_path: str) -> Path | None:
        if not safe_relative(request_path) or not is_external_asset(request_path):
            return None
        direct = self.root / request_path
        if asset_map.inside(direct, self.root):
            return direct.resolve()
        try:
            source = asset_map.choose_download(request_path, self.download, self.index)
        except RuntimeError as error:
            raise ValueError(str(error)) from error
        if source is not None and asset_map.inside(source, self.download):
            return source.resolve()
        return None

    def _send_asset(self, head_only: bool = False) -> None:
        request_path = unquote(urlsplit(self.path).path).lstrip("/")
        if not request_path:
            body = b"ReactorNativeFPS local asset server is ready.\n"
            self.send_response(200)
            self.send_header("Content-Type", "text/plain; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            if not head_only:
                self.wfile.write(body)
            return
        if request_path == "manifest.json":
            self.send_error(404, "Manifest is not used by direct asset downloads")
            return
        try:
            source = self.resolve_asset(request_path)
        except ValueError as error:
            self.send_error(409, "Ambiguous Download asset: " + str(error))
            return
        if source is None or not source.is_file():
            self.send_error(404, "Runtime asset not found: " + request_path)
            return
        try:
            stat = source.stat()
            stream = None if head_only else source.open("rb")
        except OSError:
            self.send_error(404, "Runtime asset is unavailable")
            return
        self.send_response(200)
        self.send_header("Content-Type", mimetypes.guess_type(source.name)[0] or "application/octet-stream")
        self.send_header("Content-Length", str(stat.st_size))
        self.send_header("Last-Modified", self.date_time_string(stat.st_mtime))
        self.send_header("Cache-Control", "no-cache")
        self.end_headers()
        if stream is not None:
            with stream:
                shutil.copyfileobj(stream, self.wfile, length=1024 * 1024)

    def do_GET(self) -> None:
        self._send_asset(False)

    def do_HEAD(self) -> None:
        self._send_asset(True)

    def log_message(self, fmt: str, *args) -> None:
        print("%s - %s" % (self.address_string(), fmt % args))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path.home() / "ReactorNativeFPS-Assets")
    parser.add_argument("--download", type=Path, default=None,
                        help="Existing Download directory; defaults to ROOT/Download")
    parser.add_argument("--port", type=int, default=8080)
    args = parser.parse_args()
    root = args.root.expanduser().resolve()
    download = (args.download or root / "Download").expanduser().resolve()
    if not root.is_dir():
        parser.error(f"resource directory not found: {root}")
    if not download.is_dir():
        parser.error(f"Download directory not found: {download}")
    index = asset_map.index_download(download)
    if not index:
        parser.error(f"no files found in existing Download directory: {download}")
    server = ThreadingHTTPServer(
        ("127.0.0.1", args.port),
        lambda *a, **kw: Handler(*a, root=root, download=download, index=index, **kw),
    )
    print("ReactorNativeFPS direct local asset server")
    print(f"Resource root: {root}")
    print(f"Existing Download source: {download} ({sum(map(len, index.values()))} files indexed)")
    print(f"Listening: http://127.0.0.1:{args.port}")
    print("No manifest generation, copying, hashing, or asset preparation is performed.")
    print("Loopback only. Press Ctrl+C to stop.")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopping...")
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
