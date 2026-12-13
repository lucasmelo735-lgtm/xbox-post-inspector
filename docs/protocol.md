# UP1 — revisão com confirmação individual (v0.5-dev)

Cada evento tem um identificador de boot de 64 bits (não criptográfico), sequência uint32, timestamp monotônico em microssegundos, contador cumulativo de overflow e CRC32 IEEE sobre todos os bytes ASCII anteriores a " crc=". Exemplo estrutural (CRC omitido):

```text
SMC: 0xe089 (+0.000 mS) [UP1 seq=1 us=123456 dropped=0 boot=0123456789abcdef crc=........]
#UP1 READY mode=pc dropped=0 sd=disabled boot=0123456789abcdef ack=exact
```

- `@UP1 SAVE <boot>\n`: heartbeat do PC, enviado quando a pasta de logs está autorizada.
- `@UP1 ACK <boot> <seq>\n`: só confirma um evento individual, se for o primeiro da janela transmitida. CRC verificado no navegador e ACK enviado somente após o fechamento bem-sucedido do arquivo. Um ACK posterior nunca remove evento anterior não confirmado.
- `@UP1 LIVE <boot>\n`: visualização sem compromisso de persistência no PC.
- `@UP1 SDSTOP\n`: fecha o cartão; desligue antes de remover.
- Timeout de heartbeat (~4 s) ou ACK (~8 s) aciona fallback SD ou RAM. Após timeout de SAVE, intervalo de 2 s antes de tentar retomar. Depois de negociar, a conexão não retorna automaticamente ao modo legado com descarte.
- Os retransmitidos podem aparecer no TXT bruto; a análise deduplica somente quadros CRC válidos com mesmo boot, seq e conteúdo. Conflitos são sinalizados. Lacunas observadas e descartes reportados são indicadores distintos, não devem ser somados. A contagem de lacunas não inclui eventos anteriores ou posteriores à janela observada. Wrap de uint32 em um boot é uma limitação conhecida.
- O firmware 0.4-dev usa o protocolo anterior; a v0.5 não usa ACK cumulativo. PicoDurangoPOST original continua suportado em modo legado. O formato UP1 novo exige aplicativo e firmware compatíveis para salvamento confirmado.
- Não é um protocolo de segurança/autenticação. Não garante zero perda em queda de energia, overflow, I2C incompleto ou falha física.

Fonte da identidade de boot RP2040: https://arduino-pico.readthedocs.io/en/latest/rp2040.html (hwrand32). Validar fisicamente USB, cartão e I2C antes de uso real.

## Gerenciador microSD (firmware 0.3.0, aplicativo v0.7-dev)

A extensão `sdmgr=1` no anúncio READY habilita o gerenciador. Ver [protocolo e operação](sd-manager.md). Respostas #UPSD têm CRC próprio, são multiplexadas pela serial e não entram no log POST nem geram ACK.
