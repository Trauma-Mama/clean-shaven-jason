# Build and test

Use 64-bit Windows, Visual Studio 2022 with Desktop development with C++, CMake 3.24 or newer and PowerShell 7.2 or newer. From the repository root run

```powershell
pwsh -NoProfile -File .\Build.ps1
```

The script downloads the pinned VISE 0.6.0 developer SDK, verifies its SHA-256, builds Release, runs CTest and validates the six-file Windows archive. To build offline pass `-SdkArchive` and the path of the matching SDK ZIP. The output is in `dist`. The tests use a simulated host and require no game files.

## Checking a new runner

1. Record the runner’s public origin, version, SHA-256, VISE release and game build. Compare the [supported builds](docs/compatibility.md) first.
2. Check that VISE still provides the same tick, input, overlay and save APIs. Check the game build and appearance layout. A matching version string alone is insufficient.
3. In a private development copy, test a candidate hash only after reviewing compatibility. Retain the existing identity and game checks. Run both test suites. Never ship a wildcard or disable validation.
4. On a backed-up offline test profile, load an unmarked save as Jason. Confirm no automatic change. At the supported mirror hold X, verify the haircut and other components, exit, save and fully restart. Verify one restore if the game loaded the old beard.
5. Browse and cancel without losing the shave. Apply another available style, save and fully restart. Confirm the chosen beard remains through another autosave. Check a second slot independently, the keyboard control and a manual save if available.
6. Compare the packaged ASI to the live-tested build. Record the scope of the tests in the compatibility table. Keep untested combinations explicit.

## Reports and changes

Use the [issue forms](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new/choose). Share concise steps, versions and redacted output. Leave out game assets, binaries, saves, profile data, crash dumps and private paths. Keep patches focused and include a regression test when possible. Respect the [license](LICENSE) and [notices](THIRD-PARTY-NOTICES.txt).
