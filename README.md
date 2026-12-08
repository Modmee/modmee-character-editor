# Modmee Character Editor 0.16.1

A character editor for GTA VI 1.0.2.1 (Xbox build running under CNF-Larp), made as a VISE plugin.
Press F5 in the game to change the character you play: body size, the game's own body sliders, or
the whole look of another adult of the game. Lucia keeps her wardrobe, shops and missions.

**Lucia stays Lucia until you choose something.** Nothing changes on her after installing.
Mandy's look for Lucia, which this mod started as, is one of the looks you can pick.

## Needs

- GTA VI 1.0.2.1, the Xbox build, running under CNF-Larp. Other game versions are refused: the mod
  checks the game's code bytes before it touches anything and switches the affected feature off.
- VISE.

## Install

Copy the contents of `mods` into your VISE `mods` folder (under CNF-Larp:
`%LOCALAPPDATA%\CNF-Larp\mods`), so that `lucia_mandy.asi` ends up in `mods\plugins`. Start the game.
The settings file `lucia_mandy.ini` is written on the first start, and is read again whenever you
save it: no restart needed.

## Uninstall

Close the game, then delete from `mods\plugins`: `lucia_mandy.asi`, the folder `lucia_mandy_core`,
and the files `lucia_mandy_shape.txt`, `lucia_mandy.ini`, `lucia_mandy_own.txt`, `lucia_mandy.log`,
`modmee_controls.txt` and every file starting with `modmee_character` or `modmee_shape_`.
That is everything: the mod changes no game file and writes nothing anywhere else. To only switch it
off, pick Lucia's own look and delete `modmee_character.txt`. If a save made with the mod on still shows Mandy pieces afterwards,
load it once with the mod installed, pick Lucia's own look, and save again.

## Looks

- By default Lucia wears her own look. Pick another one on F5 ("A person's whole look"), or in the
  menu: "Modmee: Look" switches Mandy's look on and off, "Modmee: Become someone" lists the adults
  of the game. The look goes on a few seconds later and comes back after cutscenes and outfit
  changes. Clothes stay Lucia's unless you take another person's clothes too.
- **With Mandy's look on, haircuts, hair colours, make-up, nails and tattoos from the game's shops
  stay.** Lucia's stock hair means "no choice made" and shows Mandy's hair; any other hair style you
  pick replaces Mandy's, and a piece of Mandy's steps aside only for a piece of the same kind.
  Eyebrows, eyelashes and teeth always stay Mandy's. Pieces the mod's tables do not know (Lucia's
  own barber styles, jewellery) are learned the moment a shop swaps one in for a piece of Mandy's,
  and remembered in `lucia_mandy_own.txt`. Switch: `custom_looks` in `lucia_mandy.ini` (0: always
  Mandy's own look).

## Character creator (F5)

F5 opens the Modmee panel on the right side of the screen; while it is open the game gets no keys.
Drag a slider with the mouse, or use the arrow keys. Del resets a slider, F5 or Esc closes.

- **Overall**: size, and "Reset everything".
- **Each story character has their own settings.** What you set while playing Lucia stays hers
  (`modmee_character.txt`); Jason gets his own file (`modmee_character_072b3ff4.txt`), and switching
  character loads the right one. The body sliders work on Jason too, on top of his own body
  (remembered in `modmee_shape_072b3ff4.txt`). The size slider is Lucia's only.
- **Overall** also has the jiggle sliders: "Breast bounce" and "Butt bounce" (off = the game's own
  motion, up to 200 %), "Bounce softness" (how slowly it swings) and "Bounce settling" (how long it
  keeps swinging). They put those bones on a spring that follows the body.
  The bra and the chest and butt rings of the clothes swing along with it.
- **Overall**, clothes fit, in centimetres: "Clothes at the chest", "at the waist", "at the hips",
  "at the legs", "at the shoulders and neck" and "Bust of the clothes" move the clothes outward or
  inward from the body (0 = the game's own fit). They move the bones a garment hangs on, so loose
  cloth follows them and tight cloth mostly does not: it depends on what is worn.
- **Overall**, build: "Shoulder width (each side)" and "Arm length", upward only. They move body
  bones, so the body and what is worn on it move together. Meant for a man's look in Lucia's clothes.
- **A person's whole look**: gives the played character the look of another adult of the game.
  "Show:" narrows the list to women or men; people whose name does not say which are listed under
  "everyone" only. If a person cannot be put on (refused, or the model does not load), the
  character goes back to Lucia's own look.
- **Chest, belly and waist, hips and butt, legs, arms and shoulders, back, neck and head**: the
  game's own body sliders.

What you set is kept in `modmee_character.txt` and put back after loading a save. Delete that file
to go back to the base look.

Adults only, fixed in the code: only adult heads and adult people are offered, the size cannot go
below Lucia's own, head and eye growth are capped, and the game's age body control is never offered.
This has no setting and must not be removed or loosened in versions made from this source.

## Settings (`lucia_mandy.ini`)

- `enabled`: 0 (the default) keeps Lucia's own look; 1 gives her Mandy's look or the chosen person's. The F5 editor works either way.
- `body_meshes`, `shape`, `frame`: only with a look on.
- `body_meshes`: 0 keeps Lucia's body.
- `shape`: 0 keeps Lucia's body shape.
- `frame`: 0 keeps Lucia's smaller size; 1 gives her Mandy's size, about 6 % bigger.
- `custom_looks`: see above.
- `add`, `remove`, `keep`, `skip`: lists for single items (hex ids as the log shows them).

Menu: press F4 (the VISE trainer menu), then Extensions & Custom Menus, then "Modmee: Look" (the page "Modmee: Become someone" next to it gives Lucia another adult's look). It has two switches: "Mandy's look" (off, the default, is Lucia's own look) and "Keep shop haircuts and tattoos". They write `enabled` and `custom_looks` in the ini file, so the menu and the file always agree. Everything else is in the ini file only.

## Not in this package

- Any voice change: Lucia keeps her own voice.
- Any game file.

## Known limits

- A hair style that a story mission gives Lucia counts as a choice of yours and replaces Mandy's
  hair. Put its id (the log names it: "learned as her own (Hair styles)") into `remove=` in
  `lucia_mandy.ini`, or set `custom_looks=0`.

## Log

`mods\plugins\lucia_mandy.log` says what the mod did and why it refused something.

## Licence and credits

GPL-3.0-or-later, source in `source/`. Made by Modmee (the file names keep `lucia_mandy`, the name of the first versions). Built on research and data from Z-ROX:
credit **KLVS and Z-ROX** (see `NOTICE.md` and `NOTICE-Z-ROX.md`). Runs on VISE by letilav0.

## Build from source

Visual Studio 2022 Build Tools (C++), CMake 3.20+, and the VISE source for its SDK headers:

    cmake -S source -B build -DVISE_SDK=<path to VISE>/sdk/include
    cmake --build build --config Release

`lucia_mandy.asi` is a small loader; `lucia_mandy_core.dll` is the mod.
