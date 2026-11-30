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
- CI packaging is now verified as recorded below. A successful build is not hardware QA or antivirus clearance.
- Defender's Get-MpComputerStatus could not load because Windows PowerShell remoting was unavailable. No antivirus clearance is claimed. Existing issue #1 concerns detection of the older release.
- Hardware QA, Steamworks onboarding/AppID/DepotID, signing decision, store screenshots, and Valve submission remain pending. No release was published or PR merged.
- Local Git cannot resolve github.com; GitHub changes were saved through the connected GitHub service. Local checkout remains on public-main at 1bc0900 with the matching workflow edit; do not overwrite or blindly push over remote public-main.

### Next step

Use the verified CI artifact below for the final Windows Defender scan and hardware QA, recording the exact executable hash. Investigate the local parallel-build stall only when the Windows host is available. Keep the PR open until the remaining release gates have evidence.

## 2026-11-30: CI artifact verification

- Rechecked PR #2: open, mergeable, head `5061eeb0b1862237fd32be050dcd93b67aae3964`. Public SteamVR README still matches the PR README; no public repository changes made.
- [Windows build run 46357158984](https://github.com/PolBarreiro/TrueHeight/actions/runs/46357158984) completed successfully. Job `141643822473` logs confirm MSVC compilation, CTest 1/1 pass, release packaging and artifact upload. The PR workflow checked out synthetic merge `e44d22d50d0fd6c868bef928e193280f467c3746`.
- Downloaded [artifact 15348603833](https://github.com/PolBarreiro/TrueHeight/actions/runs/46357158984/artifacts/15348603833) and independently verified its SHA-256: `c4c516d80b68285150dbe6726e440991fa150709643fabd0b497b2f57ce6f0bc`.
- Verified outer artifact contains the release ZIP and checksum manifest. The inner release ZIP contains exactly six files at its root: TrueHeight.exe, openvr_api.dll, config.ini, README.txt, EULA.txt and LICENSE-OpenVR.txt. Recomputed every file hash and matched all six manifest entries.
- Exact CI TrueHeight.exe SHA-256: `8dc86801441267c35e525969e34b94cc080972e07bbc3e7d1b2349b4b563a1a7`.
- CI logs report the executable is unsigned. No Defender scan, SteamVR/headset test, Steam upload or release has been performed in this follow-up.
- This follow-up has a Linux workspace; the owner's Windows environment is unavailable. Existing Windows working files were not accessed or changed. Do not treat the earlier local build hang as a CI failure: the unchanged parallel packaging script succeeded on the Windows GitHub runner.

Next executable work: on an available Windows host, scan this exact unpacked CI package and perform the QA matrix against its recorded hash; retain the signing decision and owner Steamworks actions as pending. If a new package is built or signed, regenerate and record its hashes and repeat the required checks.
