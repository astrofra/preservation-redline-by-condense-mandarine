# Red Line preservation log

## 2026-12-31 · Recovering the edit

[Pouët](https://www.pouet.net/prod.php?which=9110) records second place in
the combined demo competition at Equinoxe 2003. The [entry form](https://www.pouet.net/prod_nfo.php?which=9110)
names Norecess, Jylam, Mikl, Fra, Med and RedRibbon. In the discussion, Fra
identifies JFYE and describes the lighting experiments. No Recess attributes
a diagonal line on some machines to the noise pass interacting with hardware
antialiasing. Viewers also report timing drift at scene changes. These are
useful leads for checking the renderer and the clock.

### Which assets shipped?

The scene.org ZIP in this repository has SHA-256
`14725b2b0cd6984993d6d6c03886d16378c257218df565917536a43ff467be2f`.
The release contains 37 LWS, 72 LWO and 50 JPEG files under DATAS. A
case-insensitive basename comparison against the top level of demo-assets/3d
on the original Windows checkout gave the following counts.

| Format | Byte identical | Different | Absent from working set |
|---|---:|---:|---:|
| LWS | 37 | 0 | 0 |
| LWO | 58 | 14 | 0 |
| JPEG | 44 | 4 | 2 |

The absent images are noise.jpg and noise2.jpg. The release MP3 matches
demo-assets/music/REDLINE.MP3 byte for byte. The other render, PSDs, baking
scenes and lettered sequences remain valuable production records. Use the
ZIP as a consistent snapshot for playback. REDLINE.TXT contains credits.

All 14 different objects belong to the articulated robot. Comparing the
top-level IFF chunks as multisets isolates the differences to CLIP and
SURF. The points and polygons match. In the ZIP the body and limbs refer
to envmap_sky.jpg. The head also has envmap_blue_phong_2.jpg and
envmap_SSS.jpg. The corresponding working meshes lack those CLIP chunks.
Replacing these files based on the geometry alone would lose the robot's
reflections. The JPEG differences are envmap_blue_phong.jpg (256² in
the release and 512² in the working set), map_ground.jpg,
map_robot_ground.jpg and map_robot_pilar.jpg. The executed scenes name
44 distinct meshes. Their STIL records and the noise pass reference 41
JPEGs in total.

### Compiled playlist

UPX 5.3.1 expanded REDLINE.EXE from 411,136 to 954,368 bytes. The OpenGL GUI
includes a March 23, 2003 build string. Inspection of the unpacked PE32
shows 58 ordered push/call pairs at preferred VA 0x40D192 through 0x40D3DE.
The thunk at 0x401091 leads to 0x404400. It copies a filename into a table
of 64 slots, increments the count and returns. This matches PlayListAdd in
the supplied jfyeNG source. Each filename comes from a literal. String
order in the file would lose repetitions and change the edit. We cannot
tell whether a text script was used during production.

[The recovered list](../player/playlist.txt) contains 31 distinct names.
The first scene is a Stonehenge break. The unqualified Stonehenge 01
closes the show. Six shipped scenes have no playlist call. To reproduce
the result from the ZIP with Python 3.9+ and UPX, run

```powershell
python tools/recover.py --upx path/to/upx.exe
```

This checks the list, banner and icon and prints the timeline. Add `--write`
to regenerate all three files. The tool only reads the unpacked executable
as data.

### A clock that survives faster hardware

The Win32 player reads the LightWave **preview** range. The scene switch
at 0x40ABFD calls 0x40B0C0, which resets both tick and tickBase. The first
draw at tick zero leaves tickBase zero. The following draw establishes the
base again. At a fixed 30 Hz this gives an extra sample at the beginning of
each scene. Summing just the preview spans gives 3,458 frames. Counting
one extra per entry gives 3,516 frames or 117.200 seconds.

Checked against the [Pouët-linked capture](https://www.youtube.com/watch?v=acs9M275ECY)
using yt-dlp video only (format 243, 640×360, 30 Hz, 3,517 frames). At
128×72 the local maximum of mean absolute RGB differences within seven
frames of each predicted change of file landed on the exact predicted
frame for all 55 changes. The two other boundaries restart the same city
shot at frames 2,562 and 2,577. For example, takeoff starts at 2,868 and
the last shot at 3,291. Preserve the observed cadence on an absolute
clock so stalls cannot accumulate. The extra capture frame is outside
this reconstructed edit. No video is needed to play the demo.

## 2026-12-31 · Identifying the renderer

The supplied jfyeNG tree and the copy used for Flower both descend from
snapshot `76bd65a339f6`. The table capacity, tick reset, object passes and
camera data in the March 2003 PE closely resemble this tree. There are
differences. The stock GUI builds its queue from user input. The released
GUI compiles in the edit. The stock player lacks Red Line's noise pass. The projection in the
release at 0x40F320 uses different factors from the stock player. A
later checkout date alone cannot establish the date of the underlying
engine code. The exact source revision remains unknown.

Reused Flower's Win64 parser fixes, then took the surface and UV loaders,
object drawing, camera roll and light transforms from the supplied source.
[The import notes](../third_party/jfyeng/README.md) identify these choices.
The release has no precalculated visibility data. Removed those branches
and built the remaining C engine as a static library with MSVC 19.51 x64.
The original LWS parser derives its world scale during a first pass which
only runs when the host supplies a progress callback. Preserve that pass.

## 2026-12-31 · Rebuilding the show

The C++14 host uses Flower's Win32 window, WGL context, Windows Imaging
Component and Media Foundation approach. CMake extracts DATAS and
REDLINE.MP3 from the pinned ZIP and builds a single executable with RCDATA
resources. The player decodes the MP3 before starting the clock. A shared
texture cache and one scene per distinct filename keep the 58 cues resident.
All 31 scenes resolve their object and image references in this release.

The original drew into a 4:3 window and masked the result. The reference
capture shows the 640×360 center. Using that crop directly gives the same
horizontal field and keeps the original composition on widescreen displays.
The planet shot has a different LightWave frame size. Keep its own X field.
The opening capture frame is black. Frame one is the first visible image.

### Noise and timing

The function at 0x417990 selects noise.jpg or noise2.jpg and calls the
Win32 runtime random function again for the orientation. The data seed is
one at 0x43BB44. Remainders 2, 3 and 4 draw two triangles. Values 0 and 1
skip them. The 4:3 source also crops the noise UV coordinates. A frame
table driven by the same two calls per sample restores the bright/dark
cadence of the reference. The first prototype chose a fresh seed for
each frame. Restoring the sequence reduced mean absolute channel error
from 5.40 to 4.32 on an exploratory sample of 40 frames (8-bit RGB).
Treat this as a check of the noise hypothesis. The capture has both
video compression and chroma subsampling.

The new host omits the GetTickCount-driven single-pixel vertical scratch.
Its phase depends on system uptime. It also avoids forcing multisample
antialiasing. The observed diagonal defect on some 2003 setups is not
a design element. Projection, grain and sampling remain reconstruction
choices. The playback test exercises every frame offscreen, decodes the
embedded MP3 and checks OpenGL errors without writing to an audio device.

## 2026-12-31 · Restoring the Windows launcher

The release still contains the general player interface. Inspection of
RT_DIALOG 107 shows that the playlist, path and filtering controls were
hidden. Its visible parts were a banner, log, progress bar, Full-screen
toggle and Start button. The title bitmap is resource 117, a 592×195 DIB.
Resource 106 is a separate jfyeNG logo. The [recovery tool](../tools/recover.py)
wraps the original banner pixels and both images in icon group 104 with
BMP and ICO file headers. No resampling is involved in extraction.

Recreated the visible controls in [launcher.rc](../player/launcher.rc).
The log describes the reconstruction. `--setup` displays this optional
launcher. Direct startup follows Flower's convention and the full-screen
path uses the desktop mode. The **S** key mentioned by No Recess on
Pouët saves an uncompressed PPM in the working directory. Existing files
are preserved. Tested Start on an isolated Windows desktop, both at
1280×720 and on a 1920×1200 full screen, plus Space, S and Esc.

## 2026-12-31 · Verification and lessons

Rebuilt from a clean Git index export with Visual Studio 2026, MSVC 19.51,
the Windows 10.0.26100 SDK and the x64 Release configuration. Visual Studio
2022 was unavailable on this machine. A normal muted run of the installed
executable exited successfully after 117.77 seconds including startup.
Media Foundation decoded the original stereo MP3 at 44.1 kHz. Listening
on a physical audio output remains unverified.

| Check | Result |
|---|---|
| Playback | All 3,516 frames rendered with no OpenGL error |
| Offline visual checks | 41 frames covering every distinct scene and selected boundaries. Largest deviation 3.23 levels against a tolerance of 10 |
| Recovery | Playlist, banner and icons matched with UPX 5.1.1 and 5.3.1 |
| Memory instrumentation | All three tests passed in the x64 AddressSanitizer build |
| Video comparison | 3,516 frames at 640×360. Mean absolute channel error 4.052 on a 0–255 scale |

The [offline checks](../tests/visual.py) use Python 3.9+ with no additional
packages. The [checkpoint data](../tests/checkpoints.csv) stores three
whole-frame channel means followed by eight combined RGB means, rounded
to integers. The regions form a 4×2 grid in reading order. Measurements
come from the corresponding capture frames. CTest includes these checks
when it finds Python, and the recovery test when it also finds UPX.
Neither the build nor the offline tests fetch data.

For a separate comparison against the capture, use yt-dlp and a Python
environment with opencv-python. Run from the repository root after building.

```powershell
yt-dlp --ignore-config --no-playlist -f 243 -o "build/reference.%(ext)s" "https://www.youtube.com/watch?v=acs9M275ECY"
python tools/compare.py build/Release/RedLine.exe build/reference.webm --all
```

The measured video-only WebM had SHA-256
`89cf9b80738b392fc01207756633c473d139969fe773527bc1afbb7ca698b6bd`.
A later transcode can change the measurements. The script compares the
same frame number in both sources without time shifts, scaling or color
adjustments. It reports per-cue means and worst frames. Omit `--all` for
a shorter check of the first, middle and last samples of each shot.

The largest frame mean was 10.480 at frame 3,068 during takeoff. Inspection
showed most of that difference along the moving red rings, where the video
softens the edges. Raw OpenGL frames retain sharper edges and grain.
This comparison checks the edit and visible output against one recording.
It cannot establish how every 2003 driver rendered the original.

Three practical lessons stand out. Keep the final distribution alongside
the authoring files, since identical filenames can hide material changes.
Record calls in execution order, since repeated inserts carry editorial
meaning. Keep the clock behavior alongside the playlist, since one
additional sample per cut changes the ending by almost two seconds.
