# Salvamento no computador (v0.5-dev)

Autorize uma pasta no Chrome/Edge antes de abrir a serial. Cada conexão gera um TXT RAW exclusivo, com horário UTC, modelo, OS opcional e identificador aleatório. A aplicação confirma o offset somente após fechar o arquivo; falha mantém dados em RAM e exibe erro. A opção de tentar novamente repete o mesmo bloco. A permissão é por abertura da página nesta versão. A exportação manual continua disponível.

Com UP1, a aplicação envia heartbeat SAVE quando a pasta foi autorizada e ACK individual de cada quadro com CRC válido efetivamente persistido, associado ao boot do leitor. Em falha do PC, para o heartbeat para permitir fallback. Sem pasta, LIVE é leitura sem garantia de persistência no PC. A captura com PicoDurangoPOST original permanece disponível, sem ACK.

O TXT salvo é o texto recebido pela serial, incluindo mensagens de firmware. Não inclui dados importados nem interpretações, exportáveis separadamente. Não há envio de logs ao servidor. Não feche a página até confirmar a gravação. A aplicação não garante recuperação após falha de energia ou dispositivo. Testes automatizados de software não substituem testes físicos de USB, I2C e cartão.
