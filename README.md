# Clean-Shaven Jason

Give Jason Duval a fresh shave in *Grand Theft Auto VI* while keeping the haircut you picked. This free VISE plugin removes supported mustache and beard pieces in offline Story Mode. It leaves his eyebrows, hair color, skin detail and clothes alone.

**Windows 10/11 x64** · **VODKA 0.7.5** · **Series X 1.0.2.1** · **VISE 0.6.0**

[**Download the Windows beta ZIP**](https://github.com/Trauma-Mama/clean-shaven-jason/releases/download/v0.1.0-beta.1/Clean-Shaven-Jason-v0.1.0-beta.1-Windows-x64.zip) · [SHA-256](https://github.com/Trauma-Mama/clean-shaven-jason/releases/download/v0.1.0-beta.1/SHA256SUMS.txt) · [Release notes](https://github.com/Trauma-Mama/clean-shaven-jason/releases/tag/v0.1.0-beta.1)

| Before · Chevron Mustache | After · Clean-Shaven Jason |
| :---: | :---: |
| [![Jason wearing the Chevron Mustache in daylight](docs/screenshots/before.jpg)](docs/screenshots/before.jpg) | [![Jason after shaving, with his Crew Cut and natural skin detail](docs/screenshots/after.jpg)](docs/screenshots/after.jpg) |

*Select either image for the original 1440p capture. Both were taken in the same Story Mode session with a separate test camera. Jason moves slightly while idle.*

> [!IMPORTANT]
> **Keep a separate manual save before installing or changing Jason's appearance.** Changing his haircut while shaved can save the shave too. Turning the plugin off stops future shaves. It cannot undo a saved change.
>
> This beta recognizes [two specific VODKA builds](docs/compatibility.md). Check yours before installing.

## Install in two files

1. Close the game and **back up your story saves**. Keep a copy outside your active save folder.
2. If you need [VISE 0.6.0](https://github.com/letilav0/VISE/releases/tag/v0.6.0), install the Windows runner bundle beside the `vodka.exe` you use. Choose **None** for the trainer if you only want the shave.
3. Extract the mod ZIP. Copy `CleanShavenJason.asi` and `CleanShavenJason.ini` from its `plugins` folder into your VISE plugins folder.
4. Load Story Mode and give Jason a few seconds to settle into the scene. The shave happens automatically. Check it in daylight or at a mirror.

[Step-by-step setup and checksum check](docs/installation.md) · [Troubleshooting](docs/troubleshooting.md) · [Report a problem or request another build](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new/choose)

## What changes in the game?

The plugin waits for a stable Jason model. It removes only pieces in the beard, alternate beard and proxy beard categories. It checks the result and watches for facial hair returning after a load or outfit change. When playing as Lucia, only a separately identified Jason can qualify.

- A soft shadow can remain on his upper lip or jaw. The separate stubble layer, skin texture and tint layers stay in place.
- The plugin pauses during character switches, fades and detected cutscenes. Cinematics and mission outfits can use their own character models.
- An open mirror can keep showing the selected beard. Check Jason in free roam. This beta adds no menu entries or regrowth timer.
- The plugin runs inside VISE. It has no menu, hotkey, telemetry, network service or separate background app.

### How do I bring his facial hair back?

Close the game. Set `Enabled=0` in the INI or remove just the two plugin files. Restart and reload your save. Leave VISE and your other mods in place.

The plugin never opens your save files. **GTA VI can save the way Jason looks.** When we kept the Crew Cut, the Chevron Mustache returned on reload with shaving disabled. When we switched to a Buzz Cut at the mirror, the shaved face persisted after reload. The mustache stayed in the wardrobe. Keep your current progress in another slot before loading an earlier manual save. [Recovery steps](docs/troubleshooting.md#i-want-my-previous-style-back).

### Can I change how it works?

Edit `CleanShavenJason.ini` beside the ASI. The supplied defaults suit normal play.

| Option | Default | Effect |
| --- | --- | --- |
| `Enabled` | `1` | Use `0` to stop future removals. |
| `PreviewOnly` | `0` | Use `1` to check the model without removing anything. |
| `Diagnostics` | `0` | Use `1` for more detail in the local `vise.log`. |
| `PollMs` | `300` | Time between checks in milliseconds, limited to 200–2000. |

### Will it affect frame rate?

The plugin checks about three times a second. We saw one removal per initial shave and no repeated rebuilds while standing still. In two short tests on an RTX 4080, averages were 1.1 and 1.9 FPS lower with monitoring on. No measured frame exceeded 37 ms. The tests were too short to isolate the cause or predict performance during missions. [See the measurements and limits](docs/compatibility.md#frame-times).

### What if VODKA updates?

The plugin recognizes two exact executable hashes. A new or rebuilt executable can leave the plugin inactive even when the version number looks familiar. [Compare your hash](docs/compatibility.md) and [request compatibility](https://github.com/Trauma-Mama/clean-shaven-jason/issues/new?template=03-compatibility.yml) if needed.

## Source and credits

[Build and test from source](CONTRIBUTING.md) · [Changelog](CHANGELOG.md) · [MIT license](LICENSE) · [Third-party notices](THIRD-PARTY-NOTICES.txt)

- **Trauma-Mama** — concept, visual direction, testing and release management.
- **OpenAI Codex** — AI-assisted research, C++ development, debugging and tests.
- **[VISE](https://github.com/letilav0/VISE) and [Kerosene](https://github.com/ACDevkit/Kerosene) contributors** — plugin framework and character appearance research.

An unofficial, noncommercial fan project for offline single-player use. No affiliation with or endorsement by Rockstar Games or Take-Two Interactive. The mod package contains no game assets, runner or VISE runtime.
