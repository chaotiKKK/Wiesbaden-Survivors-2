"""Transfer the two preverified Beta1 packages through the existing GitHub draft."""

import argparse
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
from time import sleep
from urllib.parse import urlencode


REPO = 'chaotiKKK/Wiesbaden-Survivors-2'
RELEASE_ID = 472570182
TAG = 'v1.0.0-Brandmauer'
COMMIT = '76793fadd60450d7eadd4c5beda27f74eb86792b'
BRANCH = f'codex-mod-transfer-{RELEASE_ID}'
PART_BYTES = 16 * 1024 * 1024
API = f'https://api.github.com/repos/{REPO}'
UPLOAD = f'https://uploads.github.com/repos/{REPO}/releases/{RELEASE_ID}/assets'
LOCAL_DIST = Path('C:/Users/HP/.config/freebuff-desktop/local-projects/'
                  '8bca0768-4b09-46b6-a759-12c2f59f0cf8/Dist')


class TransferError(RuntimeError):
    pass


@dataclass(frozen=True)
class Asset:
    platform: str
    name: str
    length: int
    digest: str


@dataclass(frozen=True)
class Part:
    name: str
    offset: int
    length: int
    digest: str = ''


ASSETS = (
    Asset('windows-delta', 'windows.zst', 137152842,
          '0e1a8b2ce622b89a5936b007b8180a0586ba1fd6ec3145a329c54b3188d1d6c9'),
    Asset('windows-final', 'windows-final.zst', 36302971,
          'db9c904a7a6e7c5c0d2ae2a32215ec9e5bd17586ea40321a6ab13a9670df9cdb'),
    Asset('android-delta', 'android-strong.zst', 100250444,
          'd130b85c0a90d3e81c07039f53a65bbe8d38348f75ee393fc98f6f13b6156b82'),
)


def part_layout(asset):
    chunk_bytes = 8 * 1024 * 1024 if asset.platform == 'android-delta' else PART_BYTES
    for index, offset in enumerate(range(0, asset.length, chunk_bytes), 1):
        name = f'tmp-beta1-{RELEASE_ID}-{asset.platform}-{index:03d}.part'
        yield Part(name, offset, min(chunk_bytes, asset.length - offset))


def plan_parts(asset, path):
    if path.stat().st_size != asset.length:
        raise TransferError(f'Unexpected package size: {asset.name}')
    digest = sha256()
    parts = []
    with path.open('rb') as source:
        for part in part_layout(asset):
            data = source.read(part.length)
            digest.update(data)
            parts.append(Part(part.name, part.offset, part.length, sha256(data).hexdigest()))
    if digest.hexdigest() != asset.digest:
        raise TransferError(f'Unexpected package SHA-256: {asset.name}')
    return parts


def asset_matches(item, name, length, digest):
    return (item is not None and item.get('name') == name and item.get('state') == 'uploaded'
            and item.get('size') == length and str(item.get('digest')).lower() == f'sha256:{digest}')


def asset_is_starter(item, name, length):
    # GitHub sometimes retains the declared Content-Length after a failed upload.
    return (item is not None and item.get('name') == name and item.get('state') == 'starter'
            and 'digest' in item and item['digest'] is None and item.get('size') in (0, length)
            and type(item.get('id')) is int and item['id'] > 0)


def check_release(release):
    if ((release.get('id'), release.get('tag_name'), release.get('target_commitish'))
            != (RELEASE_ID, TAG, 'master') or release.get('draft') is not True
            or release.get('prerelease') is not True):
        raise TransferError('The pinned GitHub prerelease draft or its target changed.')


class GitHub:
    def __init__(self):
        self.curl = shutil.which('curl.exe') or shutil.which('curl')
        if self.curl is None:
            raise TransferError('curl executable not found.')
        token = os.environ.get('GH_TOKEN', '').strip() if os.environ.get('GITHUB_ACTIONS') == 'true' else None
        if not token:
            result = subprocess.run(['gh', 'auth', 'token', '--hostname', 'github.com'],
                                    capture_output=True, check=False, text=True)
            if result.returncode:
                raise TransferError('No existing GitHub CLI credential is available.')
            token = result.stdout.strip()
        # GitHub installation tokens can contain punctuation. The curl config
        # only requires that the credential cannot escape its quoted header.
        if not token or any(not 33 <= ord(character) <= 126 or character in '\\"' for character in token):
            raise TransferError('The GitHub credential format was unexpected.')
        self.auth = f'header = "Authorization: Bearer {token}"\n'.encode('ascii')

    def request(self, method, url, expected, *, upload=None, destination=None, data=None, rate=None):
        # curl reads Authorization from stdin. It is absent from process arguments and files.
        args = [self.curl, '--disable', '--config', '-', '--silent', '--show-error',
                '--location', '--max-redirs', '4', '--connect-timeout', '20', '--max-time', '360',
                '--request', method, '--write-out', '\n%{http_code}',
                '--header', 'X-GitHub-Api-Version: 2022-11-28',
                '--header', 'Accept: ' + ('application/octet-stream' if destination else 'application/vnd.github+json')]
        if destination is not None:
            args += ['--output', str(destination)]
        if upload is not None:
            args += ['--header', 'Content-Type: application/octet-stream', '--data-binary', f'@{upload}']
        if data is not None:
            args += ['--header', 'Content-Type: application/json', '--data-binary', json.dumps(data)]
        if rate:
            args += ['--limit-rate', f'{rate}K']
        result = subprocess.run([*args, url], input=self.auth, capture_output=True, check=False)
        body, _, status_text = result.stdout.rpartition(b'\n')
        if result.returncode or not status_text.isdigit():
            raise TransferError(f'GitHub transfer interrupted (curl exit {result.returncode}).')
        status = int(status_text)
        if status not in expected:
            raise TransferError(f'GitHub returned HTTP {status} for {method}.')
        return status, json.loads(body) if body and destination is None else None

    def draft(self):
        _, release = self.request('GET', f'{API}/releases/{RELEASE_ID}', {200})
        check_release(release)

    def assets(self):
        _, assets = self.request('GET', f'{API}/releases/{RELEASE_ID}/assets?per_page=100', {200})
        if len(assets) >= 100:
            raise TransferError('Unexpected number of files on the release draft.')
        return {asset['name']: asset for asset in assets}

    def upload(self, name, path, rate=None):
        _, item = self.request('POST', f'{UPLOAD}?{urlencode({"name": name})}', {201}, upload=path, rate=rate)
        return item


def completed_asset(remote, asset):
    item = remote.get(asset.name)
    if item is None or asset_is_starter(item, asset.name, asset.length):
        return False
    if not asset_matches(item, asset.name, asset.length, asset.digest):
        raise TransferError(f'Existing package does not match verification: {asset.name}')
    return True


def clear_starter(github, starter, name, length):
    if not asset_is_starter(starter, name, length):
        raise TransferError(f'Existing asset does not match verification: {name}')
    github.draft()
    current = github.assets().get(name)
    if not asset_is_starter(current, name, length) or current['id'] != starter['id']:
        return current
    github.request('DELETE', f'{API}/releases/assets/{starter["id"]}', {204, 404})
    return github.assets().get(name)


def upload_verified_file(github, path, name, length, digest, existing, rate=None):
    for attempt in range(4):
        if attempt:
            sleep(2 ** attempt)
            existing = github.assets().get(name)
        if asset_matches(existing, name, length, digest):
            print(f'Reused {name}', flush=True)
            return
        if existing is not None:
            existing = clear_starter(github, existing, name, length)
            if asset_matches(existing, name, length, digest):
                print(f'Reused {name}', flush=True)
                return
            if existing is not None:
                raise TransferError(f'Existing asset changed while clearing the failed upload: {name}')
        try:
            github.draft()
            item = github.upload(name, path, rate=rate)
            if not asset_matches(item, name, length, digest):
                raise TransferError(f'GitHub returned unexpected verification data: {name}')
            print(f'Uploaded and verified {name}', flush=True)
            return
        except TransferError as error:
            print(f'{name}: {error}', flush=True)
            if attempt == 3:
                raise


def send_part(github, source, part, folder, rate, existing):
    if asset_matches(existing, part.name, part.length, part.digest):
        print(f'Reused {part.name}', flush=True)
        return
    with source.open('rb') as package:
        package.seek(part.offset)
        data = package.read(part.length)
    if len(data) != part.length or sha256(data).hexdigest() != part.digest:
        raise TransferError(f'Package changed while reading {part.name}.')
    path = folder / part.name
    path.write_bytes(data)
    try:
        upload_verified_file(github, path, part.name, part.length, part.digest, existing, rate)
    finally:
        path.unlink()


def upload_chunks(github, plans, workers, total_rate):
    github.draft()
    remote = github.assets()
    jobs = [(source, part) for asset, source, parts in plans if not completed_asset(remote, asset)
            for part in parts]
    with TemporaryDirectory(prefix='parts-', dir=Path(__file__).resolve().parent) as scratch:
        with ThreadPoolExecutor(max_workers=workers) as pool:
            futures = [pool.submit(send_part, github, source, part, Path(scratch),
                                   total_rate // workers, remote.get(part.name)) for source, part in jobs]
            try:
                for future in futures:
                    future.result()
            except BaseException:
                for future in futures:
                    future.cancel()
                raise


def reconstruct(github, remote, asset, folder):
    output = folder / asset.name
    chunk_file = folder / 'download.part'
    digest = sha256()
    with output.open('wb') as reconstructed:
        for part in part_layout(asset):
            item = remote.get(part.name)
            if item is None or item.get('size') != part.length or item.get('state') != 'uploaded':
                raise TransferError(f'Missing or incomplete chunk: {part.name}')
            github.request('GET', f'{API}/releases/assets/{int(item["id"])}', {200}, destination=chunk_file)
            data = chunk_file.read_bytes()
            if len(data) != part.length or not asset_matches(item, part.name, part.length, sha256(data).hexdigest()):
                raise TransferError(f'Downloaded chunk does not match verification: {part.name}')
            reconstructed.write(data)
            digest.update(data)
    if output.stat().st_size != asset.length or digest.hexdigest() != asset.digest:
        raise TransferError(f'Reconstructed package does not match verification: {asset.name}')
    return output


def verify_or_create_tag(github):
    ref_url = f'{API}/git/ref/tags/{TAG}'
    status, actual = github.request('GET', ref_url, {200, 404})
    if status == 404:
        _, commit = github.request('GET', f'{API}/git/commits/{COMMIT}', {200})
        if commit.get('sha') != COMMIT:
            raise TransferError('The pinned remote commit was not found.')
        github.draft()
        github.request('POST', f'{API}/git/refs', {201, 422},
                       data={'ref': f'refs/tags/{TAG}', 'sha': COMMIT})
        _, actual = github.request('GET', ref_url, {200})
    ref_object = actual.get('object', {})
    if (ref_object.get('type'), ref_object.get('sha')) != ('commit', COMMIT):
        raise TransferError('The existing tag does not point to the pinned commit.')


def assemble(github):
    github.draft()
    remote = github.assets()
    with TemporaryDirectory(prefix='beta1-transfer-', dir=os.environ.get('RUNNER_TEMP')) as scratch:
        for asset in ASSETS:
            if completed_asset(remote, asset):
                print(f'Reused {asset.name}', flush=True)
                continue
            output = reconstruct(github, remote, asset, Path(scratch))
            upload_verified_file(github, output, asset.name, asset.length, asset.digest, remote.get(asset.name))
    final = github.assets()
    if not all(completed_asset(final, asset) for asset in ASSETS):
        raise TransferError('The GitHub draft is missing one or more verified packages.')
    verify_or_create_tag(github)
    github.draft()
    print('Both packages and the pinned tag verified. The release is still a draft.', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=['plan', 'upload', 'assemble'])
    parser.add_argument('--dist', type=Path, default=LOCAL_DIST)
    parser.add_argument('--workers', type=int, choices=[2, 3], default=2)
    parser.add_argument('--rate-kib', type=int, default=900, help='aggregate upload rate in KiB/s')
    options = parser.parse_args()
    if options.rate_kib < options.workers:
        parser.error('--rate-kib must be at least one KiB/s per worker')
    if options.mode == 'assemble':
        if (os.environ.get('GITHUB_ACTIONS'), os.environ.get('GITHUB_REPOSITORY'),
                os.environ.get('GITHUB_REF'), os.environ.get('GITHUB_EVENT_NAME')) != (
                'true', REPO, f'refs/heads/{BRANCH}', 'push'):
            raise TransferError('Assembly may run only on the pinned temporary GitHub branch.')
        assemble(GitHub())
        return
    plans = []
    for asset in ASSETS:
        path = options.dist / asset.name
        parts = plan_parts(asset, path)
        plans.append((asset, path, parts))
        print(f'Verified {asset.name}: {len(parts)} chunks, {asset.length} bytes, {asset.digest}', flush=True)
    if options.mode == 'upload':
        upload_chunks(GitHub(), plans, options.workers, options.rate_kib)


if __name__ == '__main__':
    try:
        main()
    except (TransferError, OSError, ValueError) as error:
        raise SystemExit(str(error)) from None
