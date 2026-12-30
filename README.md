<p align="center"><img src="icon0.png" width="128" alt=""></p>

<h1 align="center">ps5-surround-test</h1>

A surround sound test for a jailbroken PS5. Pick a speaker, press Cross, and **only that speaker** plays for one second. It shows at once whether every speaker works, is wired to the right place, and really gets its own sound.

It is a normal app with its own tile in the **Media** row.

![The test on a 7.1 system, playing the left side speaker](screenshots/ps5-7.1.png)

## Download

From the [latest release](https://github.com/cbsplinter/ps5-surround-test/releases/latest):

| File | For |
|---|---|
| `ps5-surround-test.pkg` | The PS5 app |
| `ps5-surround-test-windows.exe` | A bonus version for Windows, [see below](#bonus-windows-version) |

## Install on the PS5

You need a jailbroken PS5 that can install fake packages (kstuff running), and something to install them with. With [ShadowMount+](https://github.com/drakmor/ShadowMountPlus): open `http://<PS5 address>:10101` on a computer and install `ps5-surround-test.pkg` there. It is 3 MB.

Then open **Speaker Test** in the Media row:

![The Speaker Test tile in the Media row](screenshots/ps5-tile.png)

## Use

| Button | |
|---|---|
| D-pad or left stick | Choose a speaker |
| Cross | Play it for one second |
| Circle | Close |

The line at the bottom says what the PS5 is **really** sending, not only what is chosen in its settings. If your receiver or TV only takes stereo, you see this:

![The same screen when the PS5 only sends stereo](screenshots/ps5-stereo.png)

In stereo the PS5 mixes center, side and back into the front speakers and leaves the subwoofer out, so those speakers cannot be tested.

### If it says stereo, but you have surround speakers

- On the PS5, look in **Settings, Sound, Audio Output**: the output device should be an AV amplifier or sound bar with the right number of channels.
- If the PS5 is connected to the TV and the TV to the receiver, the TV may only pass on stereo. Connect the PS5 straight to the receiver, or try Dolby or DTS under **Audio Format (Priority)**.

## Bonus: Windows version

`ps5-surround-test-windows.exe` is just an extra: the same screen and the same sounds for a PC. The PS5 app does not need it. It is handy for finding out where a problem is: if a PC on the same receiver plays every speaker correctly, the speakers are fine and the PS5 or its connection is not.

![The Windows version](screenshots/windows.png)

It is one file, with nothing to install. Windows may warn about it because it is not signed. Use the arrow keys and Enter, click a speaker, or use a controller; Esc closes it.

It uses the default sound output and shows its name. To test another one, start it with that name: `ps5-surround-test-windows.exe "Name of the output"`.

## Build it yourself

On Ubuntu or Debian. Each script lists the packages it needs at the top, and downloads the rest at fixed versions.

```
./build.sh             the PS5 app, as the folder app/PPSA99718 (downloads about 1 GB)
./build-windows.sh     "Speaker Test.exe"
```

To make the pkg from that folder, use [ps5-dump-forge](https://github.com/quer3q/ps5-dump-forge) (0.7.3 was used here):

```
ps5-dump-forge convert app/PPSA99718 --to pkg --kraken smallest -o ps5-surround-test.pkg
```

While changing the app, you can skip the pkg: copy the folder to `/data/homebrew/` over FTP, `sce_sys/param.json` last, and ShadowMount+ makes a tile after about 15 seconds. If you open it many times that way, ShadowMount+ can stay "busy" with it and refuse to remove it until the PS5 restarts. Before you install the pkg, delete that folder and uninstall the app, and check after 30 seconds that the tile stays away.

| File | What it does |
|---|---|
| `main.c` | Draws the screen and reads the controller, with SDL2 (both versions) |
| `tone.c` | Makes the sound (both versions) |
| `audio_ps5.c` | Sends 8 separate channels to the PS5; SDL's own PS5 sound only has 2 |
| `audio_pc.c` | The same for Windows |
| `native.c` | Fills in what a normal PS5 app lacks |
| `fonts.S` | Puts the fonts inside the Windows program |
| `param.json`, `icon0.png` | Name, icon and Media category of the tile |

Channel order on both: front left, front right, center, subwoofer, back left, back right, side left, side right.

### Learned along the way

- A normal PS5 app gets about 20 MB from `malloc`. SDL's screen needs more, so `native.c` takes large blocks from `mmap`.
- The keyboard libraries are not loaded for a normal app; SDL crashes without the stand-ins in `native.c`.
- An app must close with `sceSystemServiceLoadExec("exit", NULL)`. Returning from `main` shows an error.
- `printf` goes nowhere. `sceKernelDebugOutText` writes to the console log, which `klogsrv` shows on port 3232.
- Media apps are black and silent over Remote Play. To test that way, set `applicationCategoryType` to 0 for a moment. This is also why the two PS5 screens above were drawn on a PC by the app's own drawing code; the tile is a real picture from the PS5.

## Tested

- PS5 on firmware 8.20: the pkg was installed with ShadowMount+ on a console without an earlier copy, opened from its tile, all eight speakers played, and closed. In stereo, each speaker's sound was recorded and checked. In 7.1 the PS5 reports that it sends 8 channels; what comes out of the speakers was not recorded. Other firmware has not been tried.
- Windows 11: every channel recorded and checked, on a 7.1 and on a stereo output. 5.1 has not been tried.
- 3D Audio height speakers are not covered; this tests up to 7.1.

## Credits and license

GPL-3.0-or-later, see [LICENSE](LICENSE). The fonts are DejaVu, see [FONT-LICENSE.txt](FONT-LICENSE.txt).

Built with [ps5-native-app-boilerplate](https://github.com/drakmor/ps5-native-app-boilerplate), [ProsperoStore](https://github.com/darkxex/ProsperoStore)'s converter, the [PS5 payload SDK](https://github.com/ps5-payload-dev/sdk) and [pacbrew](https://github.com/ps5-payload-dev/pacbrew-repo), and SDL2, SDL2_ttf and SDL2_gfx. It contains no Sony files. Not affiliated with Sony.

Made with [Claude](https://claude.com/claude-code).
