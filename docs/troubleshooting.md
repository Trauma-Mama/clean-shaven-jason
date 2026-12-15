# Troubleshooting

### I can’t see the row

Check the [executable hash](compatibility.md) first, especially after updates. Look for `MirrorShave.asi` and `Mirror: loaded` in the current `vise.log`. The active folder can change when you switch runners. Use the bathroom mirror in Jason’s first home as Jason. Keep the game focused, close other overlays and use the main mirror menu. Custom cameras, field of view and other properties can prevent a match.

### Clicking the row selects something else

The row uses VISE’s overlay. The original menu still handles clicks. Release the controls, then hold only **X** on the controller or **Z** on the keyboard for about one second.

### The mirror still shows stubble

Leave the mirror completely and reopen it. The reflection can cache a previous face. Skin texture, lighting and a separate stubble layer can remain. On reload, allow gameplay to resume before judging the result.

### I want my previous style back

The game may still put its checkmark on the old tile. Select and apply another available style first, then select the style you want, leave the mirror and save. Backing out without applying a change keeps the shave enabled. A haircut can also save an appearance change. If necessary, keep recent progress in another slot and restore the earlier manual save.

### It didn’t stick after a reload

Wait for **Shaved** and then for the game to finish saving. Reload that same save with the plugin enabled. Each save carries its own setting. In `vise.log`, `staged` means the change is waiting for a normal save. Check for `save blob installed`. The setting travels with the complete container. Older builds left no marker.

### The row says Save unavailable or Check after exit

Stop trying to shave, exit the mirror, and check the active VISE version and log. Keep your separate manual save. Avoid mixing this plugin with the older automatic version or other appearance mods when diagnosing conflicts.

[Open an issue](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new/choose) with the runner hash, version, in-game style and a few relevant redacted lines. Keep personal paths, full logs, game files and saves private.
