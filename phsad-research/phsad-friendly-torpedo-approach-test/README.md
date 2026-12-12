# Friendly torpedo approach test

Double-click `Choose targeting test.cmd`, choose the ship-and-aircraft test, load Game 9 and select Okinawa Selection - Water On. The focused scenario includes an A-20, TBF, Ki-43 and Yamato, plus sky, water, player ship and observers. Keep the recording window open and allow several minutes for an approach.

The previous payload recording contained no special torpedo entities even though both friendly aircraft passed within the weapon's nominal range of Yamato. The recorder does not record each aircraft's definition or target choice, so that observation alone does not prove which condition stopped the TBF.

This test changes one branch inside the torpedo-class approach routine that previously admitted enemy aircraft but skipped friendly aircraft. It now admits the matching friendly-plane class as well. Enemy behavior and the targeting filter remain unchanged. The previously reported successful friendly bomb behavior and experimental air-to-water transition are retained. The hook location and all executable differences were checked structurally, but the approach, torpedo release, water transition, allegiance and damage have not been tested in gameplay.

A new `payload-track-*.csv` is written in the game folder when the game closes. It samples type-18 torpedo entities; subtype 1 is the air stage and subtype 2 the water stage. This is diagnostic evidence of stage transitions, not proof of ownership or damage. If the TBF still does not release, the newest CSV and debug.txt can help identify the next condition.
