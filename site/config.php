<?php

function autokitchen_db_connect(): mysqli
{
    $host = getenv('AUTOKITCHEN_DB_HOST');
    $username = getenv('AUTOKITCHEN_DB_USER');
    $password = getenv('AUTOKITCHEN_DB_PASSWORD');
    $database = getenv('AUTOKITCHEN_DB_NAME');

    if ($host === false || $host === '' ||
        $username === false || $username === '' ||
        $password === false ||
        $database === false || $database === '') {
        throw new RuntimeException('Configuração do banco de dados ausente.');
    }

    mysqli_report(MYSQLI_REPORT_OFF);
    $connection = new mysqli($host, $username, $password, $database);

    if ($connection->connect_error) {
        throw new RuntimeException('Não foi possível conectar ao banco de dados.');
    }

    if (!$connection->set_charset('utf8mb4')) {
        throw new RuntimeException('Não foi possível configurar a conexão com o banco.');
    }

    return $connection;
}
