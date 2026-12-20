# Desktop release procedure

## Development checks

Use Linux x86-64 with Python 3.12+, GCC, binutils, curl, the X11 and OpenGL runtime libraries and Docker. From `Lighthouse/` run the following.

```sh
./Tools/build.sh test
./Tools/build.sh sanitize
./Tools/isolation.sh
python3 Tests/dependencies.py
python3 Tools/deps.py build
python3 Tools/package.py
python3 Tools/deps.py audit
./Tools/scan.sh
```

The first two commands run the complete walk, invalid checkpoint and file tests, sound validation and asset tests. Sanitizers cover the shared C++ simulation and save functions. The isolation test runs both native test programs without network, capabilities or writable host storage. The game itself normally runs under the player's account. It has no built-in operating system sandbox.

The build downloads the release archives in `Tools/dependencies.json`, checks their SHA-256 before extraction and separately verifies the raylib headers and static library. The host compiler and OS packages come from the runner. OSV checks the pinned public source commits for raylib and LLVM-MinGW. No matches may also mean incomplete advisory coverage. Review transitive libraries and the compiler distribution with each update. Dependabot tracks Actions, not these C++ archives.

On an upgrade verify upstream tags and release checksums, update the commit and archive pins, recompute `Tools/{linux,win64}.sha256` from the verified tree, review licenses and rebuild both editions. Regenerate `Tools/assets.sha256` only after reviewing intentional asset changes. Keep the resource path list fixed. Ensure LF line endings before comparing checksums.

Packaging checks Windows ASLR and NX flags and Linux PIE, RELRO, immediate binding and a non-executable stack. Only the executable, player guide and four notices go into each package. FreshClam updates an isolated database before a network-disabled ClamAV scan of both binaries, both archives and the manifest. A scan error, old database or detection blocks signing. `./Tools/scan.sh --local-snapshot` is a separate diagnostic for offline development. Never substitute it for the release check.

### Font handling

The build removes the stock raylib text module and compiles the upstream module from SHA-256 pinned source with TTF, BDF and FNT loaders disabled. It embeds two reviewed bitmap sheets and character widths. Only the offline art tool `Tools/fonts.py` needs Pillow and the original TrueType fonts.

OSV reports [CVE-2026-145773](https://github.com/advisories/GHSA-2vrr-w8qp-5jw7) for the upstream raylib 6.2 commit. The affected `GenImageFontAtlas` code is excluded from the standalone builds. Packaging and audit require both executables to expose the expected text drawing symbols and to lack the runtime atlas and font loader symbols. Missing evidence, a different commit, a different advisory or incomplete OSV results stop the check. Keep the binaries unstripped and the text module free of link-time optimization. Revisit this check when updating raylib.

## Repository setup

A repository administrator should verify the following settings. Configuration files in Git do not themselves change these settings.

1. Enable Actions, code scanning with advanced setup, the dependency graph, Dependabot alerts and security updates, and private vulnerability reporting. Review CodeQL results in the Security tab. A completed analysis job is not clearance of every finding.
2. After the workflow is active, apply [the main branch ruleset](../.github/main-ruleset.json) in GitHub Rulesets if it is not already active. It blocks deletion and force pushes and requires the GitHub Actions **Security gate** check. Check for an existing rule first. Use pull requests with the branch up to date.
3. Configure the `production` environment to allow only `main`, require an independent reviewer and prevent self-review. The signing job checks the actual deployment approval for the run. It refuses to continue without an approval from someone other than the initiating or rerunning account.
4. Set up Microsoft Artifact Signing with a validated public-trust profile. Grant the Azure application's federated identity only the certificate profile signer role. Restrict the GitHub OIDC subject to `repo:Vasanth1602/codex_test:environment:production`. Configure environment variables `AZURE_CLIENT_ID`, `AZURE_TENANT_ID`, `AZURE_SUBSCRIPTION_ID`, `SIGNING_ENDPOINT`, `SIGNING_ACCOUNT`, `SIGNING_PROFILE` and `SIGNING_SUBJECT` (the exact expected certificate subject). Never commit a private key or cloud password.

## Independent assessment and signing

The release reviewer must be independent of the change. Record the reviewer, tested commit, dates, scope, findings and resolution in the private review record. Review dependency changes, signing permissions, CodeQL and scan results. Check normal and damaged saves with a disposable profile, both endings, keyboard and mouse controls, and launch on supported native Windows and Linux machines. Verify the application runs as a standard user, works offline and saves only in the intended profile. Require a separate security assessment before public distribution. A GitHub approval alone cannot demonstrate the assessment was performed.

From **Actions → Game security → Run workflow**, select `main` and enable the release input. Review the exact commit and checks before approving the deployment. The job signs the Windows executable through Microsoft, verifies Authenticode and the timestamp, repackages, rescans and creates GitHub-signed provenance for both archives and the final checksum file. The workflow never publishes a public release automatically.

Only distribute the contents of the final `signed-game` artifact. Discard intermediate build artifacts. Verify each archive using [SECURITY.md](../SECURITY.md), compare its source commit with the approved commit, and check the Windows signer before publishing. Record evidence with the release notes. If checks are unavailable, leave the candidate unpublished.
