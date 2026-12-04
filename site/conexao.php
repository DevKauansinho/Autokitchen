<?php
error_reporting(0);
header('Content-Type: application/json');
header("Access-Control-Allow-Origin: *");

if (session_status() === PHP_SESSION_NONE) {
    session_start();
}

require_once __DIR__ . '/config.php';
try {
    $conn = autokitchen_db_connect();
} catch (RuntimeException $error) {
    echo json_encode(["status" => "erro", "mensagem" => "Erro de conexao com o banco"]);
    exit;
}

if ($_SERVER["REQUEST_METHOD"] == "POST" && isset($_POST['acao'])) {
    $acao = $_POST['acao'];

    if ($acao === 'cadastro') {
        $nome = trim($_POST['nome']);
        $email = trim($_POST['email']);
        $telefone = trim($_POST['telefone']);
        $endereco = trim($_POST['endereco']);
        $senha = $_POST['senha'];
        $confirmar = $_POST['confirmar'];

        if ($senha !== $confirmar) {
            echo json_encode(["status" => "erro", "mensagem" => "As senhas nao coincidem"]);
            exit;
        }

        $s_hash = password_hash($senha, PASSWORD_DEFAULT);
        $stmt = $conn->prepare("INSERT INTO usuarios (nome, email, telefone, endereco, senha) VALUES (?, ?, ?, ?, ?)");
        $stmt->bind_param("sssss", $nome, $email, $telefone, $endereco, $s_hash);

        if ($stmt->execute()) {
            echo json_encode(["status" => "sucesso", "mensagem" => "Cadastro realizado!"]);
        } else {
            echo json_encode(["status" => "erro", "mensagem" => "Erro ao cadastrar. Email ja existe?"]);
        }
        $stmt->close();
    }

    if ($acao === 'login') {
        $email = trim($_POST['email']);
        $senha = $_POST['senha'];
        $stmt = $//conn->prepare("SELECT id, nome, senha FROM usuarios WHERE email = ?"); // REMOVENDO ERRO
        $stmt = $conn->prepare("SELECT id, nome, senha FROM usuarios WHERE email = ?");
        $stmt->bind_param("s", $email);
        $stmt->execute();
        $res = $stmt->get_result();

        if ($res->num_rows === 1) {
            $u = $res->fetch_assoc();
            if (password_verify($senha, $u['senha'])) {
                $_SESSION['usuario_id'] = $u['id'];
                $_SESSION['usuario_nome'] = $u['nome'];
                echo json_encode(["status" => "sucesso", "mensagem" => "Bem-vindo!"]);
            } else {
                echo json_encode(["status" => "erro", "mensagem" => "Senha incorreta"]);
            }
        } else {
            echo json_encode(["status" => "erro", "mensagem" => "Email nao encontrado"]);
        }
        $stmt->close();
    }
}
$conn->close();
?>
