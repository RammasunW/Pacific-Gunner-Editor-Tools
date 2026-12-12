# Aircraft gun battle test

Launch `game\PacificGunner-aircraft-gun-battle.exe`, load Game 9, then choose
**Okinawa Selection - Water On**. To record aircraft health and positions while
playing, launch `game\Record aircraft gun battle.exe` instead and leave its
window open until the game is closed. The CSV in the game folder records
samples; it does not identify what caused damage.

The test has two observer guns, formations of three B-29s, five P-38s, three
TBFs, and three B-17s, with one selectable gun attached to each formation
leader. The guns are a 3-inch gun, two .50-calibre guns, and a 40 mm gun,
respectively. Ten enemy fighters arrive at 12 seconds; two enemy ships arrive
at 25 seconds. There is no promise that all formations survive or engage each
other in a particular order.

If a player projectile reaches the aircraft whose gun station is selected,
the collision is ignored. This also applies when the projectile was fired from
another station before switching. Shots from an aircraft's own station remain
protected after switching away. Other aircraft can still be hit by friendly
fire; enemy ammunition is not affected by this selected-station rule.

The test changes friendly aircraft health from 16 to 80 for P-38, 120 for TBF,
180 for B-17, and 240 for B-29. These are starting values for gameplay testing,
not established balance: the data lists enemy fighter gun damage as 6 and
enemy 20/40 mm damage as 15/20. Actual survival depends on hit rate and the
game's damage calculations. Other aircraft definitions are unchanged.

The selected-station logic and preservation of other collision behavior were
tested in a standalone harness. This executable and crowded battle scenario
have not been tested in gameplay. The earlier aircraft attachment test is
unchanged.
