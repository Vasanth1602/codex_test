"""Verify release archives before extraction. Run from the Lighthouse directory."""
import argparse
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess
import tarfile
import tempfile
import urllib.request
import urllib.error
import time
import zipfile

from package import verify_bitmap_text

LOCK = json.loads(Path(__file__).with_name('dependencies.json').read_text())


def audit():
    # The service receives only the public release commits. Fail on incomplete results.
    body = {'queries': [{'commit': dep['commit']} for dep in LOCK.values()]}
    req = urllib.request.Request('https://api.osv.dev/v1/querybatch',
                                 data=json.dumps(body).encode(),
                                 headers={'Content-Type': 'application/json'})
    for attempt in range(3):
        try:
            with urllib.request.urlopen(req, timeout=60) as reply:
                results = json.load(reply)['results']
            break
        except (OSError, KeyError, ValueError) as exc:
            if attempt == 2:
                status = f'HTTP {exc.code}' if isinstance(exc, urllib.error.HTTPError) else type(exc).__name__
                raise SystemExit(f'::error::OSV lookup failed ({status})') from exc
            time.sleep(2 ** attempt)
    review(results)


def review(results):
    if not isinstance(results, list) or len(results) != len(LOCK):
        raise SystemExit("::error::Incomplete OSV response")
    for project, result in zip(LOCK, results):
        if not isinstance(result, dict) or set(result) - {'vulns'}:
            raise SystemExit('::error::Unexpected or incomplete OSV response')
        findings = result.get('vulns', [])
        if not isinstance(findings, list):
            raise SystemExit('::error::Invalid OSV findings')
        for finding in findings:
            advisory = finding['id']
            if not re.fullmatch(r'[A-Za-z0-9._-]+', advisory):
                raise SystemExit('::error::Invalid OSV identifier')
            # This finding applies to the stock atlas generator. No version-wide
            # exemption: verify both actual binaries for this specific release.
            if (advisory == 'CVE-2026-145773' and project == 'raysan5/raylib'
                    and LOCK[project]['commit'] == '02566453880e06bec97f5b8160fa6fe1e98397ca'):
                verify_bitmap_text()
                print(f'::notice::{advisory} reported for {project}. Affected component absent from both executables.')
            else:
                raise SystemExit(f'::error::Review {project} {LOCK[project]["version"]} before release: {advisory}')
        if not findings:
            print(f'No matches reported for {project} at {LOCK[project]["commit"]}')


def fetch(cache, url, name, digest):
    path = cache / name
    if not path.exists():
        with tempfile.NamedTemporaryFile(dir=cache) as temp:
            subprocess.run(['curl', '--fail', '--location', '--proto', '=https', '--retry', '3',
                            '--output', temp.name, url], check=True)
            if hashlib.file_digest(temp, 'sha256').hexdigest() != digest:
                raise SystemExit(f'Download failed integrity check: {name}')
            path.write_bytes(Path(temp.name).read_bytes())
    if path.is_symlink() or not path.is_file():
        raise SystemExit(f'Expected regular file: {name}')
    return path


def prepare_text(cache, out):
    """Fetch only the pinned raylib module and its matching build configuration."""
    dep = LOCK['raysan5/raylib']
    cache.mkdir(parents=True, exist_ok=True)
    for name, digest in dep['sources'].items():
        url = f"https://raw.githubusercontent.com/raysan5/raylib/{dep['commit']}/src/{name}"
        data = fetch(cache, url, name, digest).read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise SystemExit(f'Unverified text module input: {name}')
        (out / name).write_bytes(data)


def build(cache):
    cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        libs = {}
        for project, dep in LOCK.items():
            for name, digest in dep['archives'].items():
                url = f"https://github.com/{project}/releases/download/{dep['version']}/{name}"
                path = fetch(cache, url, name, digest)
                with path.open('rb') as stream:
                    if hashlib.file_digest(stream, 'sha256').hexdigest() != digest:
                        raise SystemExit(f'Unverified archive: {name}')
                    stream.seek(0)
                    if name.endswith('.zip'):
                        with zipfile.ZipFile(stream) as archive:
                            archive.extractall(root)
                    else:
                        with tarfile.open(fileobj=stream) as archive:
                            archive.extractall(root, filter='data')
                if name.startswith('llvm-'):
                    compiler = root / name.removesuffix('.tar.xz') / 'bin/x86_64-w64-mingw32-clang++'
                else:
                    target = 'win64' if '_win64_' in name else 'linux'
                    libs[target] = root / name.removesuffix('.tar.gz').removesuffix('.zip')
        for target in ('linux', 'win64'):
            env = dict(os.environ, RAYLIB=str(libs[target]),
                       CXX=str(compiler) if target == 'win64' else 'g++',
                       CC=str(compiler.with_name('x86_64-w64-mingw32-gcc')) if target == 'win64' else 'gcc',
                       AR=str(compiler.with_name('x86_64-w64-mingw32-ar')) if target == 'win64' else 'ar',
                       COVE_CACHE=str(cache))
            subprocess.run(['./Tools/build.sh', target], env=env, check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('action', choices=['audit', 'build'])
    parser.add_argument('--cache', type=Path, default=Path('build/downloads'))
    args = parser.parse_args()
    if args.action == 'audit':
        audit()
    else:
        build(args.cache.resolve())
