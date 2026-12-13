# Gerenciador microSD — beta

Requer o build pico_sd do firmware UPStation 0.3.0 e a interface v0.7-dev. Use Chrome/Edge de computador; conecte o Pico, selecione o console e abra Configurações → Gerenciador microSD → Listar arquivos. Não retire o cartão durante o acesso.

- Capacidade: capacidade do volume de dados e espaço livre, quando disponível. Em cartão grande, a consulta de espaço pode demorar; o PC aguarda até 45 s.
- Listagem: 16 arquivos por página; Mais arquivos carrega a página seguinte. Apenas nomes POST0001.TXT a POST9999.TXT na raiz.
- Abrir/analisar: consulta separada, sem alterar captura principal ou ACK. O modelo selecionado orienta a interpretação. Limite de 8 MiB de arquivo na análise e visualização dos 1500 últimos eventos interpretados.
- Baixar: mantém os bytes originais e só disponibiliza download depois da transferência completa, limite de 32 MiB por arquivo nesta versão.
- Excluir: exige confirmação na interface, valida nome e tamanho no firmware e recusa arquivo ativo. Não formata o cartão. Atualize a lista após exclusão.
- Abrir/baixar o log ativo sincroniza e fecha o arquivo antes da leitura; gravações posteriores vão para um novo arquivo. Se o tamanho mudou, atualize a lista e tente novamente. Prefira operar com console desligado: o acesso ao SD disputa tempo com o envio e gravação, embora o core de captura continue enfileirando POST. Overflow continua possível.
- Cancelar interrompe os pedidos seguintes; uma operação de SD já iniciada pode terminar. Se a conexão cair durante exclusão, consulte a lista antes de repetir.
- O firmware convencional sem SD permanece compatível com captura normal. A extensão não é MSC e não expõe o cartão como unidade do Windows.

## Protocolo

Pedido ASCII: @UP1 SD <boot-hex16> <id-hex8> <comando>\n
Comandos: INFO, LIST <cursor decimal>, READ <nome> <offset decimal> <tamanho esperado decimal>, DELETE <nome> <tamanho esperado decimal>.
Respostas: #UPSD <id-hex8> <payload> crc=<CRC32-hex8>\r\n. CRC IEEE calculado sobre o prefixo ASCII anterior ao espaço de crc. Payloads:
- INFO <capacidade bytes> <livre bytes ou -> <arquivo ativo ou ->
- LIST <próximo cursor ou -> [<nome>,<tamanho>,<ativo 0/1> ...]
- DATA <nome> <offset> <tamanho> <hex de até 1024 bytes ou - para arquivo vazio>
- DELETED <nome>
- ERR <motivo>

Pedidos são associados ao boot; o navegador valida o ID, CRC, offset, tamanho e comprimento de cada bloco. Mensagens SD são separadas do fluxo de POST antes de gravar ou interpretar. Uma resposta incompleta ou corrompida não é aceita; o usuário pode repetir a operação. CRC detecta corrupção acidental, não autentica a serial.

## Validação ainda necessária

Cartões FAT32 reais, ausência de cartão, arquivo vazio, arquivo ativo, múltiplas páginas, download byte a byte, exclusão de arquivo fechado, falha/retirada de cartão, USB desconectado, cancelamento, pressão no buffer e transição PC/SD. Compilação e testes unitários não substituem esses ensaios.
