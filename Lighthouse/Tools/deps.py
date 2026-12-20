"""Verify release archives before extraction. Run from the Lighthouse directory."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tarfile
import tempfile
import urllib.request
import zipfile

LOCK = json.loads(Path(__file__).with_name('dependencies.json').read_text())


def audit():
    # The service receives only the public release commits. Fail on incomplete results.
    body = {'queries': [{'commit': dep['commit']} for dep in LOCK.values()]}
    req = urllib.request.Request('https://api.osv.dev/v1/querybatch',
                                 data=json.dumps(body).encode(),
                                 headers={'Content-Type': 'application/json'})
    with urllib.request.urlopen(req, timeout=60) as reply:
        results = json.load(reply)['results']
    if not isinstance(results, list) or len(results) != len(LOCK):
        raise SystemExit("Incomplete OSV response")
    for project, result in zip(LOCK, results):
        if result != {} and result != {'vulns': []}:
            raise SystemExit(f"Review OSV response for {project} before releasing")
        print(f'No matches reported for {project} at {LOCK[project]["commit"]}')


def fetch(cache, project, version, name, digest):
    path = cache / name
    if not path.exists():
        url = f'https://github.com/{project}/releases/download/{version}/{name}'
        with tempfile.NamedTemporaryFile(dir=cache) as temp:
            subprocess.run(['curl', '--fail', '--location', '--proto', '=https', '--retry', '3',
                            '--output', temp.name, url], check=True)
            if hashlib.file_digest(temp, 'sha256').hexdigest() != digest:
                raise SystemExit(f'Download failed integrity check: {name}')
            path.write_bytes(Path(temp.name).read_bytes())
    if path.is_symlink() or not path.is_file():
        raise SystemExit(f'Expected regular file: {name}')
    return path


def build(cache):
    cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        libs = {}
        for project, dep in LOCK.items():
            for name, digest in dep['archives'].items():
                path = fetch(cache, project, dep['version'], name, digest)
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
                       CXX=str(compiler) if target == 'win64' else 'g++')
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
