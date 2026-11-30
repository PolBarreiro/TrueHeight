# TrueHeight work status

## Current handoff (2026-11-30)

This summary supersedes the historical blockers below; dated entries remain as evidence.

- PR #2 is open and mergeable; no merge or release has been performed.
- Windows host AcerN15 and GitHub remote access are available. Preserve the original checkout at 1bc0900, its workflow edit and qa-ci-15348603833 directory; do not push that stale branch over origin/public-main.
- Clean-worktree parallel packaging passed with CTest 1/1 (see local packaging investigation). The original stall was not reproduced; its cause remains unknown.
- CI reference executable 8dc86801441267c35e525969e34b94cc080972e07bbc3e7d1b2349b4b563a1a7 passed the recorded Defender scan and desktop D1/C1/C2/C3 checks, including normal AppData configuration coverage.
- The separate local executable c7054f3c8907acdecf39baf5ae7fb174ed174a7bcdd97ca061d07c11ea2d2744 also passed Defender scan (exit 0, signatures 1.463.531.0), as recorded in PR comment 7276364529. It does not inherit CI-package UI or hardware QA.
- Next evidence required: visual tray D2/D3 observations and real-headset QA on the retained CI package. Available remote process/filesystem tools have not supplied those observations. Do not repeat completed configuration or antivirus checks as a substitute.
- Steamworks owner setup/AppID/DepotID, signing decision, truthful store screenshots and release approval remain pending. No hardware test is marked passed.
- Remote heads checked before this documentation update: TrueHeight/public-main 4994d334d91a653e327162983b226bb9453b01c4; TrueHeight/main a49769aad0540c5d24f451894c5fd9aca40b87a3; TrueHeight-SteamVR/main 1bc0900c266f0e5025a345a1b0a08cf2e3581971. Public README and Steam checklist reviewed; no product source or package changed.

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

## 2026-11-30: isolated desktop QA of the same CI executable

- Ran desktop checks on AcerN15 using a copy of the scanned CI package, executable SHA-256 `8dc86801441267c35e525969e34b94cc080972e07bbc3e7d1b2349b4b563a1a7`. Original scanned content remains unchanged.
- Isolated installation/test settings at `qa-ci-15348603833/desktop-20261130-160904`, with `TRUEHEIGHT_CONFIG_DIR` pointing to its user-config subdirectory. Did not delete or edit the owner's AppData settings or existing depot.
- D1 PASS: settings window created; status read via WM_GETTEXT is "SteamVR: diagnostic mode (not connected)". No vrserver process before, during checkpoint checks, or after the run.
- C1 PASS with configuration-directory override: fresh writable config created and all ten shipped settings matched semantically (numeric formatting is normalized by SaveConfig).
- C2 PASS: set height to 185 cm and smoothing to 650 ms through edit controls, invoked Apply & Save, checked disk values, quit, relaunched and read both values from the controls.
- C3 PASS in isolated installation: changed only its shipped target-height template to 200 cm, relaunched, verified personal target remained 185 cm and existing personal config hash did not change.
- D2 partial: WM_CLOSE hides settings and process remains alive. D3 partial: Settings command restores visibility; Quit command exits with code 0 on all three successful-run launches. These checks sent Win32 messages directly, so notification icon presence, actual tray-menu interaction/removal and mouse-driven close are not claimed verified.
- Harness completed with exit 0. Script retained locally at `qa-ci-15348603833/desktop-qa.ps1` (SHA-256 `779fbad61ef20f578f888488e979a22f88cafdfb3a3e8bb997245c72ccbee45c`); final output at `qa-ci-15348603833/DESKTOP-RESULT.txt`. Prior failed harness attempts are retained separately: assertions initially compared raw normalized config text, parsed decimals using host locale, and used cross-process control-text APIs incorrectly; these were harness corrections, not application changes. Final run used invariant numeric comparison and WM_SETTEXT/WM_GETTEXT.
- Rechecked remotes before publishing: TrueHeight/public-main `e0c766f7a56bbb7e73a7e511c0dc6945c710272b`, TrueHeight/main `a49769aad0540c5d24f451894c5fd9aca40b87a3`, TrueHeight-SteamVR/main `1bc0900c266f0e5025a345a1b0a08cf2e3581971`. Existing local workflow edit retained and still matches origin/public-main; git diff --check passed.
- No application source changed, no rebuild needed, no headset/VR tests performed, and no release/merge/upload made.

Next executable work: complete visual tray D2/D3 checks and unoverridden AppData path coverage where safe; investigate the local parallel packaging stall in an isolated checkout. Real-headset QA remains required before release, along with Steamworks setup, screenshots and the signing decision. Do not mark the full QA matrix or final release checklist passed from these desktop checks.

## 2026-11-30: local parallel packaging investigation

- Fetched both remotes and reviewed the README/checklist against the public SteamVR main branch: those files have no differences. PR #2 remains open; no owner or hardware QA evidence was added.
- Created a detached worktree at `qa-ci-15348603833/packaging-worktree-20261130`, starting at `f0e14cfa60621d1f4b9b8392788c7eb02c7fb1bb`. Original local checkout, workflow edit, existing depot and scanned CI package were preserved.
- Ran the unchanged `scripts/prepare-steam-build.ps1` in this clean worktree using Windows PowerShell, with execution policy scoped to the child process. MSVC 19.44.35228.0 / MSBuild 17.14.51 configured and built the x64 Release targets with the script's default parallel build. CTest passed 1/1. Packaging completed and wrote the six-file content directory, checksums and ZIP.
- Independently unpacked that ZIP and checked exactly six root files, no extra entries/directories. Recomputed all six hashes for both the content directory and unpacked ZIP; all matched the newly generated manifest. Verification command exited 0; git diff --check passed.
- New diagnostic local executable SHA-256: `c7054f3c8907acdecf39baf5ae7fb174ed174a7bcdd97ca061d07c11ea2d2744`. ZIP SHA-256: `95e82c6d0f7e3a8bbbd6dc4152003616b17bd8ab47f87fb5e85245581888b23f`. This is a different binary from the scanned/desktop-tested CI executable; its antivirus and UI/hardware QA are not inherited. The CI package remains the existing QA reference.
- Logs retained in `qa-ci-15348603833/PACKAGING-STDOUT.txt` and `PACKAGING-STDERR.txt`; isolated build, package and unpacked verification files remain in the detached worktree.
- The earlier local parallel stall was not reproduced in a clean worktree. Root cause in the older build tree is not established; no speculative MSBuild/script change was made. Local end-to-end packaging is now verified for this clean checkout.
- Rechecked remote heads before recording: TrueHeight/public-main `f0e14cfa60621d1f4b9b8392788c7eb02c7fb1bb`, TrueHeight/main `a49769aad0540c5d24f451894c5fd9aca40b87a3`, TrueHeight-SteamVR/main `1bc0900c266f0e5025a345a1b0a08cf2e3581971`. No source changes, remote force pushes, merge, upload or release.

Next work: complete visual tray checks and safe default-AppData path coverage on the retained CI QA package. Real-headset tests still require observed results for correction direction, restore, tracking, restart and origin changes. The clean-worktree packaging success supersedes the blanket local packaging blocker, but does not certify the final release or resolve Steamworks/signing decisions.

## 2026-11-30: default AppData configuration coverage

- Continued with the same scanned CI executable SHA-256 `8dc86801441267c35e525969e34b94cc080972e07bbc3e7d1b2349b4b563a1a7`; no application source or build changes.
- Before launch, confirmed no TrueHeight/vrserver process and that the actual Windows ApplicationData/TrueHeight directory did not exist. Removed TRUEHEIGHT_CONFIG_DIR only from the test child process; the app used its normal SHGetFolderPath AppData path.
- C1/C2/C3 passed using this normal path: all ten seeded defaults matched semantically; Apply & Save persisted 185 cm / 650 ms across process restart; changing the isolated install template to 200 cm left personal values and their config hash unchanged.
- Diagnostic mode remained active and vrserver absent at the checkpoints. All three launches quit with exit 0. Win32 message-based hide/show checks also passed; visual tray D2/D3 coverage remains partial.
- After clean exit, moved only the newly created AppData/TrueHeight directory to `qa-ci-15348603833/desktop-20261130-180358/default-appdata-evidence`. Confirmed the default directory was absent again, matching its pre-test state. Existing user files were not deleted or overwritten.
- Script retained at `qa-ci-15348603833/default-appdata-qa.ps1`, SHA-256 `27cef15664ca00205437242946c8206fc9b2ac30b59a268685a65613f0523437`; successful output at `qa-ci-15348603833/DEFAULT-APPDATA-RESULT.txt`. Harness exit 0.
- Fetched both remotes; README and Steam checklist remain identical across public/main and origin/public-main. Before recording, remote heads were TrueHeight/public-main `6512ddde74bde96c63a3ee64d37642b1324c2e76`, TrueHeight/main `a49769aad0540c5d24f451894c5fd9aca40b87a3`, TrueHeight-SteamVR/main `1bc0900c266f0e5025a345a1b0a08cf2e3581971`. Original workflow edit and all local QA files retained; git diff --check passed.
- No visor/VR behavior tests, Steam upload, merge or release. The available remote filesystem/process tools do not provide a direct visual desktop control surface; tray rendering/menu interaction must still be observed.

Next work: record visual tray D2/D3 observations and complete real-headset QA against the exact retained CI package. Configuration path coverage is now complete for C1/C2/C3; this does not constitute Steam update/reinstall coverage or hardware QA.
