"""Minimal Meshy v2 client for the 'Einreissen der Brandmauer' mod.

The API key is read from the local Codex MCP config and is never printed.
Only used to create/download the mod's own 3D assets.
"""
import json
import os
import re
import time
import urllib.error
import urllib.request
from pathlib import Path

API = "https://api.meshy.ai/openapi/v2"
CONFIG = Path(os.environ.get("USERPROFILE", "C:/Users/HP")) / ".codex" / "config.toml"


def api_key():
    key = os.environ.get("MESHY_API_KEY")
    if key:
        return key.strip()
    text = CONFIG.read_text(encoding="utf-8", errors="replace")
    m = re.search(r'MESHY_API_KEY\s*=\s*"([^"]+)"', text)
    if not m:
        raise SystemExit("no MESHY_API_KEY in environment or %s" % CONFIG)
    return m.group(1).strip()


def _request(path, payload=None, method=None):
    key = api_key()
    data = json.dumps(payload).encode() if payload is not None else None
    req = urllib.request.Request(API + path, data=data, method=method or ("POST" if data else "GET"))
    req.add_header("Authorization", "Bearer " + key)
    if data:
        req.add_header("Content-Type", "application/json")
    try:
        with urllib.request.urlopen(req, timeout=120) as resp:
            return json.loads(resp.read().decode()), dict(resp.headers)
    except urllib.error.HTTPError as exc:
        body = exc.read().decode(errors="replace")
        raise SystemExit("HTTP %s on %s: %s" % (exc.code, path, body[:800]))


def balance():
    body, _ = _request("/balance")
    return body


def create(prompt, name="task", **options):
    payload = {"prompt": prompt}
    payload.update(options)
    body, _ = _request("/text-to-3d", payload)
    return body


def get(task_id):
    body, headers = _request("/tasks/" + task_id)
    return body, headers


def wait(task_id, log=None, timeout=1800):
    start = time.time()
    delay = 5
    while time.time() - start < timeout:
        body, headers = get(task_id)
        status = body.get("status")
        progress = body.get("progress")
        if log:
            log("  %s %s%% %s" % (task_id, progress, status))
        if status in ("SUCCEEDED", "FAILED", "CANCELED"):
            return body
        delay = int(headers.get("Retry-After") or 10)
        time.sleep(max(5, delay))
    raise SystemExit("timeout waiting for %s" % task_id)


def download(url, dest):
    dest = Path(dest)
    dest.parent.mkdir(parents=True, exist_ok=True)
    if not url.startswith("http"):
        url = "https://" + url
    req = urllib.request.Request(url)
    with urllib.request.urlopen(req, timeout=600) as resp:
        dest.write_bytes(resp.read())
    return dest
