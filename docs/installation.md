# Install Clean-Shaven Jason

Use the Windows x64 beta for **offline Story Mode**. Start with a working copy of GTA VI Series X 1.0.2.1 and a compatible VODKA 0.7.5 runner. This plugin acts on Jason's visible facial hair. He can still have a natural shadow under some lighting.

## 1. Find your runner

Make a separate manual save, close the game and back up your story saves. Keep that copy outside the active folder. Take another manual save before changing Jason's look at a mirror. A haircut can save the shaved face along with the new hair.

Locate the folder containing the `vodka.exe` that actually starts the game. If you use Americas Launcher, follow its selected VODKA build to the executable. The folder may end in `target\release`. The launcher itself can live somewhere else.

Two copies of VODKA with the same version can have different executable hashes. In PowerShell, opened in the folder with `vodka.exe`, run the following read-only check.

```powershell
(Get-FileHash -Algorithm SHA256 -LiteralPath .\vodka.exe).Hash
```

Compare the result with [the compatibility table](compatibility.md). If it doesn't match, you can [request support for that build](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new/choose).

## 2. Set up VISE

Skip this step if VISE 0.6.0 already works with that specific runner.

1. Download `VISE-Runner-Bundle-0.6.0-windows-x64.zip` from the [official VISE release](https://github.com/letilav0/VISE/releases/tag/v0.6.0).
2. Extract the bundle separately, run `Install-VISE.cmd`, and select the folder with `vodka.exe`. Choose **None** in the trainer picker if you only want the shave.
3. Start Story Mode once to check VISE, then close the game. Look for a fresh `vise.log` alongside `vodka.exe`.

## 3. Install the two plugin files

Download the Windows x64 ZIP and `SHA256SUMS.txt` from [Clean-Shaven Jason releases](https://github.com/Trauma-Mama/clean-shaven-jason/releases). For the first beta, check the downloaded ZIP by opening PowerShell in its folder and comparing the result below to its line in the checksum file.

```powershell
(Get-FileHash -Algorithm SHA256 -LiteralPath .\Clean-Shaven-Jason-v0.1.0-beta.1-Windows-x64.zip).Hash
```

If the values differ, discard that copy and download the archive again. Otherwise, extract it to a temporary folder. Copy **both** files from the archive's `plugins` folder together into your active VISE plugin directory.

```text
vodka.exe
vise.ini
plugins/
  CleanShavenJason.asi
  CleanShavenJason.ini
```

That layout shows the default location. A custom `plugins_dir` in `vise.ini` takes precedence. Check that both files sit together in that directory, one level above any `.disabled` folder. Avoid putting a second `plugins` directory inside the first.

## 4. Check Jason in free roam

Launch normally and load a save. Once gameplay settles, look at Jason in a mirror or close-up. There is no hotkey. The plugin waits for a stable character and avoids initiating changes during cutscenes or switches.

### Settings

Edit `CleanShavenJason.ini` alongside the plugin. Keep the `[CleanShavenJason]` heading. To compare appearances, restart and reload the same save after a change.

| Setting | Default | What it does |
| --- | --- | --- |
| `Enabled` | `1` | Set to `0` to stop automatic shaving. |
| `PreviewOnly` | `0` | Set to `1` to observe without removing hair. Use with diagnostics to inspect the result. |
| `Diagnostics` | `0` | Set to `1` for extra messages in `vise.log`. |
| `PollMs` | `300` | Milliseconds between checks. The plugin limits the interval to 200–2000 ms. |

### Updating or removing the plugin

Close the game. For an update, back up the old pair outside the plugin directory, install the new pair and reapply any desired settings. For removal, delete **only** `CleanShavenJason.asi` and `CleanShavenJason.ini`. Keep VISE, its configuration and other mods intact. Restart and reload your save.

Turning the plugin off stops it from shaving Jason again. GTA VI may still have saved the shave. In our original Crew Cut test, the Chevron Mustache returned when we reloaded with the plugin off. After a haircut change at the mirror, the Buzz Cut and the shave both persisted. [How to get the previous style back](troubleshooting.md#i-want-my-previous-style-back).

[Help with common problems](troubleshooting.md) · [Supported builds](compatibility.md)
