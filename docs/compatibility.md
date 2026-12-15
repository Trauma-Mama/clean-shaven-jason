# Supported builds and test results

This Windows x64 alpha needs GTA VI Series X **1.0.2.1**, VISE **0.6.0** with HUD, keyboard and story-save support, and an exact executable match. Only the first home’s bathroom mirror has been calibrated.

| VODKA 0.7.5 build | Executable SHA-256 | Evidence |
| --- | --- | --- |
| Americas Launcher | `4F83A0EDE5CAF7FC022D705E5DD2AB1C8E8C3CE5850FE471EC20A373B245A629` | Mirror, controller, autosave and two restarts passed |
| Official Windows ZIP | `515E2AF1BBC04FD883DA3E09D1CADDBEEA08D98D00512F2847443D778A55262D` | Earlier beard removal test only. Mirror persistence needs live verification |

## How to check an update

Run this in PowerShell in the active runner folder. It only reads the executable and compares its hash locally.

```powershell
$hash = (Get-FileHash -LiteralPath .\vodka.exe -Algorithm SHA256 -ErrorAction Stop).Hash
switch ($hash) {
    '4F83A0EDE5CAF7FC022D705E5DD2AB1C8E8C3CE5850FE471EC20A373B245A629' { 'Americas build. Live mirror and autosave tests passed.' }
    '515E2AF1BBC04FD883DA3E09D1CADDBEEA08D98D00512F2847443D778A55262D' { 'Official build. Earlier appearance test only.' }
    default { "Unrecognized build. The plugin will stay inactive. SHA-256 $hash" }
}
```

An update or local rebuild can change the hash. If yours is missing, [send the executable hash and public build link](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new?template=03-compatibility.yml). Keep binaries, saves and account details private. The [maintainer checklist](../CONTRIBUTING.md#checking-a-new-runner) covers future builds.

## What worked in the live test

In a separate offline profile we started with Buzz Cut and 5 O’Clock Shadow. We held X at Jason’s mirror, backed out and waited for an autosave.

| Action | Result |
| --- | --- |
| Restart and load the saved game | The game loaded its original beard. One automatic shave removed it. All 40 other appearance components matched. |
| Back out of the equipped facial hair tile | The save kept Clean Shaven enabled. |
| Apply Heavy Growth, exit and save | The plugin released the preference. Only the beard changed from the original appearance. |
| Restart again and wait for a fresh save | Heavy Growth and the Buzz Cut remained. The plugin issued no shave request. |

The controller and autosave path were exercised live. Manual-save persistence, the keyboard hold in gameplay, other mirrors, and every combination of style, mission, camera and appearance mods have not had the same live check. Other characters, a separate stubble layer, skin tones and shadows are outside the shave action.

[Setup](installation.md) · [Help](troubleshooting.md) · [Home](../README.md)
