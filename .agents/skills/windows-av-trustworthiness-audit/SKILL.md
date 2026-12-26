---
name: windows-av-trustworthiness-audit
description: >-
  Audit a Windows C/C++/C# repository and its built PE binaries for patterns
  that resemble code obfuscation or malware heuristics to Windows Defender and
  other antivirus engines. Use when a user asks why a legitimate tool, game mod,
  plugin loader, injector, or installer gets flagged by Defender, what looks like
  obfuscation in the codebase, or how to make the source and resulting EXEs/DLLs
  more trustworthy without hiding or evading detection.
---

# Windows AV Trustworthiness Audit

A defensive, transparency-focused workflow for identifying what makes a legitimate Windows project look like obfuscated code or malware to antivirus heuristics (especially Windows Defender), and recommending legitimate ways to improve trustworthiness.

## Guardrails

- **Transparency, never evasion:** Recommend ways to *eliminate* suspicious patterns and establish publisher trust (W^X memory, documented APIs, code signing, reproducible builds, vendor false-positive submissions).
- **Never suggest:** packers, crypters, string encryption/XOR obfuscation, dynamic API hiding, anti-debugging, delaying execution to fool sandboxes, bypassing Defender, or instructing end users to disable antivirus globally.
- **No unverified claims:** Distinguish between *actual obfuscation* and *legitimate behavior that resembles obfuscation/malware heuristics*. Always cite exact file paths and line numbers.

---

## Step 1: Map the Repository, Build Config, and Identity Metadata

1. List repository files (excluding build/cache/VCS folders):
   ```powershell
   Get-ChildItem -Recurse -File |
     Where-Object { $_.FullName -notmatch '\\(\.git|build|out|bin|obj|node_modules|target|__pycache__|vcpkg_installed)\\' } |
     Select-Object -ExpandProperty FullName
   ```
2. Read the build system and metadata files when present:
   - Build files: `CMakeLists.txt`, `*.vcxproj`, `*.csproj`, `build.cmd`, CI workflows.
   - Windows resource & manifest templates: `*.rc`, `*.rc.in`, `*.manifest`, `*.manifest.in`.
   - Any existing audit notes (e.g., `SECURITY-AUDIT.txt`, `NOTICE*.md`).
3. Note for each produced binary:
   - Output extension (flag PE DLLs with non-`.dll` extensions like `.asi` or `.bin` — common in game mods, unusual to generic scanners).
   - CRT linkage (`/MT` static vs `/MD` dynamic). Static `/MT` inflates binary size and alters import tables compared to standard `/MD` apps.
   - Whether `VERSIONINFO` (ProductName, CompanyName, FileDescription, FileVersion, LegalCopyright, OriginalFilename) and a manifest (`asInvoker`) are embedded.
   - For C# installers/tools, check `AssemblyTitle`, `AssemblyCompany`, `AssemblyVersion`, `AssemblyProduct`, and icon/manifest metadata.

---

## Step 2: Scan Source for Obfuscation & Sensitive API Patterns

Run both scans against source directories (adjust `-Path` if the repo uses different folders than `source\src,installer`):

### 2a. Sensitive Win32 / NT / Injection / Process APIs (Case-Sensitive)

```powershell
$files = Get-ChildItem -Path source\src,installer -Recurse -File -Include *.cpp,*.hpp,*.inc,*.h,*.cs |
  Select-Object -ExpandProperty FullName

Select-String -Path $files -CaseSensitive -Pattern '\b(VirtualProtect|VirtualAlloc|WriteProcessMemory|CreateRemoteThread|GetProcAddress|LoadLibrary[AW]?|IsDebuggerPresent|CheckRemoteDebuggerPresent|ShellExecute[AW]?|CreateProcess[AW]?|CREATE_NO_WINDOW|CREATE_SUSPENDED|EXTENDED_STARTUPINFO_PRESENT|URLDownloadToFile|AssemblyTitle|AssemblyCompany|AssemblyVersion|SetWindowsHookEx|Nt[A-Z][a-zA-Z]+|Zw[A-Z][a-zA-Z]+|__asm|rdtsc)\b' |
  ForEach-Object { "$($_.Path):$($_.LineNumber): $($_.Line.Trim())" }
```

### 2b. Encoding, Encryption, and Obfuscation Indicators

```powershell
$files = Get-ChildItem -Path source\src,installer -Recurse -File -Include *.cpp,*.hpp,*.inc,*.h,*.cs |
  Select-Object -ExpandProperty FullName

Select-String -Path $files -Pattern 'base64|b64_|decode_64|xor|cipher|encrypt|decrypt|obfuscat|wine_get_version' |
  Select-Object -First 100 |
  ForEach-Object { "$($_.Path):$($_.LineNumber): $($_.Line.Trim())" }
```

---

## Step 3: Manually Triage Every Hit

Read surrounding lines for each relevant match and classify it accurately:

| Pattern | What to check | Heuristic significance |
| :--- | :--- | :--- |
| `base64` / byte arrays | Is it decoding embedded asset/model data (e.g., glTF data URIs) or executable payloads? | Low if data-only; clearly note it is **not** code obfuscation. |
| `Nt*` / `Zw*` via `GetProcAddress(ntdll, ...)` | Is it replacing a documented Win32 API (e.g., `NtGetNextThread` vs `CreateToolhelp32Snapshot`)? | **High** — mimics IAT-evasion techniques used by malware. |
| `PAGE_EXECUTE_READWRITE` (RWX) | Used with `VirtualAlloc` or `VirtualProtect`? Does code write raw x64 opcodes (`put({0x48, ...})`) into memory at runtime? | **High** — resembles shellcode allocation and inline hooking. |
| `SuspendThread` + `GetThreadContext` | Used to inspect `RIP` while patching code bytes? | **High** — common in both inline hook engines and process injection. |
| `CreateProcessW` with `CREATE_NO_WINDOW \| CREATE_SUSPENDED \| EXTENDED_STARTUPINFO_PRESENT` | Used purely to attach a Job Object and run a local helper, or something else? | **High** — flag combination overlaps with process hollowing. |
| DLL copy-and-load (`CopyFileW` + `LoadLibraryW` + `GetProcAddress`) | Hot-reload loader copying a DLL to a temp/timestamped name before loading? | **Medium–High** — mimics dropper staging behavior. |
| Download → extract → execute (`ZipFile.ExtractToDirectory`, `ProcessStartInfo` with `CreateNoWindow`) | Are URLs fixed HTTPS with pinned SHA-256 checks and explicit user trigger? | **Medium–High** — attracts behavioral/ML scrutiny even when legitimate. |
| Environment probes (`wine_get_version`, debugger checks) | Legitimate compatibility fallback or anti-analysis gate? | **Low** alone; contributes to cumulative score. |

---

## Step 4: Inspect Built Artifacts and Signatures

If a build output folder exists (e.g., `build\`), check file sizes, PDB presence, and Authenticode signatures:

```powershell
if (Test-Path build) {
  Get-ChildItem build -File |
    Where-Object { $_.Extension -match '\.(exe|dll|asi|bin|pdb)$' } |
    Select-Object Name, Length, LastWriteTime |
    Format-Table -AutoSize

  $bins = Get-ChildItem build -File |
    Where-Object { $_.Extension -match '\.(exe|dll|asi|bin)$' } |
    Select-Object -ExpandProperty FullName

  if ($bins) {
    Get-AuthenticodeSignature $bins |
      Select-Object @{n='File';e={Split-Path $_.Path -Leaf}}, Status |
      Format-Table -AutoSize
  }
}
```

Confirm:
- Whether outputs are `NotSigned` or signed with a valid certificate.
- Whether third-party bundled binaries (e.g., upstream plugin host SDKs/runners) are present and lack verified provenance.

---

## Step 5: Report Findings and Recommend Legitimate Improvements

Structure the report clearly with clickable file/line links:

1. **Direct verdict on obfuscation:** State explicitly whether actual code obfuscation was found (e.g., string encryption, packers, anti-debugging) vs. legitimate patterns that resemble it.
2. **Specific heuristic triggers found:** List each verified pattern with file path, line range, what it actually does, and why Defender/AV heuristics care.
3. **Binary & build characteristics:** Report signing status, extensions, CRT linkage (`/MT` vs `/MD`), and version/manifest coverage.
4. **Actionable, legitimate remediation:**
   - **Code hygiene:**
     - Switch runtime hook stubs from `PAGE_EXECUTE_READWRITE` (RWX) to **W^X** (`PAGE_READWRITE` → write → `VirtualProtect` to `PAGE_EXECUTE_READ` + `FlushInstructionCache`).
     - Replace dynamic `ntdll!Nt*` lookups with documented Win32 APIs (e.g., `CreateToolhelp32Snapshot`) where feasible.
     - Prefer a host framework's own hook API or a well-known open-source hooking library (e.g., MinHook / Microsoft Detours) over hand-rolled opcode stubs.
     - Avoid `CREATE_SUSPENDED` unless strictly required; document why any helper process uses it.
     - Gate hot-reload DLL copy-and-load (`live_<tick>.dll`) behind a dev/opt-in flag if release builds can load the DLL directly.
   - **Trust & reputation (highest real-world impact):**
     - **Authenticode-sign releases** (e.g., SignPath Foundation for eligible OSS projects, Azure Trusted Signing, or a standard code-signing certificate).
     - Keep `VERSIONINFO`, `asInvoker` manifests, and C# assembly attributes accurate and synced to the release version.
     - **Submit false positives** to the Microsoft Security Intelligence file submission portal with the flagged file hash, public source repo link, and release context.
     - Publish reproducible CI builds (e.g., GitHub Actions) with SHA-256 checksums and pinned/verified upstream hashes for any third-party runtime bundles.
     - Consider `/MD` (dynamic CRT) if accepting the VC++ Redistributable dependency is acceptable.
     - Never advise users to disable antivirus globally.

## Validation

Before finishing the audit:
- Verify every cited file path, line number, API name, and signature status came directly from tool output in this session.
- Confirm no source files were modified unless the user explicitly asked for refactoring.
- Confirm all recommendations strictly improve transparency and legitimacy rather than evading detection.
