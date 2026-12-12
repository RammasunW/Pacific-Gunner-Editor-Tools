$ships=@(@(30,'high'),@(31,'High'),@(32,'high'),@(33,'high'),@(34,'High'),@(35,'high'),@(36,'High'),@(37,'High'),@(38,'High'),@(39,'Group01'))
foreach($ship in $ships){ node 'phsad-model-research\ship-import.js' $ship[0] $ship[1] }
