# Stability and picture build work on 0.42.4

## Scope and baseline

This proposal starts at release `v0.42.4`, commit
`b4dfde41037eddb0c8c3124b2f3328926b3dcff2`. It addresses three reported symptoms:
an outfit selected in F5 sometimes reverting when the editor closes, editor
stalls, and repeated picture builds taking 20–30 minutes after updates. The
changes are source changes for review. They do not contain game files, generated
cards, user settings or credentials.

The user's Windows installation was on a local XPG volume. The installed core
matched the 0.42.4 release payload by SHA-256. Existing local logs showed the
wardrobe request reporting success and the subsequent outfit comparison still
reporting a difference. That observation establishes a readback mismatch; it
does not establish that every mismatch is a rejected garment. A full outfit
also contains body and appearance components, which can differ legitimately.
Historical editor timing logs showed camera work around 2 ms on average in the
sample inspected. These observations are not a benchmark of this branch.

## Closing the editor and keeping clothes

`source/src/creator.inc` previously handled the close gesture before draining
the panel event queue. If a selection and F5 arrived in the same tick, closing
could clear the selection. `core/close_order.hpp` defers that close for one
tick when the editor is open and the queue has entries. Opening and closing
with an empty queue remain immediate. The existing close permission gate still
handles unsaved work. An already closed editor cancels the deferred gesture.

The close also checks the native player identity and the actor and load captured
at entry. An explicit outfit or style pick can survive a copy rebuild that
cleared the visit's changed flag. An unrelated copy or a different native
character cannot authorize a commit. A skipped close logs the identity and
selection checks to help distinguish an interrupted visit from a failed apply.

For an edited Jason outfit, `wear_ui.inc` now holds a short readback receipt
after the ordinary native outfit request succeeds. The receipt is bound to the
actor, character, load generation, editor revision, outfit epoch, look and
close timestamp. It waits at least 450 ms for the game to apply the request
and expires after 3.5 s. Reopening F5, changing owner or revision, loading,
entering a cutscene or shower, or a different game outfit invalidates it.
`dressgate.inc` exposes the existing edited state through a small accessor.

The readback compares exact item IDs **and variants**. Two matching complete
reads at least 350 ms apart are required. The same stability check is used
for a successful closing copy request (including Lucia). A new observed
native dress event cancels the receipt while the gate is active. Without the
gate, readback remains observational and the new individual repair is disabled.
The check measures the component list, not the rendered pixels.

It can call the existing
layer repair only when the readback is an exact subset of the requested outfit
and all missing items are garments. The existing repair checks matching
clothing places, limits its work to 1.25 s and stops if a new item displaces
another. It never replays the full Jason appearance: his look machine owns his
head and body. Extra items, changed variants, unrecognised places and incomplete
reads are left to the existing handling. A successful native call alone is not
reported as confirmed clothing. The normal keeper handles refusals and other
cases as before. This is a conservative recovery path; it cannot force the
game to accept an incompatible garment or fix every reversion. In particular,
the existing repair does not replace an old garment that remains in the same
slot: such a read is not an exact subset of the requested outfit.

## Force clothing application

Settings > Wardrobe > Force clothing application is an opt in switch, saved
as `force_clothing=0|1` in the existing ini. It defaults to off. The dress
gate must be enabled and available. For the matching played story body, the
composer reapplies explicit garment picks over a later native outfit. An
explicit None is a pick too. Hair, face and body controls retain their normal
ownership. The activity composer also uses the option, and the edited NPC
scene path retains explicit garment picks when the existing NPC scene feature
is enabled. Other NPC and body swap paths retain their existing rules.

This can override clothing supplied by shops, missions and scenes, including
activity clothing. The existing body validity checks, streaming deadlines and
repeat guards still apply. The switch does not make incompatible items valid,
guarantee every game request is intercepted, or cover a disabled or failed hook.
Turn it off to return to normal game clothing precedence. Verify missions,
sleep, shower, shops and character switches before recommending it broadly.

## Editor work per tick

`core/bone_cache.hpp` caches up to four successful bone-index lookups for the
editor camera. The key includes the actor, skeleton, pose buffer, load and
skeleton metadata. The cache refreshes after one second, on a clock reset or
on an identity change. Failed lookups are retried. `creator.inc` still reads
world positions each frame, so animation remains live. This reduces repeated
calls into the game while the camera uses the same skeleton. A failed world
position read invalidates the corresponding cached index immediately. The actual frame
time improvement needs a measurement on the running game. If the pose buffer
changes every frame, reuse will be limited.

## Build Pictures cache

`tools/previews/inputs.py` separates the rendered card identity from installer
and discovery code. The new key includes a render schema, rendering scripts,
Python and Pillow versions, and hashes of the selected browser, Node and
Three.js. Catalogue hashes affect the bundle identity but not the card cache
namespace; the per-card token still includes the complete row, scope and base
model. Changing a renderer, tool or relevant row therefore invalidates the
appropriate pictures. The game key and format still participate in the cache
identity. The schema must be bumped if an excluded script begins to affect
rendered output.

`generate.py` first checks the new bundle and then compatible 0.42.0–0.42.4
bundle keys. It can also reuse individually verified cards in old namespaces
when only part of a bundle needs rebuilding. The legacy key reconstruction
handles LF and CRLF source files and is gated by the reviewed hash of the new
generator. Changes to that generator disable legacy reuse until compatibility
is reviewed and the guard is updated. Other rendering files and tool binaries
must still match the old key. Card bytes must pass their SHA-256 sidecar and
image validation; complete bundles must pass their manifest and file hashes.
The existing atomic publication, backup, game-process checks and private
cache rules remain in use. An old bundle is read from its original location.

This targets repeat builds after updates. A cold build still exports and renders
missing cards in batches. No cold-build speedup or universal time reduction is
claimed. Changes to game data, tool versions or rendering inputs can require a
new render. The optional strict game fingerprint hashes full files; the normal
fingerprint uses file metadata and sampled bytes as in the baseline.

## Verification

The following offline checks were run on Windows:

- CMake Release build of `modmee_core` and `modmee` using MSVC 2022 and
  VISE 0.8.0 source headers (ABI 1.8), as well as VISE main
  `76e5dab6a5d1f429a4323a86f4b5f10b5ce341d9` (ABI 1.10). The 0.8.0
  game UI header was taken from `core/include/vise`. A successful build does
  not establish compatibility with every installed VISE runtime.
- `tests/close_order.cpp`, `tests/close_receipt.cpp` and
  `tests/camera_bone_cache.cpp` compiled and passed with MSVC. They cover
  ordering, receipt invalidation and timeout, and bone lookup reuse and
  invalidation. The repository's Python launchers use `clang++` for CI.
- `python -B tools/check_editor.py preview_cache_keys local_previews browser_lifecycle`
  passed. The cache tests cover changed scripts, tools and catalogue, legacy
  reconstruction and a synthetic verified card. The preview tests cover pack
  validation, corruption, interruption and backup. Browser lifecycle tests
  cover handoff and timeout behavior.
- A read-only check using the installed verified preview tools matched an
  existing 0.42.4 card namespace to the reconstructed legacy key. Three real
  cached cards were validated and reused without invoking the renderer. The
  tested full bundle identity did not match a published local bundle; no
  complete pack was installed or timed.

The preview migration also checks the selected generation for links and
hardlinks before reading it. An unsafe legacy generation is skipped.

The full offline suite and a timed cold or warm build have not been established
by the checks above. The receipt tests do not simulate the native engine or
prove that the reported outfit survives a save and reload. See the live test
notes below for the scope of the game session.

## Live session and limits

An earlier candidate, before the final close identity, stable readback and
force option changes, was loaded with VISE 0.8.0 on the user's XPG installation.
The user reported that Jason appeared to work and Lucia still failed
intermittently. Some Lucia closes logged a successful request and an exact
component match about three seconds later; one visit had no changed-set
commit log. Neither observation establishes that the visible clothing was
correct. The log also showed native dress events after requests. These
observations motivate the synchronization checks; the root cause of every
reported visual failure is still unconfirmed.

The original installed core and the five changed state files were restored
from a verified local backup after the session. Post-test copies were kept
locally. The final changes described here have not been exercised in game.
The force switch and the stable readback require a fresh visual test.

## Manual verification for the maintainer

1. Back up the installed Modmee plugin files and settings. Close the game and
   launcher before replacing any plugin. Use the same VISE and game versions
   for baseline and candidate.
2. With Jason and Lucia separately, select a top, trousers, shoes and a layered
   outfit. Close with F5 immediately after the last selection, then repeat
   after waiting. Reopen F5 and compare the visible outfit with gameplay.
   Include an incompatible item and a native wardrobe or shop change. Verify
   that a later game change wins and that head/body appearance stays intact.
   Repeat with Force clothing application on and off, including a mission and
   an edited NPC in a scene when NPC scenes are enabled.
3. Repeat across a character switch, a save load and a cutscene. Review
   `modmee.log` for close readback and any layer repair. Record mismatches and
   whether the game accepted the requested item. Check that the repair stops
   after its deadline and does not repeatedly dress the character.
4. Measure the same scene and camera movement with F5 closed and open. Record
   frame times, camera timing and skeleton identity changes for both builds.
   Compare equivalent scenes after the world has loaded.
5. With the game and launcher closed, time Build Pictures with an existing
   verified cache, then with a clean private output directory. Record cache
   hits, new renders, picture count and elapsed time. Change one catalogue row
   and one renderer input separately. Verify the resulting pack and the F5
   pictures, and check that a previous pack remains available as a backup.
6. To roll back, close the game and restore the backed-up plugin files. Restore
   the previous `stock.msc` backup if the picture pack was replaced. Keep
   private game-derived caches local when sharing logs or opening an issue.
