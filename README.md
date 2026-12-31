# Red Line by Condense & Mandarine

Red Line placed second in the combined demo competition at Equinoxe 2003
in Paris. This repository preserves the Windows release, production files
and a playable **C++14 reconstruction**. It renders the original LightWave
scenes in real time through Arnaud Storq's jfyeNG engine.

[Pouët and author comments](https://www.pouet.net/prod.php?which=9110) ·
[Party entry](https://www.pouet.net/prod_nfo.php?which=9110) ·
[Preservation log](documentation/PRESERVATION.md) ·
[Recovered playlist](player/playlist.txt)

| Pueblo | Ride | The trail |
|---|---|---|
| ![Red trails over the town](documentation/frames/0269.jpg) | ![Restaurant over the hills](documentation/frames/0976.jpg) | ![Pueblo from above](documentation/frames/1293.jpg) |
| ![City flyover](documentation/frames/1716.jpg) | ![Takeoff](documentation/frames/3051.jpg) | ![Robot and planet](documentation/frames/3183.jpg) |

These six frames come from the rebuilt player. Filenames are zero-based
frame numbers at 30 Hz.

## Build and run on Windows

Use CMake 3.21+ and Visual Studio with Desktop development with C++ and
a Windows SDK. From the checkout root in PowerShell, run

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist/RedLine
./dist/RedLine/RedLine.exe
```

The executable can run on its own. The build reads the original ZIP
directly and embeds the assets. The Windows host uses OpenGL, Windows
Imaging Component, Media Foundation and waveOut. No separate engine
checkout, FMOD DLL, video, UPX or Python is required for playback.
The show runs for 117.2 seconds and closes automatically.

| Control or option | Effect |
|---|---|
| Space | Pause or resume playback |
| Esc | Exit |
| S | Save the current viewport as `redline-NNNN.ppm` in the working directory |
| `--setup` | Open the reconstructed 2003 launcher |
| `--fullscreen` | Use a borderless window on the primary display |
| `--mute` | Skip MP3 decoding and playback |
| `--frame 976 --frame 3183` | Render selected frames at 640×360 and exit silently |
| `--test` | Decode the soundtrack and render all frames without playing audio |

Captures keep existing files intact. Choose a writable directory and
unused frame numbers from 0 to 3515.

## What was recovered?

The original source of the show is missing. Its Windows executable
contains **58 ordered calls covering 31 distinct scenes**. Six other LWS
files shipped unused. [The recovery tool](tools/recover.py) verifies the
entire order, the launcher bitmap and both icon images from the ZIP.
The playback clock follows the 30 Hz [reference capture](https://www.youtube.com/watch?v=acs9M275ECY),
including the repeated first sample at cuts. See the [log](documentation/PRESERVATION.md)
for the evidence, visual measurements, differences and reproduction steps.

- [demo-releases](demo-releases/) holds the distribution used at build time.
- [demo-assets](demo-assets/) includes work scenes, alternate objects, textures,
  Mikl's PSDs and two music renders. Some differ from the shipped files.
- [img/screenshot.png](img/screenshot.png) shows an earlier Ride scene in LightWave 6.
- [player](player/) contains the C++14 host, playlist and Win32 resources.
- [third_party/jfyeng](third_party/jfyeng/) contains the C engine subset,
  provenance and local changes. Its parsers target only the bundled data.

## Credits and licensing

The release credits **Mikl and Fra** for graphics, **No Recess and Jylam**
for code, and **Med and RedRibbon** for sound. Med is also credited for
motion design on Pouët. This reconstruction builds on the
[Flower preservation project](https://github.com/astrofra/preservation-flower-by-prune)
and the supplied jfyeNG snapshot `76bd65a339f6`.

See the repository [GPLv3 license](LICENSE) and
[jfyeNG license](third_party/jfyeng/COPYING). The imported engine and
Flower code carry GPL-2.0-or-later notices. The original demo, artwork,
music and release files remain credited to their respective authors.
