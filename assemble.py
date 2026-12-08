from compression import zstd
from hashlib import sha256
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

repo = "chaotiKKK/Wiesbaden-Survivors-2"
if (os.environ["GITHUB_REPOSITORY"], os.environ["GITHUB_REF"], os.environ["GITHUB_EVENT_NAME"]) != (
    repo, "refs/heads/codex-ws2-transfer-1.1.5", "push"
):
    raise SystemExit("Unexpected workflow context")

def checked_bytes(path, expected):
    data = path.read_bytes()
    if sha256(data).hexdigest() != expected:
        raise SystemExit(f"SHA-256 mismatch: {path.name}")
    return data

def gh(*args, out=False):
    return subprocess.run(["gh", *args, "--repo", repo], check=True, text=True, capture_output=out).stdout

if gh("release", "view", "v1.1.5", "--json", "isDraft", "--jq", ".isDraft", out=True).strip() != "true":
    raise SystemExit("Release must be a draft during transport")

for record in json.loads(Path("transfer.json").read_text(encoding="utf-8")):
    with TemporaryDirectory() as working:
        base = Path(working)
        gh("release", "download", "v1.1.4", "--pattern", record["baseline"], "--dir", working)
        gh("release", "download", "v1.1.5", "--pattern", record["patch"], "--dir", working)
        basis = checked_bytes(base / record["baseline"], record["baseline_sha256"])
        delta = checked_bytes(base / record["patch"], record["patch_sha256"])
        prefix = zstd.ZstdDict(basis, is_raw=True).as_prefix
        raw = zstd.decompress(delta, zstd_dict=prefix, options={zstd.DecompressionParameter.window_log_max: 30})
        if len(raw) != record["target_bytes"] or sha256(raw).hexdigest() != record["target_sha256"]:
            raise SystemExit("Reconstructed target is incorrect")
        target = base / record["target"]
        target.write_bytes(raw)
        gh("release", "upload", "v1.1.5", str(target))
        print(f"Exact release package uploaded: {target.name}", flush=True)
