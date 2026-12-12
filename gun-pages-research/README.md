# Twenty gun positions: initial work

This folder contains page bookkeeping, extended storage and diagnostic hooks.
An isolated experimental build now attempts up to 20 gun positions; it is
not yet gameplay-verified and is not the regular game launcher.

Baseline: `ellipse-speed-comparison-test/game/PacificGunner-ellipse-speed-test.exe`.
The terrain-minimap launcher runs the corresponding radar diagnostic copy;
its existing fallback and plugin also need to remain compatible.

The allocator at 0x4b6cf0 scans ten station records and returns -1 when full.
The records at game+0x2c878 have stride 0x11c; record 10 would begin at
game+0x2d390, the current radar center. Player weapon records start at
player+0x450, stride 0x117c; record 10 would begin at player+0xb328, the
current selection field. Neither embedded block can grow in place.
The player's constructor and destructor explicitly initialize and destroy ten
0x117c-byte objects, so an implementation must establish their internal
ownership and lifetime rather than treating the bytes as freely copyable.
The score-panel page indicator is intended to go below the score, as in the
user's gameplay screenshot; the existing gun controls and bars stay in place.

The existing HUD loops over ten positions and labels them 1–9 and 0. Existing
ship and plane attachments also store ten owner associations; owner identity,
damage, cleanup, projectile protections, moving transforms, ammo and HUD
lookup all need to use a logical station identity beyond ten. The design for
connecting extended storage to original machine code is not yet established.
Simply switching the displayed page or copying partially understood objects
cannot make more stations safe.

`gun_pages.c` implements independent 0–19 logical IDs and two pages of ten.
It does not create, update, destroy, or store the game's station records.
`extended_storage.c` separately reserves ten station and weapon records,
maps old slots to the original objects and new slots to the extra objects,
and accepts lifecycle callbacks. `engine_lifecycle.c` supplies wrappers around
the constructors and destructors the original game uses at 0x401c21,
0x4028b0, 0x401f6e and 0x401bd6. A runtime probe observed all 20 constructors
and destructors return without changing the first ten records or the outer
canaries. The corrected four-byte contiguous layout has now also completed
the constructor/destructor probe with intact canaries and unchanged original
records. Exception behavior and
long-lived use of the constructed records remain unverified.
The separate `Preview page indicator.exe` and `terrain-gunpage-preview.dll` in
the speed-comparison game folder are a visual experiment only. The original
`PAGE PREVIEW` text appeared in game but was clipped on the left. The hook now
draws `PAGE 1/2` farther right. The caption is static: the second page does not
yet work. The regular terrain-minimap launcher is unchanged.
`audit_station_access.py` inventories likely direct references in the known
executable. Its output is a starting point for manual review, not a complete
or verified patch list.

`station-access-candidates.tsv` is the initial audit for the baseline. It
contains 271 station-stride, 46 weapon-stride, 263 station-field and 51
selected-slot candidates. These overlap, include possible false positives,
and do not include indirect references. They cannot safely be patched as a
batch. The existing constructors create ten weapon objects, while the
destructor tears down ten; expanding allocation also requires compatible
construction, destruction, and owner/reference handling.

`allocator-routing-candidates.json` enumerates 151 stride instructions in
the allocator. `allocator_routes.s` and `index_offsets.c` supply candidate
register/offset routes; they pass standalone 20-slot checks but have not been
installed in the game. `simulate_allocator_rewrites.py` checks byte-level
replacement using synthetic addresses entirely in memory. It does not prove
all candidates are semantically safe, and it changes no executable. The rest
of gameplay, UI and attachment code remains outside the allocator and also
requires routing.

The ten-slot allocator-routing diagnostic has since been run in a real level:
the user reported normal switching and firing, and the trace recorded 194
station routes, 20 weapon routes, and zero invalid routes. This verifies the
original ten-slot path only; it does not verify positions 11–20.

`event_add_ammo` dispatches through 0x4804ac to 0x4b67b0. That function has
its own ten-position check, a station-health access and six weapon-record
stride accesses (including an ESI destination). The separate ammo probe keeps
the ten-slot limit and routes those seven existing accesses. The user reported
normal ammo behavior and confirmed the page label stayed green at low ammo.
The trace confirmed that the ammo probe installed and reported no invalid
routes.

The HUD draws exactly ten sprite positions in its loop at 0x47b00c. It
separately reads station health at 0x47b136/0x47b144, obtains activity and
ammo through 0x402711/0x403a8f, and compares its displayed slot against the
selected station at 0x47b25a. The sprite index must remain 0–9 while these
data accesses use page*10 plus that index. `hud_mapping.c` and the HUD-specific
ECX/EDI station routes model this distinction; standalone checks cover both
pages. They are not yet installed into the game, and ammo/activity lookups,
selected highlighting, input, destruction and ownership still need routing.
The separate `Diagnose gun HUD.exe` now probes the two health reads on page
one only; it does not enable extra guns. The user confirmed normal switching
and health bars, and its runtime trace reported no invalid routes.
`hud_page_routes.s` contains HUD-only adapters for translating activity/ammo
getter arguments and the selected-button comparison. Both-page argument and
comparison checks pass in a standalone harness. A separate page-routing
diagnostic installs these adapters and routes the underlying getters at
0x4b6ac0 and 0x4b6ba5, while keeping page one and the ten-position limit. The
user confirmed normal switching, firing, ammo and health bars; its runtime
trace reported no invalid routes. Positions 11–20 remain untested in the game.

The pending automatic gun-switch path loops over exactly ten weapon records
at 0x4b3f7c, and its selection is committed through 0x460ffb/0x4a4f30. Ship
and plane attachment registries also have independent ten-slot limits and
direct record accesses. They must be addressed before raising the allocator
limit; changing just the HUD or the selected-slot integer is unsafe.

`player_sites.generated.h` records 37 candidate station/weapon accesses used
by the player aim, camera, ammo and switching paths. Their bytes were checked
against the radar baseline, and a diagnostic patches them while retaining the
original limit. The isolated patch-table and 20-record route tests pass. The
diagnostic installed in game; the user confirmed aiming, firing, damage and
automatic switching behaved normally, and the trace showed no invalid routes.

`extended_station_ops.c` provides record-relative ship/plane health, yaw,
offset and transform operations. A standalone test covers all 20 records and
invalid IDs. `ship_station_override.c` can replace the original ship helper
functions; a comparison against the original helpers for all ten legacy
slots and a patch-table test pass. `Diagnose ship gun positions.exe` includes
the replacements and lifecycle probe, with the playable limit still ten; the
user confirmed that a moving ship's gun worked normally. The ship ownership
array has also been moved to 20-slot storage while retaining its ten-slot
loop limits; the user confirmed the relocation diagnostic worked normally.
`player_limits.c` describes six byte-checked changes for player loops,
including the all-guns-destroyed check, cycling wraparound and automatic
fallback. They pass a baseline test but are not installed; other game paths
still require adaptation. Another 29 firing, camera and ammunition access
candidates are captured in `fire_sites.generated.h`; their proposed patch
table passes isolated checks. The user confirmed normal firing and camera in
the ten-position firing diagnostic, which reported no invalid routes.

The number-key selection code at 0x4b2e59–0x4b2fb6 does not use an index:
it contains ten separate hard-coded weapon-activity reads. Translating only
the final selected number would therefore fail for an empty first-page slot
and an occupied second-page slot. `digit_selection.c` replaces those checks
with page-aware lookup; a standalone test verifies all 20 keys, empty slots
and multiple-key priority. This logic is not yet hooked into the game.
`Diagnose gun number keys.exe` includes an experimental hook that uses this
logic on page one only, retaining the ten-gun limit. Its frame/return and
patch-byte harnesses pass, and the user confirmed number keys worked in-game.

`storage_session.c` models construction, route binding, failure rollback and
teardown across repeated levels, including reused game/player addresses.
Standalone lifecycle checks pass. `Diagnose gun level lifecycle.exe` now
constructs and binds unused extra records just before first gun creation. The
first diagnostic unbound them at EventManager::DeleteAllEvents, and the user
confirmed two level loads. Further tracing showed the game clears player gun
records *after* that event cleanup; therefore the newer cleanup-order probe
keeps them bound through the player's clear operation and destroys them after
it. The user reported normal gameplay, but the trace showed event cleanup can
occur without the player-clear hook. A revised diagnostic therefore keeps the
old records bound until player clear *or* until just before the first gun
spawn after event cleanup, whichever occurs first. Standalone tests cover both
orders; the user confirmed normal gameplay across two level loads, and the
trace confirms destruction and reconstruction at the second spawn. The extra
records remain unused, so none of these checks establishes safe cleanup of
live extra guns.
The aircraft ownership array has also been relocated to 20-slot storage.
`Diagnose plane gun positions.exe` includes this relocation and replacements
for aircraft transform and health lookups, retaining the ten-slot limit;
standalone checks pass and the user confirmed the aircraft gun worked in-game.
`ship_owner_limits.c` and `plane_owner_limits.c` prepare bounds changes for
twenty owners; they are installed only in the isolated experiment. The aircraft transform replacement
now handles 20 records in standalone checks. The radar has ten physical marker positions, so
`radar_label_override.c` constructs a ten-owner view for the displayed page
and `radar_install_probe.c` maps position, activity, ammo and health lookups
to logical IDs. Standalone checks cover both pages. The separate
`Diagnose paged gun radar.exe` probed page one in gameplay, and the user
confirmed normal markers. It does not enable page switching or extra guns.
`core_station_install_probe.c` additionally prepares logical-index routes for
the current gun's HUD, radar origin, and destruction/removal; its diagnostic
passed the user's health and automatic-switch check, with no invalid routes
in the trace.
Thirty-eight additional world-object station routes passed byte-level checks
and the user confirmed normal world interactions with the ten-gun diagnostic.
Five remaining weapon lookup/clear routes and the engine's 20-slot allocation
and ammo limits have been prepared and tested against the baseline; the
limit changes are installed only in the isolated experiment. The original clear-all loop stays at ten
until behavior before extra-record construction is accounted for.
The page-caption assembly selects `PAGE 1/2` or `PAGE 2/2` from the current
page; the user confirmed this in the page-control diagnostic.

`twenty-gun-position-test/game/Experimental 20 gun positions.exe` runs an
isolated copy of the resources. Game 9 Guadalcanal is now a 20-observer level
without enemies; each station gets ammunition. The user confirmed the first
two extra guns could be selected and fired, and the trace reported zero
invalid routes. `gun-twenty-test.log` records activation, and the route log
counts extended record accesses and invalid accesses.

`Experimental 20 guns full radar.exe` is the follow-up build in that same test
folder. It expands the minimap's temporary position buffer to twenty entries
and draws both pages together: the first page retains 1–9 and 0, while the
second uses 11–20. Its buffer-address, x87 load, patch-table and owner-view
checks pass; the user confirmed both pages' markers stay visible in gameplay.
`Experimental 20 guns compact radar.exe` reduces the width of two-digit
labels to 72% of their previous width while keeping single-digit labels at the
original size. Its hook and installation tests pass; in-game appearance and
all 20 gun positions were confirmed by the user. The runtime trace recorded no
invalid routes. The 20-position test uses stationary observers; ship and plane
attachments on the second page have not yet been tested in gameplay.
Run its standalone checks with:

```
gcc -std=c99 -Wall -Wextra -Werror gun_pages.c test_gun_pages.c -o test_gun_pages.exe
test_gun_pages.exe
```
