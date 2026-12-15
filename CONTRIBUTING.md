# Contributing

[Search existing reports](https://github.com/Trauma-Mama/clean-shaven-jason/issues) before opening a new one. A repeatable test case, a clear installer correction or a compatibility report is welcome. Please use the [issue forms](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new/choose) and keep personal data, saves, game files and full logs private.

## Build and test locally

Use Windows x64, PowerShell 7.2 or newer, CMake 3.24 or newer, Visual Studio 2022 with the MSVC x64 C++ build tools, and a Windows SDK. Run the following at the root of a clean checkout.

```powershell
.\Build.ps1
```

The script checks the pinned SDK archive, builds the plugin, runs CTest and stages the ZIP and checksum file in `dist`. For an offline build, download the Windows developer SDK archive from [VISE 0.6.0](https://github.com/letilav0/VISE/releases/tag/v0.6.0) ahead of time. Pass its local path to the build.

```powershell
.\Build.ps1 -SdkArchive .\VISE-Developer-SDK-0.6.0-windows-x64.zip
```

## Before submitting

- Keep changes focused. Explain the player-visible effect, any compatibility assumptions and the checks you ran. Distinguish simulated tests from live game observations.
- Add a regression case for changed behavior. Keep identity, model and compatibility checks intact. Preserve haircuts, tint layers, unrelated appearance pieces and other characters.
- For live checks, use an isolated offline runner and a backup save. Test the packaged plugin, compare the same scene before and after, then disable it and reload. Check for unintended changes after the next autosave.
- For a proposed runner build, include its public source or release URL, version and executable SHA-256. Confirm the actual appearance and rollback behavior before proposing a change to supported builds.
- Keep the public package limited to the two plugin files and project documentation. Exclude game assets, SDK binaries, test tools and private files from commits. Credit and license any third-party material you use.
- Open a pull request with a short summary, test results and remaining limitations. Include only screenshots you can share, with personal details removed.
