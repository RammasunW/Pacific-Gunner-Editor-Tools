$planes=@(@(4,'High'),@(6,'High'),@(8,'High'),@(10,'High'),@(12,'High'),@(13,'High'),@(15,'High'),@(17,'high'),@(19,'High'),@(21,'High'),@(23,'High'),@(25,'High'),@(26,'High'),@(27,'High'))
foreach($plane in $planes){ node 'phsad-model-research\ship-import.js' $plane[0] $plane[1] }
