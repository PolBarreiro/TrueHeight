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

## 2026-11-30: Windows Defender scan of the verified CI package

- Windows host AcerN15 is available again. Used the existing project at `C:\Steam C\steamapps\common\TrueHeight`.
- Fetched both remotes, then rechecked remote heads immediately before recording progress: TrueHeight/public-main `e94dccf9b96ceef76566db0800a5e6378939236f`, TrueHeight/main `a49769aad0540c5d24f451894c5fd9aca40b87a3`, TrueHeight-SteamVR/main `1bc0900c266f0e5025a345a1b0a08cf2e3581971`.
- Preserved the local public-main checkout and its uncommitted workflow edit. The workflow has no diff against origin/public-main; no reset, checkout, merge, or push was performed from the older local branch.
- Downloaded CI artifact 15348603833 to `qa-ci-15348603833/artifact.zip` inside the local project and confirmed outer SHA-256 `c4c516d80b68285150dbe6726e440991fa150709643fabd0b497b2f57ce6f0bc`. Extracted the release into `qa-ci-15348603833/content`, keeping existing depot/build files untouched.
- Recomputed all six content hashes against the bundled checksum manifest: all match. TrueHeight.exe SHA-256 before and after scanning: `8dc86801441267c35e525969e34b94cc080972e07bbc3e7d1b2349b4b563a1a7`.
- Ran Microsoft's installed `MpCmdRun.exe -Scan -ScanType 3 -File <exact extracted content directory> -DisableRemediation`. Output: "Scan finished." and "found no threats."; exit code 0. Antivirus and real-time protection were enabled; signature version `1.463.531.0`. QA matrix S1 passes for this exact CI package with these signatures; any rebuilt or signed package must be scanned again.
- Authenticode check: TrueHeight.exe `NotSigned`; openvr_api.dll `Valid`. This confirms the signing state, not owner approval of an unsigned release.
- No application code changed, so no rebuild was needed for this scan. Existing successful CTest/CI evidence above remains the build evidence. No headset test, Steam upload, public release, or PR merge was performed.

Next work: use the retained exact CI package for desktop and real-headset QA, recording observations in the matrix. The local parallel-build investigation remains pending. Hardware direction, F9/exit/SteamVR restart/headset-off/origin reset and game tests remain unverified; Steamworks identifiers, screenshots and signing decision remain pending. Earlier Windows/network/Defender availability blockers are superseded by this successful access and scan.
