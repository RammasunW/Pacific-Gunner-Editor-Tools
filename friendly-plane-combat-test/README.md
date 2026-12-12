# Friendly aircraft combat test

Launch `game\Record air combat.exe`, load Game 9, and choose Okinawa Selection - Water On at the former Leyte slot. Keep the recorder open and let the scenario run at least two minutes before closing the game. The recorder writes a timestamped combat-track CSV in the game folder.

The scenario has three formations of five Wildcats, three enemy Zeroes, one enemy cruiser, one small bunker, one large bunker, and eight observers. The Wildcats use friend_plane_machine_gun. Observer entities' own weapons are disabled in this test copy. The bunkers' positions are experimental and have not been visually checked against the terrain; if they are hidden, report it. The executable retains the prior friendly targeting and marker experiments.

The recorder samples positions, type, state and health of aircraft, enemy ships, and enemy structures. It does not record projectile ownership or target choices, so health loss and disappearance alone cannot identify the attacker or prove destruction. Entity addresses can be reused. The scenario and recorder have not been tested in gameplay.
