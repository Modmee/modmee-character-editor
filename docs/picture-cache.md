# Picture cache

The bundle key includes the selected catalogue, game files, renderer schema,
rendering scripts, Python and Pillow versions, and the browser, Node and Three.js
files. The card cache key excludes the catalogue. Each card also includes its
complete rendering row and scene inputs in its own key.

Installation and discovery scripts do not produce pixels and are excluded from
the rendering script list. Increment `RENDER_SCHEMA` if a change outside that
list affects rendered output. Rendering scripts and tool binaries still
invalidate the cache when their contents change.

The migration checks known 0.42 release script hashes in both LF and CRLF form.
It only reconstructs old keys when the current cache adapter matches the
reviewed hash. A legacy card must pass its checksum and image checks before it
is reused. A verified legacy bundle can be used directly. Unknown or damaged
entries are rebuilt. No game-derived cards or packs belong in a pull request.

Run `python tests/preview_cache_keys.py` for the cache tests. The full picture
workflow also requires local game files and the supported rendering tools.

## Interrupted index recovery

SixNG can leave additional files under `work/` after the last checkpoint.
When every recorded file still matches, the generator preserves only the
unrecorded work files in a sibling `unused-work-*` directory and resumes the
verified checkpoint. Changes to a recorded file or new files outside `work/`
still trigger a clean rebuild. The preserved files may contain local game data
and should remain private.

## Local validation

With game version 1.0.2.1, an existing verified index, Edge and the pinned
Python/Pillow and Node tools, a 42-card female watch sample took 101.39 s with
an empty card cache and 0.73 s on a verified bundle hit. Starting with the
legacy card cache and 11 extra work files took 3.86 s, with 42 of 42 cards
reused and no render. Its next run took 0.69 s. These are local wall-clock
measurements including process startup. They do not measure a full story
build or a first-ever game index. Timing depends on hardware and inputs.

Run `python tests/preview_index_recovery.py` to check interrupted work,
modified sealed inputs and unexpected files outside the work directory.
