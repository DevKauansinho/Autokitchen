<?php
session_start();

// Verifica se o usuário está logado
if (!isset($_SESSION['usuario_id'])) {
    header("Location: login.html");
    exit;
}

require_once __DIR__ . '/config.php';
try {
    $conn = autokitchen_db_connect();
} catch (RuntimeException $error) {
    http_response_code(500);
    die("Erro ao conectar ao banco de dados.");
}

// Obtém o ID do usuário logado
$userId = (int) $_SESSION['usuario_id'];

// Consulta os dados do usuário
$sql = "SELECT nome, email, telefone, endereco
        FROM usuarios
        WHERE id = ?";

$stmt = $conn->prepare($sql);

if (!$stmt) {
    die("Erro ao preparar a consulta.");
}

$stmt->bind_param("i", $userId);
$stmt->execute();

$res = $stmt->get_result();
$dados = $res->fetch_assoc();

// Verifica se o usuário existe
if (!$dados) {
    echo "Usuário não encontrado.";
    $stmt->close();
    $conn->close();
    exit;
}

// Função para exibir os dados com segurança
function escapar($valor) {
    return htmlspecialchars(
        (string) ($valor ?? ''),
        ENT_QUOTES,
        'UTF-8'
    );
}

// Inicial do nome
$nome = $dados['nome'] ?? '';
$inicial = mb_substr($nome, 0, 1, 'UTF-8');
?>

<!DOCTYPE html>
<html lang="pt-br">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">

    <title>Meu Perfil - AutoKitchen</title>

    <style>
        * {
            box-sizing: border-box;
        }

        body {
            background: #121212;
            color: white;
            font-family: Arial, sans-serif;
            display: flex;
            justify-content: center;
            align-items: center;
            min-height: 100vh;
            margin: 0;
            padding: 20px;
        }

        .profile-card {
            background: #1e1e1e;
            padding: 30px;
            border-radius: 15px;
            text-align: center;
            box-shadow: 0 10px 30px rgba(0, 0, 0, 0.5);
            width: 100%;
            max-width: 400px;
            border: 1px solid #333;
        }

        .user-icon {
            width: 70px;
            height: 70px;
            background: #f97316;
            border-radius: 50%;
            margin: 0 auto 20px;
            display: flex;
            align-items: center;
            justify-content: center;
            font-size: 30px;
            font-weight: bold;
            color: white;
        }

        h1 {
            font-size: 22px;
            margin-bottom: 20px;
        }

        .info-box {
            text-align: left;
            background: #020617;
            padding: 20px;
            border-radius: 10px;
            margin-bottom: 20px;
            overflow-wrap: anywhere;
        }

        .info-item {
            margin-bottom: 12px;
            border-bottom: 1px solid #333;
            padding-bottom: 10px;
        }

        .info-item:last-child {
            margin-bottom: 0;
            border-bottom: none;
            padding-bottom: 0;
        }

        .info-label {
            display: block;
            font-size: 11px;
            color: #f97316;
            font-weight: bold;
            text-transform: uppercase;
            margin-bottom: 5px;
        }

        .info-value {
            font-size: 15px;
            color: #ddd;
            overflow-wrap: anywhere;
        }

        .btn-group {
            display: flex;
            justify-content: center;
            gap: 10px;
            flex-wrap: wrap;
        }

        .btn {
            padding: 10px 20px;
            border-radius: 8px;
            cursor: pointer;
            font-weight: bold;
            text-decoration: none;
            font-size: 14px;
            display: inline-block;
            transition: opacity 0.2s;
        }

        .btn:hover {
            opacity: 0.8;
        }

        .btn-home {
            background: #333;
            color: white;
        }

        .btn-logout {
            background: #ff4444;
            color: white;
        }

        @media (max-width: 350px) {
            .profile-card {
                padding: 20px;
            }

            .btn {
                padding: 10px 14px;
            }
        }
    </style>
</head>

<body>

    <div class="profile-card">

        <div class="user-icon">
            <?php echo escapar($inicial); ?>
        </div>

        <h1>Meu Perfil</h1>

        <div class="info-box">

            <div class="info-item">
                <span class="info-label">Nome</span>
                <span class="info-value">
                    <?php echo escapar($dados['nome']); ?>
                </span>
            </div>

            <div class="info-item">
                <span class="info-label">E-mail</span>
                <span class="info-value">
                    <?php echo escapar($dados['email']); ?>
                </span>
            </div>

            <div class="info-item">
                <span class="info-label">Telefone</span>
                <span class="info-value">
                    <?php echo escapar($dados['telefone']); ?>
                </span>
            </div>

            <div class="info-item">
                <span class="info-label">Endereço</span>
                <span class="info-value">
                    <?php echo escapar($dados['endereco']); ?>
                </span>
            </div>

        </div>

        <div class="btn-group">
            <a href="index2.html" class="btn btn-home">Home</a>
        </div>

    </div>

</body>
</html>

<?php
$stmt->close();
$conn->close();
?>