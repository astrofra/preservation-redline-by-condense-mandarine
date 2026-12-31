# jfyeNG for Red Line

This is a fixed-content subset of Arnaud Storq's jfyeNG (No Recess /
Condense, 1998–2003), supplied as `norecess464-jfyeng-76bd65a339f6`.
The engine sources are from `src/jfyeNG/sources`. See [COPYING](COPYING)
and the copyright and interpolation notices in the files. The engine is
GPL version 2 or later. Line endings and trailing spaces are normalized.

## Changes retained from Flower

The [Flower restoration](https://github.com/astrofra/preservation-flower-by-prune/tree/c76f013/third_party/jfyeng)
used the same snapshot. These changes dated 2026-12-18 are retained here.

- `type.h` uses Windows SDK types and plain char strings.
- `lightwave/lwo/lwo.c` removes the command-line dependency and fixes the UV array clear.
- `lightwave/lwo/lwoinitnorm.c` handles vertices with no adjacent triangles.
- `lightwave/lwo/lwoparsetools.c` shifts an unsigned high byte.
- `lightwave/lws/lws.c` removes an unused file pack include.
- `lightwave/lws/lwsparsetools.c` bounds line copies and the final pointer increment.
- `platform/renderer/gl/lwsdraw.c` accepts time in seconds and omits the visibility cache.

## Changes for Red Line on 2026-12-31

The projection in `lwsdraw.c` uses the LightWave aspect and zoom with
a cropped 16:9 viewport. Removed the unused visibility cache from
`lwodraw.c` and `lwodraw.h`. The two rendering passes, camera and light
transforms, mapping, morphs and interpolation come from jfyeNG.
The host supplies resource loading, textures, logging, timers and memory.
The historical parsers assume trusted files from the original release.
