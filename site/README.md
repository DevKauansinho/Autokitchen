# Site AutoKitchen

Arquivos do site institucional, páginas de login/cadastro, endpoints PHP e
recursos visuais do projeto.

## Configuração do banco

O site não armazena credenciais do banco neste repositório. Configure estas
variáveis de ambiente no servidor PHP antes de publicar:

- `AUTOKITCHEN_DB_HOST`
- `AUTOKITCHEN_DB_USER`
- `AUTOKITCHEN_DB_PASSWORD`
- `AUTOKITCHEN_DB_NAME`

Importe `bd/autokitchen.sql` no MySQL/MariaDB para criar a tabela `usuarios`.
O dump contém apenas a estrutura, sem dados pessoais de teste.

O arquivo `app-tcc.zip` é o pacote do aplicativo disponibilizado pelo site.
