# TrueHeight work status

## 2026-11-30

Current review: https://github.com/PolBarreiro/TrueHeight/pull/2 (public-main).
Release requirements: packaging/steam/STEAM-CHECKLIST.md and QA-TEST-MATRIX.md.

### Completed

- Fixed the CI artifact layout in commit 759cd9d329212fd2c21844dabb477f275b33bceb. CI now calls scripts/prepare-steam-build.ps1 and uploads the release ZIP plus SHA-256 manifest. Previously the artifact mixed source/build directory paths and shipped default-config.ini, although first launch reads config.ini beside the executable.
- MSVC Release build passed locally with `cmake --build build-release --config Release -- /m:1 /nr:false`.
- CTest control-math passed (1/1) after that build.
- git diff --check passed.
- An existing distribution ZIP contains exactly the six expected files, including config.ini; this is not evidence of a newly packaged or hardware-tested release.
- Hourly continuation automation created and enabled in the conversation.

### Unverified / blocked

- Full prepare-steam-build.ps1 stalled at parallel MSBuild locally; a serial build succeeded. Investigate parallel/node-reuse behavior before calling local end-to-end packaging verified.
- No CI statuses were returned for the workflow commit at the time checked; verify GitHub Actions before merging.
- Defender's Get-MpComputerStatus could not load because Windows PowerShell remoting was unavailable. No antivirus clearance is claimed. Existing issue #1 concerns detection of the older release.
- Hardware QA, Steamworks onboarding/AppID/DepotID, signing decision, store screenshots, and Valve submission remain pending. No release was published or PR merged.
- Local Git cannot resolve github.com; GitHub changes were saved through the connected GitHub service. Local checkout remains on public-main at 1bc0900 with the matching workflow edit; do not overwrite or blindly push over remote public-main.

### Next step

Check GitHub Actions for the workflow commit, investigate the local parallel-build stall if needed, then complete the exact final package scan and hardware QA. Update this file with evidence and the next concrete task.
