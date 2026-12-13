# microSD opcional — RP2040

Build experimental: `pio run -d firmware -e pico_sd`. O build `pico` não usa os pinos do cartão.

| Sinal | GPIO |
| --- | --- |
| POST SDA / SCL | GP0 / GP1 (I2C0 padrão) |
| SD MISO | GP8 |
| SD CS | GP9 |
| SD SCK | GP10 |
| SD MOSI | GP11 |
| SD VCC / GND | 3,3 V / GND |
| OLED opcional | GP6 / GP7 |

Usar módulo SPI de lógica 3,3 V, cartão FAT32 e fonte dimensionada para picos de consumo. GND comum, níveis do barramento POST verificados conforme placa; não ligar 5 V aos GPIOs. Confirme que o I2C0 não foi remapeado para GP8/9 antes de conectar o cartão. Firmware não formata o cartão. Arquivos POST0001.TXT etc. são criados sem sobrescrever existentes. O SD é acessado apenas pelo core 0, com lotes sincronizados antes de retirar eventos da fila. Se a montagem falhar ou escrita falhar, a fila continua limitada; reinicie para tentar novamente. Para retirar, use comando SDSTOP em modo POST e desligue o leitor. O aplicativo importa os TXT do cartão. Não é necessário computador para capturar, mas o leitor deve permanecer alimentado.

Referência SDK: https://arduino-pico.readthedocs.io/en/latest/fs.html ; https://github.com/earlephilhower/arduino-pico/discussions/3185 (SPI1/SdFat).

**Não validado em hardware.** Testar montagem, ausência do cartão, PC→SD, SD→PC, erros de escrita, consumo e integridade do arquivo após perda de energia.

### Acesso USB

Com firmware UPStation SD 0.3.0 e aplicativo v0.7-dev, use Configurações → Gerenciador microSD. Não é necessário retirar o cartão. Abrir/baixar arquivo ativo sincroniza e fecha o log; se o tamanho mudou após listar, atualize e tente novamente. Não é possível excluir arquivo em gravação. Veja ../docs/sd-manager.md.
