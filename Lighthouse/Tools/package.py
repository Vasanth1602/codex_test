"""Create deterministic archives from the two executables and an explicit allowlist."""
import gzip
import hashlib
import io
from pathlib import Path
import subprocess
import tarfile
import zipfile


def verify_bitmap_text(root=Path('build')):
    # No stripping or LTO. Require positive evidence that the linked text module
    # is inspectable, as well as absence of the font atlas implementation.
    for target in ('win64/CipherCove.exe', 'linux/CipherCove'):
        table = subprocess.check_output(['nm', '--defined-only', root / target], text=True)
        names = {line.split()[-1] for line in table.splitlines() if line.split()}
        if not {'DrawTextEx', 'GetFontDefault', 'LoadFontDefault'}.issubset(names):
            raise SystemExit(f'Cannot verify text module in {target}')
        if any(s.startswith(('GenImageFontAtlas', 'LoadFontFromMemory', 'LoadFontData', 'stbtt_'))
               for s in names):
            raise SystemExit(f'Runtime font loader or atlas generator linked in {target}')
        print(f'{target}: verified bitmap-only text module')


def check_hardening():
    verify_bitmap_text()
    pe = subprocess.check_output(['objdump', '-p', 'build/win64/CipherCove.exe'], text=True)
    elf = subprocess.check_output(['readelf', '-Wld', 'build/linux/CipherCove'], text=True)
    for feature in ('HIGH_ENTROPY_VA', 'DYNAMIC_BASE', 'NX_COMPAT'):
        if feature not in pe:
            raise SystemExit(f'Missing Windows protection: {feature}')
    for feature in ('GNU_RELRO', 'BIND_NOW', 'PIE'):
        if feature not in elf:
            raise SystemExit(f'Missing Linux protection: {feature}')
    stack = [line for line in elf.splitlines() if 'GNU_STACK' in line]
    if len(stack) != 1 or ' RW ' not in stack[0]:
        raise SystemExit('Expected a non-executable stack')


def files(target):
    binary = 'CipherCove.exe' if target == 'win64' else 'CipherCove'
    yield f'{target}/{binary}', Path('build',target,binary), 0o755
    yield f'{target}/PLAY.txt', Path('PLAY.txt'), 0o644
    for license_name in ('dm-sans', 'eb-garamond', 'llvm-mingw', 'raylib'):
        name = f'Standalone/{license_name}-LICENSE.txt'
        yield f'{target}/{name}', Path(name), 0o644


def package(output):
    output.mkdir(parents=True, exist_ok=True)
    check_hardening()
    windows = output / 'Cipher-Cove-Windows.zip'
    linux = output / 'Cipher-Cove-Linux.tar.gz'
    with zipfile.ZipFile(windows,'w') as archive:
        for name, path, mode in files('win64'):
            entry = zipfile.ZipInfo(name)
            entry.external_attr = (0o100000 | mode) << 16
            archive.writestr(entry, path.read_bytes(), compress_type=zipfile.ZIP_DEFLATED)
    with gzip.GzipFile(filename=str(linux),mode='wb',mtime=0) as stream:
        with tarfile.open(fileobj=stream,mode='w') as archive:
            for name, path, mode in files('linux'):
                data = path.read_bytes()
                entry = tarfile.TarInfo(name)
                entry.mode = mode
                entry.size = len(data)
                archive.addfile(entry,io.BytesIO(data))
    sums = ''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n'
                   for p in (windows,linux))
    (output / 'SHA256SUMS').write_text(sums)
    print(sums,end='')


if __name__ == '__main__':
    package(Path('build/packages'))
