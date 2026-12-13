# UPStation Xbox POST Inspector

Ferramenta de bancada para captura e interpretação de códigos POST de Xbox One e Series, desenvolvida pela UPStation Games.

## Branches

- main: protótipo v0.2 preservado.
- develop: versão experimental v0.7-dev. Não usar em diagnóstico definitivo até validação.

## Uso

Abra web/index.html no Chrome ou Edge em contexto seguro (HTTPS ou localhost, ou arquivo local quando suportado). Autorize a pasta para salvamento automático, selecione modelo e porta serial. Feche outros monitores seriais. O banco público está integrado offline; sincronização online e importação CSV continuam disponíveis. Consulte hipóteses e confirme por medições.

## Firmware

Base PicoDurangoPOST 0.4.1 do Xbox One Research Project, licença MIT. Consulte firmware/UPSTREAM.md e firmware/LICENSE. Build RP2040 com PlatformIO:

```sh
pio run -d firmware -e pico
pio run -d firmware -e pico_sd
```

O workflow gera UF2 e checksums como artifacts (se o build concluir). O primeiro é para RP2040 sem cartão; o segundo ativa SPI1 microSD opcional. Código experimental, sem validação física. Para firmware original veja commit f138df7.

## Estrutura

- web/: aplicativo HTML independente e banco integrado.
- firmware/: fontes e configuração do RP2040.
- database/: CSVs originais do Xbox Research, com licença.
- hardware/: pinout e ligação do microSD opcional.
- tests/: testes automatizados do logger e da fila.
- docs/: protocolo e armazenamento.

## Escopo

Captura POST, buffer ampliado e contador de perdas, CRC, identificação de boot, ACK individual, tempo monotônico, salvamento automático no PC quando o aplicativo confirmar a escrita e microSD opcional em modo autônomo. Sem analisador lógico ou medição de tensões. Falhas, duplicatas e lacunas são possíveis; preservar logs brutos e validar hipóteses por modelo. Gerenciador microSD experimental via USB (listar, abrir/analisar, baixar e excluir arquivos POST); banco de reparos confirmados permanece como etapa futura. Consulte docs/sd-manager.md.

Referências: https://github.com/xboxoneresearch/PicoDurangoPOST ; https://github.com/xboxoneresearch/errorcodes ; https://errors.xboxresearch.com/
