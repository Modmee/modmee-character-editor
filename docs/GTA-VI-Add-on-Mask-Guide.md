# How to add a custom mask to GTA VI with Modmee

This guide follows the Smiley B1, M1 and S1 prototype for offline use on Windows. The goal is to add a selectable mask while keeping every original wardrobe item available.

## Choose your starting point

**You have an installed mask.** Go to [step 7](#7-add-optional-search-labels) to give it a searchable name and test it. First check whether the mask already appears under Masks with a generic label and an eight-digit ID.

**You have a 3D model.** Start here. You need a compatible drawable exporter, a wardrobe table editor and an archive writer that can add new resources. A name in a text file alone cannot register a model.

The prototype used a customized Modmee 0.34.0 build, ViceRPF 0.3.4 and local Python and Rust tools. The local tools are separate from the [Modmee source project](https://github.com/Modmee/modmee-character-editor). This guide documents the data and checks needed to reproduce the workflow. It does not include a converter or game assets.

## 1. Prepare a reversible workspace

Close the game. Back up the active mod archive, plugin configuration, saved characters and any existing label file. Record the game build and file hashes. Keep an untouched copy of the original archive and write all changes to a staging folder.

Use a model you have permission to modify. Start with one mask and one compatible character. The project tested Jason. Validate other head shapes separately.

## 2. Prepare the mesh in Blender

Keep the mask shell, straps and fasteners together. Remove any source head or neck fragments. Align the eye openings, nose and jaw to a reference head using translation, rotation and uniform scale. Keep a copy of the original silhouette for comparison.

Check outward normals, UVs and material assignments. Bind rigid parts to the reference head bone and inspect the weights. Rotate the head and check the profile, back and underside for clipping. Export only the intended parts and the required rig data.

## Build and register the mask

## 3. Reserve a unique name and three item IDs

Use a lowercase stem unique to your pack. The B1 example used `mh1_smiley_b1`. Its three records form a chain from the selectable item to the fit record and then to the base model. Generate the 32-bit JOAAT IDs from these names.

**Selectable item** `mh1_smiley_b1` → `A42143DC`

**Fit record** `mh1_smiley_b1_fit` → `C0A6AAC5`

**Base record** `mh1_smiley_b1_base` → `C24791D3`

Check all three IDs against the stock catalog and other add-ons. If any collide, change the stem and regenerate the IDs. The drawable uses a separate 64-bit resource hash. Use the exporter’s `name64` function for that reference.

## 4. Export the native drawables

Export the base, high and low variants using the same rig and material layout. For B1 the filenames are `mh1_smiley_b1.zdd`, `mh1_smiley_b1+hi.zdd` and `mh1_smiley_b1+lo.zdd`. The prototype reused the full mesh at all three levels.

Embed a separate 2048 × 2048 BC1 diffuse texture with 12 mip levels in each variant. Reopen the files and compare positions, triangle indices, UVs, bone weights and decoded textures with the source. Check that different masks have different texture data.

## 5. Add records to the staged archive

**Wardrobe catalog.** In this build, `f06b207fe115dd02.zmt` holds the item records. Copy a compatible full-mask chain under the three new IDs. Use slot `7505EF42`. Link item to fit, fit to base and base to zero. Copy each state array before editing its nonzero model references to point to your drawable.

**Rig mapping.** In `c419b81c266730c4.zmt`, register the new drawable hash using a compatible full-mask rig mapping. Keep existing keys. Rebuild lookup entries, counts and checksums with your table editor.

**Model storage.** Add all three files inside `c419b81c266730c4.rpf` within the staged `packs.rpf`. Confirm these paths against your build first. The inner archive and the rig table share a stem but have different extensions.

### Register independent textures

The first three Smiley masks in revision 9 reused stock texture keys and replaced the corresponding images. The following steps describe the revision 10 offline test on Jason. Table names and counts are specific to that build.

1. Assign each variant a unique diffuse key such as `mh169_001_diff`. Update the populated diffuse references in the new item's wardrobe states to the hash of that key. Keep the donor's other material channels intact.
2. Register each new hash in the first lookup section of `bda18a7164cf9628.zmt` inside `packs.rpf`. Rebuild the lookup buckets and checksum. The section grew from 188 to 357 entries. Reopening all three sections confirmed that the 532 original entries retained their values.
3. Use the 1024 × 1024 mip of the embedded 2048 × 2048 BC1 image for the external texture. Store it under the same key in the appropriate database under `Larp\mods\rpf\data\ttdb\peds\`. The test used four files, `ttdb_peds_0_3.ttpf` through `ttdb_peds_3_3.ttpf`. Reopen the databases, compare each image with its model's mip and verify the original entries.
4. Install the matching archive and four databases together with the game closed. Merge other mods that use these paths before deployment. Keep a backup of all five files and restore them together if rolling back. Mixing revision 9 databases with revision 10 references breaks the key mapping.

## Install, name and verify the mask

## 6. Verify before launching

Run a deep archive check and extract the edited tables again. Confirm every stock record is unchanged, each mask adds three records and each new model reference resolves. For three masks, the example catalog grew from 19,827 to 19,836 records.

With the game closed, place the verified overlay at `Larp\mods\rpf\packs.rpf` in a compatible offline setup. If another pack uses this path, merge the additions into a staged copy and verify again. Keep the original game archive untouched.

## 7. Add optional search labels

Use a build that supports the label file described in [Modmee PR #57](https://github.com/Modmee/modmee-character-editor/pull/57). Create `modmee_masks.tsv` beside `modmee.asi` in the plugins folder. Each line contains the selectable item ID, one literal tab and a name. Replace the sample IDs with your own.

```tsv
A42143DC	Manhunt Smiley B1
C9A55093	Manhunt Smiley M1
80DEBD4F	Manhunt Smiley S1
```

Use 1–53 ASCII characters. Letters, digits, spaces, underscores, hyphens, periods and parentheses are accepted. Keep the file at or below 64 KiB. The first valid name per ID wins. Existing built-in names take priority.

## 8. Check the result on the character

Restart offline. Open **F5 → Masks** and search for the name or ID. Select **All masks off** between trials. Compare the front and profile of each mask under the same lighting. Check that a stock mask still works.

**Listed but invisible.** Check the fit chain, slot and external texture references. In the prototype, an unresolved texture reference prevented the item from staying equipped.

**All masks look identical.** Trace the diffuse key from the wardrobe state through the lookup table to the external image. Compare the rendered pattern with the decoded image. Revision 10 reused compatible wardrobe templates with independent keys. The visor on 020, goggles on 029, skull on 036 and patterned strap on 041 matched their respective textures.

**Fit and visibility.** Check `modmee.log` for the selected ID on Jason with `after apply, present in captured outfit=1`. This confirms inclusion in the preview outfit only. Inspect the cheeks (020), ears (036) and strap clearance (041) from the front and side. Revision 10 used a rigid head attachment and aligned openings to Jason's eye height of 703 mm in the reference model. Adjust each mesh individually. If body parts disappear, compare the unmasked character before and after removal and inspect the copied wardrobe visibility settings. The cause of the reported missing parts remains unconfirmed.

**Startup fails.** Stop testing. With the game closed, restore the previous overlay and plugin files from backup. Confirm that the original setup loads before retrying.
