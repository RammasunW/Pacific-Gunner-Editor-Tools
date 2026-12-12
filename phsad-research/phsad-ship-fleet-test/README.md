# PhSaD fleet test

Launch `game\Record air combat.exe`, load Game 9, and select Okinawa Selection - Water On at the former Leyte slot. Eleven ships are arranged in three nearby rows. The recorder is inherited from the aircraft test and is not required to judge ship appearance; this scenario has not been tested in gameplay.

Japanese: Akagi and Kaga (carrier), Yamato and Nagato (battleship), Chokai (cruiser), Yukikaze (destroyer). American: Yorktown (carrier), Iowa (battleship), Indianapolis (cruiser), Johnston (destroyer). The separate TBoat asset has no craft side or class definition, so it is provisionally placed as an enemy patrol boat with destroyer weapons, adjusted small collision bounds, and destroyer life.

Ship entities are separate definitions cloned from matching original Pacific Gunner class definitions, including weapons and life. Models were scaled to approximate the corresponding original ship-class lengths. Yamato uses the previously refined model; all other fleet conversions are preliminary. Secondary textures, transparency, animations, waterline, scaling, part placement and collisions may need adjustment. The allied and enemy ships can fire at each other. Placement has not been checked against terrain or gameplay entity limits. The earlier plane combat test and original game definitions remain unchanged.

Yukikaze rigging update: replaced three solid triangular source panels with narrow strips approximating their longest edges. The previous model is saved as yukikaze-before-rigging.x. This is an approximation and has not been visually checked in game.

Enemy carrier collision update: Akagi and Kaga now use flight-deck-height hull boxes spanning their converted model width and length; inherited upper-structure boxes remain in place. The deck heights are estimated from horizontal mesh surfaces and require gameplay verification.

Yorktown collision update: the hull box now spans the converted flight deck's estimated width and height, matching the earlier enemy-carrier correction. It requires an in-game check.
