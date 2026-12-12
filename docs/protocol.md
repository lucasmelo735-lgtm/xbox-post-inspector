# UP1 — protocolo experimental

Os códigos continuam em texto compatível com o formato Durango, com extensão: 

```text
SMC: 0xe089 (+0.000 mS) [UP1 seq=1 us=123456 dropped=0]
#UP1 READY mode=pc dropped=0 sd=disabled
```

A sequência é uint32 por boot e conta tentativas, incluindo overflow; o timestamp é monotônico em microssegundos desde o reset do leitor, não horário civil. O contador de perdas é cumulativo por boot. O buffer SPSC tem 4096 eventos, descarta novos quando cheio e não é zerado ao trocar de modo. O firmware não garante captura de códigos que o barramento não entregar ao decodificador.

- `@UP1 SAVE\n`: PC pronto para gravação, renovado a cada 500 ms. O leitor mantém eventos na fila até confirmação.
- `@UP1 ACK <seq>\n`: confirma o prefixo transmitido depois de o arquivo do PC ter sido fechado com sucesso. ACKs fora da janela não descartam dados.
- `@UP1 LIVE\n`: leitura sem compromisso de armazenamento no PC; o SD, quando disponível, é usado como destino e a serial como visualização.
- `@UP1 SDSTOP\n`: fecha o arquivo do cartão e desativa gravação nele até reiniciar. Desligue antes de remover o cartão.
- Se o heartbeat expirar (~4 s) ou uma janela ficar sem ACK (~8 s), o firmware deixa de transmitir em SAVE e tenta o cartão; sem cartão, conserva a fila até lotar.
- Se nunca houve negociação, após 2,5 s de USB aberto há modo legado best-effort. O firmware original segue suportado pelo aplicativo.
- Pode haver duplicatas entre arquivos PC e SD na troca de destino ou falha após commit e antes de ACK; deduplicar somente dentro do mesmo boot identificado. Não há garantia de zero perda em desconexão brusca, cartão defeituoso ou esgotamento de RAM.
- Menu interrompe o envio, mas não zera a fila UP1. Retome com post.

A versão ainda precisa de teste real de USB, I2C e microSD. O gerenciador de arquivos via USB e identidade de boot persistente serão evoluções futuras.
