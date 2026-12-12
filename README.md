# UPStation Xbox POST Inspector

Ferramenta de bancada para captura e interpretação de códigos POST de Xbox One e Series, desenvolvida pela UPStation Games.

## Estado atual

- `web/index.html`: protótipo v0.2, com Web Serial, importação de logs e interpretação inicial. Comunicação física ainda não validada.
- Firmware personalizado, armazenamento automático e banco completo: pendentes.

## Uso inicial

Abra `web/index.html` no Chrome ou Edge em contexto seguro. Conecte um RP2040 com PicoDurangoPOST 0.4.1, selecione o modelo do console e a porta serial. Não abra outro monitor serial simultaneamente. Valide a versão e capture o log. Use a exportação disponível no protótipo.

## Arquitetura planejada

- `web/`: interface, captura serial, interpretação e armazenamento no PC.
- `firmware/`: firmware RP2040 baseado no PicoDurangoPOST, preservando a licença e os avisos de terceiros.
- `database/`: dados públicos separados de hipóteses e reparos confirmados da UPStation.
- `hardware/`: conexão POST e módulo microSD SPI opcional.
- `tests/`: logs de referência anonimizados e testes automatizados.
- `docs/`: protocolo, arquitetura e procedimentos de bancada.

## Escopo acordado

Captura POST com buffer e contador de perdas, timestamps e armazenamento automático no computador quando o aplicativo estiver conectado e apto a salvar. Sem aplicativo, usar microSD opcional enquanto o RP2040 permanecer alimentado. Sem cartão, sinalizar a limitação do buffer. Sem analisador lógico ou medição de tensões.

## Referências

- https://github.com/xboxoneresearch/PicoDurangoPOST
- https://github.com/xboxoneresearch/errorcodes
- https://errors.xboxresearch.com/

Não tratar códigos isolados como diagnóstico confirmado. Preservar logs brutos e indicar hipóteses, fontes e compatibilidade por modelo.
