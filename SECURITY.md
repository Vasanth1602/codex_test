# Cipher Cove security

## Reporting a concern

Use [Report a vulnerability](https://github.com/Vasanth1602/codex_test/security/advisories/new) if GitHub offers private reporting. If that option is unavailable, open a public issue asking the maintainer for a private contact channel. Leave technical details, personal data, save files and suspicious downloads out of public issues.

In the private report, include the edition, version or commit, operating system, download source, SHA-256 hash, observed behavior and security software warnings. Do not run a suspicious file to collect more information.

## Before playing

The standalone game works offline without administrator rights. Download into a fresh folder, verify the package, scan the archive and extracted files with up-to-date security software and keep operating system warnings enabled. Stop if the digest differs, the source is unclear, or antivirus raises an alert. Signing identifies a build. It cannot guarantee that software is free from defects or malware.

Production builds use the **Game security** workflow. With GitHub CLI installed, check the downloaded archive against the repository and the specific workflow. Replace the filename for Linux.

```sh
gh attestation verify Cipher-Cove-Windows.zip --repo Vasanth1602/codex_test --signer-workflow Vasanth1602/codex_test/.github/workflows/security.yml --source-ref refs/heads/main
```

On Windows, check Properties → Digital Signatures on the extracted production executable. Check the publisher, validity and timestamp. An archive without the expected attestation or a Windows program without a trusted signature should be treated as a development build.

## Development snapshot

Use the latest development snapshot with [bitmap-only text rendering](Lighthouse/RELEASE.md#font-handling). Superseded packages that still contain raylib’s runtime atlas generator are outside this verification.

The [harbour verification files](Lighthouse/Verification/harbour/) apply only to the hardened development archives with matching hashes. The one-time development key signs the manifest covering both archives and their executables. It does not establish a publisher identity. Retrieve the public key and signature from a trusted checkout of the matching commit. With the files in one directory, run the following commands.

```sh
openssl dgst -sha256 -verify developer-public.pem -signature SHA256SUMS.sig SHA256SUMS
sha256sum --check --ignore-missing SHA256SUMS
```

Expect `Verified OK` and an `OK` line for each file being checked. On Windows, use `Get-FileHash .\Cipher-Cove-Windows.zip -Algorithm SHA256` in PowerShell and compare the full hash to the signed manifest. These checks apply to the exact bytes distributed. A local rebuild can differ.

## Updates and incident response

- Security fixes target the current source on `main` and new releases. Earlier archives stay unchanged. The desktop game has no automatic updater. Back up your checkpoint, verify the replacement and extract it into a new folder.
- If a build is suspect, stop distributing it. Mark the affected version and hashes, preserve logs privately, investigate the affected source, build inputs and signing history, and revoke compromised credentials or trust where appropriate.
- Prepare the fix on a reviewed branch, add a regression test, repeat the [release checks](Lighthouse/RELEASE.md), and distribute a newly verified version. Document affected versions, user actions and the fix in a GitHub security advisory. Do not silently replace a published asset under the same version.
- The browser game and Unreal project are separate editions. Desktop package verification does not cover locally built Unreal packages or the browser HTML.
