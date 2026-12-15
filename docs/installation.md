# Install Clean-Shaven Jason

**Keep a separate manual save and a full backup before testing.** Include the whole save folder. VISE stores the choice alongside the game data, so copying only the main data file loses it. Changing a haircut can also persist a change to Jason’s face.

## Check the runner

Close the game and open the folder containing the `vodka.exe` you launch. An Americas Launcher build can end in `sources\vodka\target\release`. Open PowerShell in that folder.

```powershell
(Get-FileHash -Algorithm SHA256 -LiteralPath .\vodka.exe).Hash
```

Compare the entire result with [the supported hashes](compatibility.md). If yours differs, keep your current runner and [request a compatibility check](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new?template=03-compatibility.yml).

## Set up VISE

Already using VISE 0.6.0 with this runner? Keep your working installation.

Otherwise use the [official VISE 0.6.0 Windows runner bundle](https://github.com/letilav0/VISE/releases/tag/v0.6.0), extract it separately and follow its installer instructions for the selected runner. Choose **None** for the trainer if you only want this mod. Keep the HUD, keyboard and story-save features enabled. Verify VISE starts by checking for a recent `vise.log` beside the runner, then close the game.

## Copy the plugin

1. Download [Clean-Shaven-Jason-Mirror-v0.2.0-alpha.2-Windows-x64.zip](https://github.com/Trauma-Mama/clean-shaven-jason/releases/download/v0.2.0-alpha.2/Clean-Shaven-Jason-Mirror-v0.2.0-alpha.2-Windows-x64.zip) and [SHA256SUMS.txt](https://github.com/Trauma-Mama/clean-shaven-jason/releases/download/v0.2.0-alpha.2/SHA256SUMS.txt). The source archives are for developers.
2. In the download folder, compare this result with the entry for the Windows ZIP. If it differs, discard the download.

   ```powershell
   (Get-FileHash -Algorithm SHA256 -LiteralPath .\Clean-Shaven-Jason-Mirror-v0.2.0-alpha.2-Windows-x64.zip).Hash
   ```

3. Move any previous `MirrorShave.asi`, `CleanShavenJason.asi` and its INI outside the plugin directory. Keep them as backups. Extract the new ZIP separately, then copy just **MirrorShave.asi** into the active plugins directory. Respect a custom `plugins_dir` in `vise.ini`.

```text
vodka.exe
vise.ini
plugins/
  MirrorShave.asi
```

Launch Story Mode normally and [use the mirror](../README.md#at-the-mirror). A shave from an older build needs one new selection and a completed save. Keep your game focused during the hold.

## Remove it

Apply a different beard and save if you want to return to a game style. Close the game and move only `MirrorShave.asi` out of the plugins directory. Leave VISE and other mods in place. A previous save with Clean Shaven enabled will remember the choice if you reinstall. [Recovery and troubleshooting](troubleshooting.md).
