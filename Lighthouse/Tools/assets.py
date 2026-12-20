"""Build read-only game resources from an explicit, reviewed manifest."""
import hashlib
import re
import sys
from pathlib import Path


def verified(root, manifest):
    for line in manifest.read_text().splitlines():
        digest, name = line.split("  ")
        path = root / name
        if (not path.resolve().is_relative_to(root.resolve()) or path.is_symlink()
                or not path.is_file() or path.stat().st_size > 8 * 1024 * 1024):
            raise ValueError(f"Invalid input: {name}")
        data = path.read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"Digest mismatch: {name}")
        yield name, data


def embed(root, out):
    names = set()
    blob = bytearray()
    header = ['#pragma once', 'namespace packed {',
              'extern "C" const unsigned char cove_bytes[];',
              'struct Asset { const unsigned char* data; int size; };']
    for name, data in verified(root, root / 'Tools/assets.sha256'):
        if name.endswith('.ttf'):
            continue  # Source art only. No TrueType content in either desktop binary.
        key = Path(name).name.replace('.', '_')
        if not re.fullmatch('[a-z]+_(vs|fs|png|wav|widths)', key) or key in names:
            raise ValueError(name)
        names.add(key)
        header.append(f'inline const Asset {key}{{cove_bytes+{len(blob)}, {len(data)}}};')
        blob.extend(data)
        blob.extend(bytes(16 - len(blob) % 16))  # Terminates shader text and aligns each resource.
    # Keep the sound order in sync with the shared simulation.
    source = (root / 'Source/CipherCove/Cove.h').read_text()
    bank = re.search(r'soundFiles\[\]\s*=\s*\{([^}]+)\}', source).group(1)
    sounds = [s+'_wav' for s in re.findall('"([a-z]+)"', bank)]
    if set(sounds) != {k for k in names if k.endswith('_wav')}:
        raise ValueError("Incomplete sound bank")
    header.append('inline const Asset sounds[]{'+','.join(sounds)+'};')
    header.append('}')
    out.mkdir(parents=True, exist_ok=True)
    (out / 'assets.bin').write_bytes(blob)
    (out / 'Packed.h').write_text('\n'.join(header)+'\n')


if __name__ == '__main__':
    from deps import prepare_text
    target, library, output, cache = sys.argv[1:]
    list(verified(Path(library), Path(f'Tools/{target}.sha256')))
    embed(Path.cwd(), Path(output))
    prepare_text(Path(cache), Path(output))
