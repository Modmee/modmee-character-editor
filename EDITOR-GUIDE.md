# Modmee 0.43.6 editor guide

**Thank you to [worldsmith by worldsmithh](https://git.gtahub.st/WorldSmith/WorldSmithTrainerVI) and the WorldSmith contributors.** Their camera and distance targeting, tracking of displaced clothing, multilingual search, numeric entry and step controls, regional shape weighting and checks for module dependencies and exports inspired all six changes. Modmee implements these methods with its own editor, actor checks and packaging tools. No WorldSmith artwork or binaries are included.

Open **F5 → Settings → Credits** to see the credit in the editor. The [full notice](https://github.com/Modmee/modmee-character-editor/blob/v0.43.6/NOTICE-worldsmith.md) is also in `Licenses/NOTICE-worldsmith.md` in the Universal ZIP. Modmee retains the research credits for **KLVS and Z-ROX**. The importers for characters and clothes build on **[VicePeds](https://github.com/FrosttysBots/VicePeds) by FrosttysBots** (MIT, `Licenses/NOTICE-vicepeds.md`).

**LMB performance warning.** Installing or repairing on supported LMB setups disables the bundled lock, job queue and frame heap optimizations for **every launch from the selected folder** until reverted. Setup may also disable conflicting recomp sync. FPS may drop. This release has no FPS fix or live performance results.

## ViceFramework outfits

With the separate VF 0.4.0 VISE adapter loaded, open **F5 → Outfits → Browse VF garments** on regular Lucia or Jason. The number on each product is its shop ID. A base label identifies the stock template. A checked product is in your plan. Select it again to take it out. Use **Save plan in empty slot** before closing F5 to keep a private mixed preset. **Wear plan on F5 close** requests the whole outfit once, after you exit the editor. Read the [setup and mode guide](GARMENT-STUDIO.md#viceframework-in-f5) first. The built-in VF wardrobe takes priority by default.

## Playable NPC Editor

1. Use your trainer or Modmee's body swap to control a stock adult NPC. In free roam, stand on foot for a second and press **F5**. The **Playable NPC** panel shows the person you control. Gameplay continues while you edit.
2. **Body** offers named controls present on this rig and size increases where supported. **Motion** offers Wet skin and the available bounce controls. **Clothes** offers one compatible catalogue piece per category. Choose **Restore original category** to take a selection off. Wait for the outfit check before closing.
3. Drag or use the arrow keys, Delete to reset a slider and PgUp/PgDn to change tabs. **Private → Undo last change** reverses one edit. **Reset to original** restores the state captured when editing this actor began. **Esc** or **Cancel this visit** returns to the state at this opening. Press **F5** to keep the live edits on this actor and close.
4. **Save private look** replaces one private slot per model in `plugins/modmee_playable/player_<model>.txt`. Use **Load private look** explicitly after another swap or restart. A matching model never triggers an automatic load. Cancelling a visit leaves any file you explicitly saved intact.

On a Modmee swap, **Private → Return to story editor** explicitly requests the original character. For a trainer swap use that trainer to return. Switching actors, loading, a mission or a cutscene can end editing immediately. Modmee stops applying the draft instead of writing a rollback to a changed or unverified actor. The game can replace live edits when it redresses someone.

A readable adult model or an exact stock head and model match, a complete outfit and appearance, adult stature, human status and stable player identity are required. Unknown rigs, children, imported meshes and transitional actors are ineligible. Skin tone, face swaps, story saves and world changes are unavailable here. The separate **Any person** editor still requires two presses of **Apply to all** for matching world actors. This feature has only been tested offline. Trainer timing, clothing fit, rig compatibility and camera recovery still need in-game checks.

## Mix saved looks

With Lucia or Jason in free roam, wait for the regular preview body. Open **F5 → Character → Mix saved looks** below the tiles, or use **Mix saved looks** next to **Save current character** on **Saved**. You need a saved character for that lead. Clicking a tile still tries on the whole look.

1. Choose **Face** and a saved character, then **Clothes** and another. You can also choose **Hair**, **Accessories** and **Makeup and tattoos**. Leave a section on **Keep current** to preserve your edits there. The body and base identity stay in place.
2. Choose **Preview mix**. A diamond marks each section whose values changed. Pick a section again to change its source. **Edit mix** returns to the original with your choices ready to edit. **Clear choices** starts over.
3. Click, or move with Up/Down or the D-pad and select with Enter or A. Esc or B backs out of a source list. On the draft or preview it cancels the mix. **Cancel mix**, leaving the page and closing F5 also discard the preview.
4. **Keep mix** makes one edit. Undo and Redo cover the whole mix. To save a separate copy, use **Save current character**. If all 40 slots are full, no source is overwritten.

Each chosen section replaces that section, including explicit removals. A face needs saved sliders or a verified copied face. For a whole base look choose **All** on Saved. For a swapped body, return to your regular body first. If a file changes, a piece cannot be fitted, or the recovery backup fails, check the message and reselect the source or cancel. A character or load change ends the preview.

## Clean portraits

Open **F5 → Face → Preview studio**. Under **Clean view**, choose **Headshot**, **Half body**, **Full body** or **Keep this framing** with a click, Enter or A. Use Left/Right to orbit and Up/Down to zoom, or use the right stick. Capture the screen with your usual screenshot tool. **Esc or B** restores the editor and camera. F5 or your configured controller combination closes the editor.

Wait for the selected lead’s visible preview copy. Copied bodies can work. Direct player editing, group previews, NPC drafts, imports, Compare and loading are unsupported. If the subject disappears, let the preview settle and choose the shot again. Try your own framing for unusual poses and large accessories. Clean view hides the editor and body dots. Native HUD, minimap and other overlays may remain. It does not unlock the game’s photo mode.

## Fit, face and eyes

- In **F5 → Body → Fit, naked and motion → Build**, adjust **Shoulder width (each side)** and **Arm length**. A mounted watch and bracelets follow supported wrists automatically. Unmatched or ambiguous watch mounts stay put. Undo or reset the sliders to compare.
- Expand **Body → Proportions and skin** for waist, hips, thighs, calves and skin. Proportions rebind when the body changes detail level. **Unavailable** means the current body lacks a usable control. Try the original body. Reopening the preview requests the selected skin settings again. Identical pieces can still share shading.
- Use the usual **Face** sliders. For iris colour, choose **Apply** and wait for **Saved** before closing. Loading or a scene controlled by the game may delay the result. A saved colour can return when the eyes finish drawing. A saved value cannot guarantee a visible change on every renderer.
- Offline simulations show fewer repeated face checks during play. Some retries wait longer, and the first scan with restrictive sharing can cost more. No live FPS improvement has been measured.

## Models

Use **F5 → Models** for a playable character or a wearable mesh. **Import local file** and public Sketchfab search work without an account. Review credits, permissions and capacity on the result. A slot is replaced only when you choose **Replace** at 8 of 8. Direct downloads from Sketchfab are experimental and need your own Sketchfab API token. The window to sign in at Sketchfab is not in the package since 0.42.5. VRoid Hub sign-in is unavailable in this build. See [the Models guide and the character rig checklist](GARMENT-STUDIO.md#browse-models). The original Clothes route still works.

## GTAFits

**Online access is unverified for this build.** The first listing failed in testing. Use [GTAFits offline](#gtafits-offline) for previously stored reviews or **Clothes → Outfits** for saved outfits. New reviews require a successful online load. The online instructions below apply only when the provider supports access.

Open **F5 → Clothes → GTAFits** with Jason or Lucia in free roam. **Latest**, **Jason** and **Lucia** each fetch one public listing. **Starred** shows the outfits you marked and needs no connection for its list. Type `blue` in the native search box to match *Blue Hour* or *Boardwalk Blues*. Matches include any creator handle in the title. Search uses partial ASCII case-insensitive text across the whole loaded feed (up to 60 outfits, six per page). The feed is a subset of the site. There is no separate creator index.

- Clear or press Esc to remove the query. Refresh or a new feed resets search and paging. **Back to outfits** restores the query, page and selection.
- **Paste outfit link** accepts only `https://gtafits.com/outfit/` followed by a numeric ID. It reads the clipboard only on request.
- Open an outfit to review it. Unavailable pieces, unknown slots and unsupported categories stay off. For a pair of conflicting items select one or neither. Couple outfits start unselected. A named alternate cut must match the same category, name and colour for your lead.
- **Try on selected** replaces the chosen categories. Incompatible pieces may come off too. **Undo** before closing F5 to revert. Accepted changes can persist in your profile. This action does not write a GTA wardrobe slot.
- **Star.** Click the star on a picture, press Insert on a selected outfit or use **Star this outfit** in its review. The same step removes the star. The list is kept in `modmee_gtafits_stars.txt` beside the plugin. An outfit starred from a pasted link has no picture in **Starred**.
- **Save as a Modmee outfit** keeps the selected pieces under **Clothes → Outfits** without putting them on. It holds clothes and accessories only, no hair, makeup or tattoos. When you put such an outfit on, your trousers, shoes and underwear stay on if it has none of its own. An outfit you saved from what your character was wearing is complete: pieces that are not part of it come off.

Opening the browser requests public pages from [GTAFits](https://gtafits.com/) and thumbnails from its CDN over HTTPS. Queries stay local. No account or cookies are used. Text navigation still works when an image fails. If a page changes or is unavailable, retry or return to Clothes.

### GTAFits offline

Open an outfit online once to save its review. Go directly to **F5 → Clothes → GTAFits offline** without a network request. Search titles, including creator text when present, select a dated review, and check the pieces for your lead. Use **Try on selected** and Undo as above, or **Save as a Modmee outfit** to keep clothes and accessories in Outfits. **My Modmee outfits** opens that list.

If the online list fails, **Offline outfits** and **My Modmee outfits** are available above search. A temporary failure does not tell you whether an outfit was removed. Existing stars remain bookmarks. **Online only** means the details still need to be opened online. The online browser and Starred list can request thumbnails.

**Refresh from GTAFits** contacts the site. A failed refresh leaves the old copy available. Review stale or conflicting choices before trying them on. **Remove offline copy → Confirm removal** removes just the review. Stars and saved Modmee outfits stay.

The plugin keeps up to 48 reviews in `modmee_gtafits_reviews.txt` beside it, with UTC dates, title, item information and separate choices for each lead. No pictures or web pages are saved there. New reviews replace the oldest unstarred copy first. If all are starred, remove a copy to make space.

## Garment Studio

Open **F5 → Clothes → Custom clothing**. See [the garment guide](GARMENT-STUDIO.md) for model formats, fitting, colours and the local files required for Wear.

## F5 shortcuts

* **Ctrl+K** opens Find. Type words in any order, or paste one Unicode line with **Ctrl+V**. Search combines English with labels from the active language pack. Try “bridge nose”, “hair color” or “鼻梁” with Simplified Chinese active. Arrows or D-pad move the highlight. Enter or A jumps to the destination. It takes a separate action to use the row. Esc or B cancels. This is keyboard-opened search with Unicode paste, without direct IME composition. Case folding covers ASCII. Results reflect available pages, settings, face, fit and body controls, wardrobe kinds, saved lead slots and people. Duplicate names show a slot number or model. Choosing a person clears the page filters. Private NPC drafts have fewer destinations. Finish a pending name, measurement, preview or character transition first.
* **F3** opens numeric entry for an available story character's face, clothing fit or body slider. Type or paste a signed decimal with a period or comma. Enter or A commits one edit. Esc or B cancels. Values use the displayed unit and clamp to the editor range. Face distances round to 0.5 mm, face scale to 1%, fit to 0.5 cm. Individual body controls use offsets from the base. **F6** cycles arrow and D-pad increments through 1×, 2×, 5× and 10×. Toggles, definition presets, NPC drafts, imported-model sliders and unrelated tools retain their previous input. These ranges describe the editor, with no guarantee of visible results.
* **Body → Regional fat / Regional muscle** adds a weighted change to the current shape. The regular whole-body sliders still set all parts together. Mixed means that individual values differ. The fraction reports available members. Both inputs must exist for a native fat pair. Delete or reset to zero removes the regional change while retaining later fine adjustments within the bounds. Undo and Redo include the offset. The separate imported model Body panel uses its own integer fit slots and mesh preview. Save fit keeps the resulting individual controls. Saved profiles store the shape only. On a fresh load that shape becomes the new starting point. This is visual shaping and does not change native fitness stats.
* **Character → Any person → NPC variants → Choose nearby adult** freezes up to eight eligible adults from the closest twelve candidates inside 4 m. The Camera label suggests an angle within about 20 degrees of the final camera direction. Walls and nearer people can obscure it. Select a numbered person, then confirm the private preview. The list shows distance and outfit ID. Rescan if the person changed, moved away or became unreadable. Capture nearest adult remains available. See [NPC variants](NPC-VARIANTS.md) for saving, sharing and preview limitations.
* **Saved characters → Save local diagnostic report** writes modmee_diagnostics.txt beside the plugin. The latest 32 distinct consecutive wardrobe events identify lead, actor handle, load, wardrobe revision and dress sequence. Item and variant IDs are hexadecimal. Selected and requested pairs can differ from observed ones. A variant means the same item was seen in a different state. Cleared entries and empty kinds represent explicit removals. Pending and incomplete records do not infer absence. At most 256 pair fields appear per record. The trace cannot restore anything. The existing checked wardrobe code retains control of recovery.

## Wet skin and motion for NPCs

Open **F5 → Character → Any person**, choose an adult, then open **Body**. For someone nearby, use **F5 → Character → The nearest person → Body**. Wait for the private preview to pass the adult check.

* **Wet skin** goes from 0 to 100%. Zero returns control to the game.
* **Motion (Jiggle)** shows **Breast bounce** and **Butt bounce** where the skeleton has both matching bones. **Bounce softness** and **Bounce settling** adjust enabled springs. Bounce needs movement and may be hard to see on the stationary copy. **Butt height** adjusts the resting position by up to 25 mm in either direction.
* Drag a slider or use Left/Right. Delete resets one slider. **Undo Wet skin or Motion** reverses the last change to these settings in this preview. **Return to Defaults** also resets the other Body sliders.

**Saved characters → Save current character** keeps a private copy. Confirm **Apply to all** twice within four seconds to update verified adults of the same model. World motion supports up to 24 simultaneous NPCs. Wet skin works independently of the available motion bones. The editor skips these effects during loading, swaps and cutscenes.

## Other people of a group

Many entries of **F5 → Someone's look** stand for a whole group of people with one name, and an entry gives you one of them. Since 0.42.7 you can choose another one. Seen right in the game on 24 December 2026.

Press such an entry once, and **Next person of this group** and **Previous one** stand under it, with the number of the person ("3 of 40"). They show the others in F5, one after another. Nothing is put on yet. **Put this one on** puts on the person you see, or the part your **Copy** mode names. **Stop looking** or Esc brings F5's own copy back.

Each person is made for a moment and checked as an adult first. Somebody the check cannot confirm is left out and never shown, and the line under the rows says how many were. For the whole look, the body and the head, one person of a group can be used at a time. Clothes, hair, makeup and the walk are copied once, from anybody.

`group_rows=0` in `modmee.ini` takes the rows away. 0.42.6 had them off and called the switch `group_people`; a line with that name does nothing any more.

## F5 menu scale

**F5 → Settings → Menu size** makes the menu smaller or larger: 60, 75, 100, 125 or 140 percent. 100 percent fits the game's window. For another value set `ui_scale` in `modmee.ini` (default `1.0`, from `0.3` to `2.0`). The file is read again when saved. On 4K displays where the menu looks too large, `0.6`–`0.75` suits most. Fonts, rows and click areas follow the same size. The menu grows only as far as its parts have room in the window, and it does not get smaller than half its size at 1080p.

## Package checks

The Universal and LMB packagers check the x64 loader, core and converter before packaging and again inside the ZIP, and `tools/package_characters.py` does the same for the character module. They reject unexpected dependencies, missing exports and swapped or truncated modules. These checks run at build time. Players need no extra tools.

## Verification

The offline suite uses simulated actors and disposable profiles. Live rendering, transitions, clipboard input and controller timing still need testing. The suite is in the source, not in the package: there `python tools/check_editor.py --all` runs all of it. See [REBUILD.md](REBUILD.md) for the Windows build.
