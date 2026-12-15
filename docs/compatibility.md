# Compatibility and test coverage

**Clean-Shaven Jason v0.1.0-beta.1** targets offline Story Mode on Windows 10/11 x64, the Series X 1.0.2.1 game build and [VISE 0.6.0](https://github.com/letilav0/VISE/releases/tag/v0.6.0). Both VODKA 0.7.5 distributions below are in the beta's compatibility check. Live testing of the packaged beta is pending.

## Check the executable

Open PowerShell in the folder containing the `vodka.exe` that actually runs the game. Compare the full result to either row below. The ZIP, installer and launcher have their own unrelated hashes.

```powershell
(Get-FileHash -Algorithm SHA256 -LiteralPath .\vodka.exe).Hash
```

| VODKA 0.7.5 distribution | SHA-256 of `vodka.exe` |
| --- | --- |
| Americas Launcher build | `4F83A0EDE5CAF7FC022D705E5DD2AB1C8E8C3CE5850FE471EC20A373B245A629` |
| [Official Windows ZIP](https://github.com/skuza-oss/vodka/releases/tag/v0.7.5) | `515E2AF1BBC04FD883DA3E09D1CADDBEEA08D98D00512F2847443D778A55262D` |

For the installer edition, check the installed executable the same way. Locally compiled builds can differ even at the same version. Other hashes, later versions, Series S and other runners are outside this beta's scope.

If the runner is unknown, the plugin logs an inactive message in `vise.log` and skips the gameplay callback. It also checks the VISE interface, game image and appearance functions before it can change Jason. See [troubleshooting](troubleshooting.md) if the expected shave is missing.

## What we checked

| Check | Evidence |
| --- | --- |
| Physical installation and removal | The two plugin files were added to isolated minimal and standard VISE setups. After removal, all original file names and hashes matched. |
| Unsupported host | The packaged plugin logged an inactive result in the VISE offline test host. |
| Simulated gameplay | [Automated tests](../tests/mock.cpp) cover both runner hashes, mismatched game images, player and partner selection, pauses, alternate haircuts, clothing and hair preservation, preview mode and bounded retries. |
| Earlier prototype | A live Chevron Mustache test on the launcher build showed the shave in daylight and the original style after disable and reload. The next autosave restored the equipped flag. |
| Packaged beta in game | Pending for both runners. Current checks do not establish performance, character-switch behavior or save restoration in live play. |

The selection covers beard, alternate beard and proxy beard pieces. Some short styles use a separate stubble layer or skin shading and can remain visible. Tests with one facial style cannot establish the behavior of every style. Keep a backup of your own save.

[Installation](installation.md) · [Request a build check](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new?template=03-compatibility.yml) · [Project home](../README.md)
