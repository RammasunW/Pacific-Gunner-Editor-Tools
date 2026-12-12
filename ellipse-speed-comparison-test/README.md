# Expanded friendly aircraft battle

Launch `game\Record expanded battle.exe`, load Game 9, and select Okinawa Selection - Water On. Keep the recorder open while watching and shooting friendly aircraft, and close the game when finished. The recorder creates a new `friendly-battle-*.csv` in the game directory.

The scenario has 15 friendly aircraft (five P-38, five TBF, five B-17), 15 enemy fighters (five each Ki-43, Ki-84 and A6M), five enemy ships (Yamato, Nagato, Chokai, Yukikaze and Akagi), one friendly Iowa, eight selectable observers, sky, water and player ship. Planes can still collide with observers. Their routes and the large fleet have not been tested for congestion, entity limits or gameplay.

The previous recording showed many friendly aircraft going below zero health while their state remained active. This build routes an active hybrid friendly plane at zero health through the game's normal immediate destruction/effect path, without using the enemy-plane kill counter branch. It retains the previous collision filter changes, enemy ship target experiment, provisional imported aircraft collision spheres, ship rocking reduction, and torpedo code. This death handling is not verified in gameplay and friendly-fire scoring is not established; stock friendly AI ammunition is still not allowed to hit these planes by the new collision hook. It does not promise a falling wreck.

Recorder samples positions, health, state, orientation and global collision/ship-target counters. It does not identify projectile owner or prove what caused a hit or disappearance. A changed state or disappearance can be missed between samples, and memory addresses can be reused. Use visible events with the trace. The hitbox sizes and all new changes remain experimental.

The new executable is based on the preceding friendly-collision test (SHA-256 B6BB4F3A365D306673E4434DE260BC4045999E2E21B2DE9D713F1F6227776275); its new hook bytes and branch targets were verified. The executable and expanded scenario have not been tested in gameplay. New executable SHA-256 C939D1A4A093ADF8CD574EAB3F82089F4490CA1593091DF7DA5546141D7484C5.
