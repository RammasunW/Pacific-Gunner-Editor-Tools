# Ship motion test

Launch `game\PacificGunner-all-ships-motion.exe`, load Game 9 and select
**Okinawa Selection - Water On**. An LCS and a PT boat are near the observers
for comparison, and the aircraft battle from the preceding build remains.
Alternatively, `game\Record ship motion.exe` launches this build and records
entity positions, health and orientation matrices in the game directory.

The ship motion controller now applies the previous large-ship rocking scale
(25% of both computed rocking angles) to friendly and enemy ships regardless
of their size or whether they use a custom movement option. The game's
`a_lcs` and `j_lcs` entities are excluded by name and keep the controller's
original rocking angles. The change does not intentionally alter translation
or turning. Other animation or movement paths are outside this hook.

The selection and actual injected movement hook were checked with friendly
and enemy LCS, small ships, a large ship and a non-ship. The aircraft attachment,
friendly-fire and impact code also passed its standalone checks. This build
and its added comparison ships have not yet been tested in gameplay. The
preceding aircraft impact build remains unchanged.
