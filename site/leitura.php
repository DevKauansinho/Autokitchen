
<?php
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/config.php';

try {
    $conn = autokitchen_db_connect();
} catch (RuntimeException $error) {
    http_response_code(500);
    echo json_encode(["erro" => "Falha na conexão com o banco"]);
    exit;
}

$sql = "SELECT id, status FROM dispositivos";
$res = $conn->query($sql);

if (!$res) {
    http_response_code(500);
    echo json_encode(["erro" => "Falha ao consultar dispositivos"]);
    $conn->close();
    exit;
}

$estados = [];

while ($row = $res->fetch_assoc()) {
    $estados[(string)$row['id']] = (int)$row['status'];
}

echo json_encode($estados);

$conn->close();
?>
