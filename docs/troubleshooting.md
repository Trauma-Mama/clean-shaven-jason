# Troubleshooting

If Jason looks wrong or a crash starts after installation, close the game and move both Clean-Shaven Jason files outside the VISE plugin folder. Restart and check the same save. Keep the original backup. This helps separate a plugin issue from a game, runner or VISE issue.

## Nothing happens

1. Check that the `vodka.exe` you launched matches the [compatibility table](compatibility.md). An update or local rebuild can change its hash.
2. Look for a current `vise.log` beside that executable. If it is missing, verify [VISE setup](installation.md) on the active runner first.
3. Search the log for `CleanShavenJason.asi` and `CSJ`. If neither appears, check the VISE plugin directory, including any custom `plugins_dir`. Avoid duplicates and check for an accidental `plugins\plugins` subfolder.
4. Verify that `CleanShavenJason.ini` sits beside the ASI and has `Enabled=1` and `PreviewOnly=0`. In File Explorer, show file extensions to rule out a hidden `.txt` suffix.
5. Load into ordinary gameplay with Jason. Allow a few seconds for his appearance to settle. Check again after leaving a cutscene or character switch.

## How to check the log

For extra detail, set `Diagnostics=1` in the plugin INI, restart, then reproduce the issue once. Restore `Diagnostics=0` when finished. In PowerShell opened beside `vise.log`, this read-only command narrows the output.

```powershell
Select-String -LiteralPath .\vise.log -Pattern 'CSJ|CleanShavenJason'
```

| What you see | Next step |
| --- | --- |
| Inactive or unsupported build | Compare your executable hash, game build and VISE version with the compatibility table. |
| Waiting or rejected identity | Return to free roam with the original Jason model and let loading finish. |
| Preview or disabled | Check the INI settings in the active plugin folder. |
| Zero beard pieces but a dark upper lip | A natural shadow can remain. Check in daylight for actual strands or a solid mustache. |
| Stopped after repeated changes or a failed appearance check | Exit the game. Test with other appearance mods disabled on a backup profile and restart. Report a repeatable conflict. |

## The beard returns, or another haircut appears

Some cinematics use their own models. Check the same area in free roam. When reporting, mention whether the change followed a haircut, an outfit change, a mission or a character switch. The plugin should leave haircuts alone. If unrelated parts change, disable it and keep your original save backup.

## I want my previous style back

Disable the plugin and restart the game before loading the save. Changing a setting alone may leave the current model shaved until the next load. The game can temporarily mark a facial style unequipped. Check the face and then the next normal save. If it still looks wrong, preserve the backup and report the discrepancy.

## I notice a hitch

Compare the same saved scene and camera angle after loading has settled, once with shaving disabled and once enabled. Keep graphics settings and frame generation unchanged. Record whether the hitch happens once at load, during an outfit change or repeatedly while standing still. Frame-time readings help if available.

## Reporting a problem

[Choose the closest issue form](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new/choose). Include the plugin, runner, VISE and game versions, what you did and what changed. A few relevant, redacted log lines are enough. Reports are public. Remove names, personal paths, account identifiers and any other private information. Keep saves, full logs, crash dumps, game files and account details off the issue tracker.
