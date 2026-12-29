# Checking clothing and salon changes offline

Run from the source root with Python 3 and clang++ supporting C++20. No game, profile or external provider is required.

* `python3 tests/f5_confirm_cards.py` runs the wardrobe copy, Back, fit check, close list and profile view. The garment fixture supplies the game and the clock. A hover is temporary. Keep stays pending until the copy reports the garment. An interrupted fit cannot publish the draft. A later replacement on a settled copy does not change the profile.
* `python3 tests/f5_confirm_focus.py` drives the Studio with independent wardrobe and readback state. During a style change the detail shows Pending. Back goes to the list, and a second Back leaves it. A late result cannot open a detail page. Run `f5_worn_navigation.py` for F5 input and scroll, `f5_worn_styles.py` for the host reads, and `f5_worn.py` for existing layer and file checks.
* `python3 tests/f5_confirm_salon.py` separates the matched player dress from the script tick, then round-trips synthetic wardrobe lines. A matching preview and the next independent player dress are the existing purchase signal. Neither a shop hover nor ownership is enough. A callback during a scene, swap, load or open editor cannot create a receipt. Only a previously accepted receipt can wait for F5 or a busy look, for at most three seconds. A newer player dress or wardrobe edit supersedes it. No delayed native purchase is issued.

These tests establish what the plugin requests and saves with simulated inputs. Check player and mirror readback separately on Windows, including a real native salon transaction, before treating an issue report as resolved.
