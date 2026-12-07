from compression import zstd
from hashlib import sha256
import importlib.util
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

folder = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location('release_transfer', folder / 'release-transfer.py')
transfer = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = transfer
spec.loader.exec_module(transfer)
if (os.getenv('GITHUB_ACTIONS'), os.getenv('GITHUB_REPOSITORY'), os.getenv('GITHUB_REF'), os.getenv('GITHUB_EVENT_NAME')) != ('true', transfer.REPO, f'refs/heads/{transfer.BRANCH}', 'push'):
    raise SystemExit('Unexpected workflow context')
initial = transfer.Asset('windows', 'WiesbadenSurvivors2-1.0.0-Brandmauer.zip', 346707783,
                        '5b9aba9532175020e6bd617e967dfd34a1ac20dd8fd9464fc040f40995a50a1b')
target = transfer.Asset('windows-final', 'WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip', 346710753,
                        '14ad3f404dc03a7a08960e7bd0656f348a5cde48d26c53d6f353dc797292e717')
github = transfer.GitHub()
github.draft()
remote = github.assets()
if not transfer.completed_asset(remote, target):
    with TemporaryDirectory(dir=os.environ['RUNNER_TEMP']) as scratch:
        scratch = Path(scratch)
        delta = transfer.reconstruct(github, remote, transfer.ASSETS[0], scratch)
        base = scratch / 'baseline.zip'
        github.request('GET', f'{transfer.API}/releases/assets/845821284', {200}, destination=base)
        baseline = base.read_bytes()
        if len(baseline) != 321644842 or sha256(baseline).hexdigest() != '8c27111a450ab9157c2232255997a8f4450dfbe4bf8f26e2c442f63cb5c65b5e':
            raise SystemExit('Baseline checksum mismatch')
        prefix = zstd.ZstdDict(baseline, is_raw=True).as_prefix
        restored = zstd.decompress(delta.read_bytes(), zstd_dict=prefix, options={zstd.DecompressionParameter.window_log_max: 30})
        if len(restored) != initial.length or sha256(restored).hexdigest() != initial.digest:
            raise SystemExit('Reconstructed Windows checksum mismatch')
        del baseline, prefix
        final_delta = transfer.reconstruct(github, remote, transfer.ASSETS[1], scratch)
        prefix = zstd.ZstdDict(restored, is_raw=True).as_prefix
        final = zstd.decompress(final_delta.read_bytes(), zstd_dict=prefix, options={zstd.DecompressionParameter.window_log_max: 30})
        if len(final) != target.length or sha256(final).hexdigest() != target.digest:
            raise SystemExit('Final Windows checksum mismatch')
        output = scratch / target.name
        output.write_bytes(final)
        del restored, final, prefix
        transfer.upload_verified_file(github, output, target.name, target.length, target.digest, remote.get(target.name))
if not transfer.completed_asset(github.assets(), target):
    raise SystemExit('Original Windows package missing after upload')
transfer.verify_or_create_tag(github)
github.draft()
print('Original Windows ZIP verified in the draft. SHA-256 matches the tested local package.')
