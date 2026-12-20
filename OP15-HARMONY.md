# Machlator Harmony Test 2

**Device result, December 20, 2026.** A OnePlus 15 tester confirmed in-game controller support with GoldenController in Escape from Duckov after Test 2. Test 1 crashed on activation. The player appeared off-center in Test 2. Cursor-driven camera pan is a hypothesis. Individual actions, other devices and other Harmony mods still need testing.

This is an experimental fork of [Machlator 0.5.20](https://github.com/K1rAQu/Machlator/commit/3588441c0304f3b70b56ce7be57f9183a638c22f). The [Test 2 source commit](https://github.com/mrchimpy/Machlator/commit/9360264222a0a62244ae6edeff4a46ad82cc3202) contains both runtime changes. The local build commit b42794f and that GitHub commit have the same Git tree, 710dbaa6079eafc0735120d1642d7cd19389c76f.

## Install and test

1. Export a backup from your regular Machlator installation. Install the ARM64 APK or extract it from the ZIP. The test package is `com.K1rAQu.Machlator.harmonytest` (version 0.5.20-harmony2, code 422). It updates the signed Test 1 app and can coexist with stock Machlator. The installations have separate private settings. Game files in shared storage and Steam Cloud saves can still overlap.
2. Add your own game folder. For an isolated test, turn off Steam Cloud saves in the test app before launching and use a spare save slot. Keep the same Steam launch mode when comparing builds. If local mods do not activate at startup, try Start with Steam with the Steam client installed.
3. Enable only [GoldenController](https://steamcommunity.com/sharedfiles/filedetails/?id=3742900289) and restart. Use its bundled Harmony. In the test app's active GoldenController/Settings.json, set `Perf.ApplyHarmonyPatches` to true and `Perf.ApplyGamepadBindings` to false. The game log's “Loaded config from” entry identifies the active path.
4. Check the title prompt, menus, movement, right-stick aim, firing and reloading. Rotate the right stick and release it, noting whether the camera offset follows the aim direction. Record each result separately.
5. Look in the game's Logs tab for `OP15 mach_vm_region_recurse result=0 words=12`, `OP15 T2 MonoMod`, `JIT copy complete`, `Harmony patches applied` or `OnAfterSetup failed`. A successful lookup alone cannot establish successful patching. Remove private paths and account details before sharing logs publicly.
6. To roll back, return to the regular app. Export any test saves you want to keep before uninstalling the test package.

## Why there are two changes

- **Region lookup.** MonoMod's GetLocalRegionInfo failed because the original mach_vm_region_recurse stub always returned KERN_INVALID_ADDRESS. [The local query](runtime/darwin/vm_region.hpp) reads /proc/self/maps, reports a flat mapping containing or following the requested address, and honors the caller's word count. It approximates maximum permissions with current permissions and leaves unsupported accounting fields zero. Test 1 returned the expected 12-word record.
- **JIT copy.** Test 1 then hit SIGILL in mm-exhelper at offset 0x9ec, 40 bytes into mmch_jit_memcpy. That position matches an Apple-specific register read in the Harmony 2.4.1 net472 ARM64 helper. [The symbol lookup](runtime/darwin/darwin_sysctl_env.cpp) redirects this single export on matching helper images to [a copy routine](runtime/darwin/darwin_memory.cpp) that uses Machlator's tracked JIT state, copies the bytes, clears the instruction cache and restores the previous state. The lookup is scoped by helper basename and export, not by game. Other versions or helper names may behave differently.

## Build and verify

Follow the [upstream prerequisites](README.md). From the repository root run

```sh
python tools/build_apk.py --op15 --keep-version
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined tests/test_darwin/op15_region.cpp -o /tmp/test_region
/tmp/test_region
```

Use `work/Machlator-op15.apk`. Check the packaged manifest with aapt2 for the test version, since the build summary reports the base version. Local builds generate their own signing key and cannot update an installation signed with another key.

| Test 2 artifact | SHA-256 |
| --- | --- |
| APK | `4a1fdc569ba0bac45c65a94d7abd187b93cc9d0a7be4fc13d1f3799b5ac06f8c` |
| APK ZIP | `1c9f009dcc7edbbd51d21f016336f245026e32b1ae9ea1023178ab223a5b5a70` |

The APK uses a test signing key. The packaged APK is distributed under GPL-3.0 as described in the [licensing section](README.md#licence). See [third-party notices](THIRD_PARTY_NOTICES.md) for components and sources. No game files are included.
