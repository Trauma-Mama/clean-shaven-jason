# Compatibility and test coverage

**Clean-Shaven Jason v0.1.0-beta.1** targets offline Story Mode on Windows 10/11 x64, the Series X 1.0.2.1 game build and [VISE 0.6.0](https://github.com/letilav0/VISE/releases/tag/v0.6.0). The packaged beta ran in-game with both VODKA 0.7.5 executables below. Other builds with the same version can have different hashes.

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
| Official Windows ZIP | The four standard VISE plugins and Clean-Shaven Jason loaded together. On the original Jason model, one Chevron Mustache removal left the Crew Cut and all 40 other detected pieces intact. |
| Americas Launcher | The same downloaded mod ran as the sole VISE plugin without a trainer. It removed the same mustache and preserved the Crew Cut and the other 40 pieces. |
| Autosaves | On both setups, the first autosave kept all 37 saved appearance entries for Jason and all 32 for Lucia. The only equipment difference was the Chevron Mustache flag. |
| Disable and reload | On the official ZIP setup, the game loaded the new autosave with shaving off. The mustache returned. The next autosave matched the original 291 equipped entries. Read-only preview also recognized the restored mustache. |
| Buzz Cut at the mirror | After changing just the Crew Cut to a Buzz Cut while shaved, the new autosave kept the Buzz Cut and omitted the Chevron Mustache from Jason's saved appearance. His wardrobe still contained it. A disabled reload and another autosave confirmed the change. All 32 Lucia entries still matched the original save. |
| Mirror · Heavy Growth | The mirror marked Heavy Growth as applied. The plugin found one beard piece and removed it. The next model check showed zero, with the same 40 other pieces. The open mirror still displayed the beard and checkmark. Check the result in free roam. |
| Uninstall and relaunch | The official runner loaded Story Mode again with four stock VISE plugins and zero plugin load failures. The launcher copy retained all 228 original files and the official copy retained all 328. |

The selection covers beard, alternate beard and proxy beard pieces. Some short styles use a separate stubble layer or skin shading and can remain visible. Other beard styles, switching to Lucia and changing clothes still need live coverage. Saved Lucia entries matched and simulated switch and wardrobe tests passed. Keep a backup of your own save.

## Frame times

On an RTX 4080 at 2560 × 1440, with a 60 FPS cap and frame generation off, we compared monitoring on and off **after** the shave. We kept VISE and the ASI loaded, waited for startup compilation to finish, then measured about 30 seconds per state. The bathroom comparison ran off first. The daylight comparison used a separate camera plugin to keep the same framing and ran on first.

| Scene | Monitoring | FPS | Typical p95 | Typical p99 | Worst frame |
| --- | --- | ---: | ---: | ---: | ---: |
| Bathroom · official ZIP | Off | 45.10 | 27.50 ms | 29.85 ms | 34.1 ms |
| Bathroom · official ZIP | On | 43.97 | 28.65 ms | 31.35 ms | 36.4 ms |
| Balcony · Americas Launcher | Off | 50.03 | 25.90 ms | 28.75 ms | 30.4 ms |
| Balcony · Americas Launcher | On | 48.10 | 25.85 ms | 28.30 ms | 32.2 ms |

FPS uses total frames divided by elapsed time. The p95 and p99 columns are medians of six roughly five-second readings per state. Diagnostic logging was on in the bathroom monitoring sample. The balcony used default logging throughout. Idle animation and scene load varied. These short samples cannot establish a fixed FPS cost, measure the initial shave or predict hitches during travel. We saw no repeated removals during the samples.

[Installation](installation.md) · [Request a build check](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new?template=03-compatibility.yml) · [Project home](../README.md)
