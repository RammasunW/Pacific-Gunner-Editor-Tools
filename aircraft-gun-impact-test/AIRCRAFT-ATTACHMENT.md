# Named aircraft gun attachment test

Launch `game\PacificGunner-aircraft-attachment.exe`, load Game 9, and choose
**Okinawa Selection - Water On**. There is one friendly B-29 with a selectable
3-inch gun and two observer stations. The west observer is available first;
the plane's station is created shortly after the aircraft. There are no enemies.

The level demonstrates the commands:

```text
event_add_entity3: 0.25 friend air_b29 FrPa01a f0 1 id=plane_one
event_add_entity_gun: 0.50 friend ellipse_observer ellipse_observer_south Blg_155 0 attach_to=plane_one gun_type=3_inch
```

`id=plane_one` identifies the aircraft spawned by that event. The later gun
event uses `attach_to=plane_one` to find the live aircraft and creates its
player station without spawning another physical entity. The `ellipse_observer`
and `ellipse_observer_south` fields satisfy the game's existing gun event
format; they do not create a sandbag for an attached gun. `Blg_155` supplies
the existing station's visuals and aiming configuration, while `gun_type`
chooses the weapon. The mount position is currently fixed at local (0, 2, 0).

The aircraft must already have spawned and be alive when the attachment event
runs. IDs refer to individual spawn events; repeated IDs are invalid. Existing
ship attachments continue through the prior ship code. Aircraft stations copy
the owner's transform and health, are removed when their aircraft disappears,
and track the station's projectiles to avoid hitting their own aircraft. Other
stations retain friendly fire. Multiple named aircraft and station ownership
were exercised in standalone checks, but the new executable has not yet been
tested in gameplay.

The previous test build is unchanged. `build-aircraft-attachment.ps1` rebuilds
the executable from the exact friendly-battle-v2 baseline using MinGW.
