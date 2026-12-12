# Changelog

## 0.5-dev — integridade experimental

- CRC32 por quadro, identificador de boot e ACK individual no lugar do cumulativo.
- Fallback preserva eventos após perda de conexão negociada; diagnóstico distingue retransmissões, lacunas, overflow e conflitos.
- Testes automatizados de CRC, fragmentação e deduplicação.
- Ainda requer compilação e validação de USB, I2C e SD.

## 0.4-dev — experimental

- Fila SPSC de 4096 eventos, sequência, timestamp absoluto do leitor, contador de overflow.
- UP1 com heartbeat e ACK após commit do TXT no PC.
- Variante pico_sd com microSD SPI1 e commit de lote via SdFat.
- Correção de propriedade do buffer de display e verificação de presença.
- Pendente: compilação/validação física e gerenciador de arquivos SD via USB.

## 0.3-dev

- Snapshot offline do Xbox Research.
- Salvamento automático RAW em pasta autorizada, retry e testes.

## 0.2

- Protótipo Web Serial para PicoDurangoPOST 0.4.1, importação e diagnóstico inicial.
