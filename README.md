# adbinfo

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/CMake-3.10%2B-064F8C.svg)](https://cmake.org/)
[![Platform](https://img.shields.io/badge/Platform-Linux-2ea44f.svg)](#requirements)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](#license)

## Demo

![adbinfo --all demo](demo/Screenshot.png)

`adbinfo` is a focused CLI wrapper around ADB for one job: query device info and print it in a clean structure.

It is built for fast post-flash verification:
- read key build properties
- compare expected build vs actual build
- return script-friendly exit codes

## Why I Built This

I built this in week 1 of my automotive IVI internship. During flashing and validation, I was manually running `getprop` commands on real dashboard hardware and visually checking build details each time. This tool turned that repetitive manual verification into a single structured command with a scriptable pass/fail check.

## What It Does

- Runs ADB commands from C++ (`popen`)
- Prints structured device/build metadata (`--all`)
- Fetches any single property (`--prop`)
- Shows all build-related properties (`--build-props`)
- Verifies build ID against expected value (`--verify-build`)
- Writes properties when supported (`--setprop`)

## Project Structure

```text
main.cpp      -> CLI parsing, flow control, output formatting
adb_utils.*   -> ADB command execution + helper wrappers
adb binary    -> external dependency (already installed on host)
```

## Requirements

- Linux/macOS shell environment
- `adb` installed and available in `PATH`
- At least one Android device connected (`adb devices`)
- CMake 3.10+ and a C++17 compiler

## Build

```bash
cmake -S . -B build
cmake --build build
```

Binary will be available at:

```text
./build/adbinfo
```

## Quick Interactive Walkthrough

> Tip: Keep one terminal tab for `adb logcat` and one for `adbinfo` during validation.  
> It helps correlate flash events with final property state.

### 1. Show help

```bash
./build/adbinfo --help
```

### 2. Print full structured report

```bash
./build/adbinfo --all
```

This prints sections like:
- `Device`
- `Android Build`
- `Build Tags`
- `Fingerprints`

### Real Device Example (`--all`)

```text
[Device]
Brand                       : Redmi
Model                       : M2101K7BI
Device                      : secret
Board Platform              : mt6785
Build Type                  : user

[Android Build]
Android Version             : 13
SDK                         : 33
Build ID                    : TP1A.220624.014
Display ID                  : TP1A.220624.014
Incremental                 : V14.0.11.0.TKLINXM
Build Date                  : Wed Aug 21 02:21:47 UTC 2024
Security Patch              : 2024-07-01
Description                 : missi_phoneext4_global-user 13 TP1A.220624.014 V14.0.11.0.TKLINXM release-keys

[Build Tags]
ro.build.tags               : release-keys
ro.system.build.tags        : release-keys
ro.vendor.build.tags        : release-keys
ro.product.build.tags       : release-keys

[Fingerprints]
ro.build.fingerprint        : Redmi/secret_in/secret:13/TP1A.220624.014/V14.0.11.0.TKLINXM:user/release-keys
ro.system.build.fingerprint : Xiaomi/missi/missi:13/TP1A.220624.014/V14.0.11.0.TKLINXM:user/release-keys
ro.vendor.build.fingerprint : Redmi/secret_in/secret:12/SP1A.210812.016/V14.0.11.0.TKLINXM:user/release-keys
ro.product.build.fingerprint: Xiaomi/miproduct_rosemary_in/missi:13/TP1A.220624.014/V14.0.11.0.TKLINXM:user/release-keys
```

### 3. Get one property

```bash
./build/adbinfo --prop ro.build.version.release
```

### 4. Show build-focused raw list (equivalent to manual grep flow)

```bash
./build/adbinfo --build-props
```

Equivalent manual command:

```bash
adb shell getprop | grep -i build
```

### 5. Verify downloaded build against device

```bash
./build/adbinfo --verify-build TP1A.220624.014
```

Behavior:
- match -> prints `Build verified: ...`, exits `0`
- mismatch -> prints mismatch details, exits `1`

Check exit status:

```bash
echo $?
```

Negative-path test:

```bash
./build/adbinfo --verify-build WRONG_BUILD
echo $?
```

### 6. Set a property (if device policy allows)

```bash
./build/adbinfo --setprop debug.adbinfo.test 12345
```

Then confirm:

```bash
./build/adbinfo --prop debug.adbinfo.test
```

## Command Reference

```text
adbinfo --all
adbinfo --prop <property>
adbinfo --build-tags
adbinfo --build-props
adbinfo --setprop <property> <value>
adbinfo --verify-build <expected_build>
```

## Verification Matrix (Fast Checks)

| Check | Command | Pass Condition |
|---|---|---|
| Device connected | `adb devices` | Device listed as `device` |
| Core build match | `./build/adbinfo --verify-build <id>` | Exit code `0` |
| Tags consistency | `./build/adbinfo --build-tags` | all expected (`release-keys` / required tag) |
| Full build snapshot | `./build/adbinfo --all` | values match release notes |
| Deep build audit | `./build/adbinfo --build-props` | expected partition/build lineage |

## Property Cheat Sheet

| Property | Meaning |
|---|---|
| `ro.build.display.id` | Human-facing build identifier (used by `--verify-build`) |
| `ro.build.version.incremental` | OEM incremental/release train value |
| `ro.build.fingerprint` | Primary system fingerprint |
| `ro.vendor.build.fingerprint` | Vendor partition fingerprint |
| `ro.build.tags` | Build signing tags (`release-keys`, `test-keys`) |
| `ro.build.version.security_patch` | Android security patch level |

## Decision Flow

```text
Start
  |
  +--> adbinfo --all
          |
          +--> Build ID matches expected?
                 |
                 +--> Yes --> verify-build <expected> --> exit 0 --> PASS
                 |
                 +--> No  --> build-props --> compare partition values --> FAIL/Investigate
```

## Copy-Paste Recipes

Release validation bundle:

```bash
./build/adbinfo --all
./build/adbinfo --verify-build TP1A.220624.014
./build/adbinfo --build-tags
```

Single-line CI-friendly gate:

```bash
./build/adbinfo --verify-build TP1A.220624.014 && echo "PASS" || echo "FAIL"
```

Dump build props to artifact:

```bash
./build/adbinfo --build-props > build_props_snapshot.txt
```

## Flash + Verify Workflow

Use this sequence after flashing:

1. Ensure device is online
   ```bash
   adb devices
   ```
2. Capture complete build snapshot
   ```bash
   ./build/adbinfo --all
   ```
3. Verify target build ID
   ```bash
   ./build/adbinfo --verify-build <downloaded_build_id>
   ```
4. For deeper audit, inspect full build props
   ```bash
   ./build/adbinfo --build-props
   ```

## Troubleshooting

- `Error: No connected Android device found.`
  - Check cable, USB mode, authorization prompt, and `adb devices`.

- `Failed to set property or verify value`
  - Some properties are read-only or restricted by SELinux/device policy.

- Empty/partial property values
  - Property may not exist on that specific ROM/device partition.

## Notes

- `--verify-build` currently compares against `ro.build.display.id`.
- `--all` is optimized for readability, while `--build-props` is optimized for full low-level visibility.

## Planned / Coming Soon

- Multi-device targeting (`--serial <device_id>`) for lab setups.
- JSON output mode (`--json`) for CI pipelines and dashboard ingestion.

## License

MIT
