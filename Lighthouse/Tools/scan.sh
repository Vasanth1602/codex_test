#!/usr/bin/env bash
# Only FreshClam has network access. The scanner sees read-only copies of the outputs.
set -euo pipefail
cd "$(dirname "$0")/.."
scanner=clamav/clamav:stable@sha256:46eb6eaa5c37f92e472b9347090a5bb09f6d2ed57a0fce36af0843ddea98eddd
case "${1:-}" in
    --local-snapshot)
        # Developer diagnostics only. Never used in CI or to approve a release.
        echo "Local diagnostic with bundled definitions. No release approval."
        limit=14
        database=()
        ;;
    '')
        limit=2
        volume=$(docker volume create)
        trap 'docker volume rm "$volume" >/dev/null' EXIT
        docker run --rm --user clamav --cap-drop ALL --security-opt no-new-privileges \
            -v "$volume:/var/lib/clamav" --entrypoint freshclam "$scanner" --stdout
        database=(-v "$volume:/var/lib/clamav:ro")
        ;;
    *) exit 2;;
esac
files=(build/linux/CipherCove build/win64/CipherCove.exe
       build/packages/Cipher-Cove-{Windows.zip,Linux.tar.gz} build/packages/SHA256SUMS)
mounts=()
for file in "${files[@]}"; do
    [[ -f "$file" && -s "$file" && ! -L "$file" ]]
    mounts+=(-v "$PWD/$file:/scan/${file##*/}:ro")
done
(cd build/packages && sha256sum -c SHA256SUMS)
docker run --rm --network none --read-only --cap-drop ALL --security-opt no-new-privileges \
    --tmpfs /tmp:rw,noexec,mode=1777 --user "$(id -u):$(id -g)" "${database[@]}" "${mounts[@]}" \
    --entrypoint clamscan "$scanner" --fail-if-cvd-older-than="$limit" --alert-exceeds-max=yes \
    --alert-encrypted=yes --recursive /scan
