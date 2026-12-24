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
