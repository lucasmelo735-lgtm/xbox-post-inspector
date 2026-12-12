# Salvamento no computador (v0.3-dev)

Autorize uma pasta no Chrome/Edge antes de abrir a serial. Cada conexão gera um TXT RAW exclusivo, com horário UTC, modelo, OS opcional e identificador aleatório. A aplicação confirma o offset somente após fechar o arquivo; falha mantém dados em RAM e exibe erro. A opção de tentar novamente repete o mesmo bloco. Não há garantia de persistência em queda de energia, fechamento abrupto, ou falhas fora do navegador. A permissão da pasta é por abertura da página nesta versão. A exportação manual continua disponível.

O log salvo é o texto recebido pela serial, incluindo mensagens de firmware. Não inclui dados importados nem interpretações; estas permanecem exportáveis pelo botão Exportar análise. Não há envio de logs ao servidor.

Ainda pendente: ACK de persistência entre aplicativo e firmware, SD e teste de hardware.
