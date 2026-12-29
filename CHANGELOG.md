# Histórico de versões

## 2.3.0 (28/12/2026)

Só para a ESP32-C3 Super Mini. Nas outras placas, nada muda.

### Novo
- Opção `LIGACAO 1`: usa os displays ligados como no projeto Muse, sem trocar nenhum fio. Ao mudar de ligação, o pino do CS do display 2 e o da fita voltam sozinhos ao padrão da ligação nova.
- Página: reconhece essa ligação, mostra os pinos dela e avisa quando o arquivo de atualização é para a outra.

## 2.2.0 (27/12/2026)

Só para as placas com ESP32-C3. O firmware da placa original continua na 2.0.0.

### Novo
- **ESP32-C3 Super Mini**, no mesmo programa do T8-C3. A placa escolhida na Arduino IDE define os pinos, o LED e a potência do Wi-Fi.
- Página: reconhece a Super Mini, com demonstração em `?demo=mini`, e recusa a atualização compilada para a outra placa C3.
- Página: ícone na aba do navegador e no atalho da tela inicial do celular, igual ao logotipo dela.

### Mudou
- A pasta `tiktok_followers_t8c3` agora se chama `tiktok_followers_c3`.
- Página: os 8 temas prontos aparecem todos de uma vez, sem barra de rolagem horizontal. Em telas estreitas, em duas linhas de quatro.
- Desenhos de ligação e README: cores reais dos fios do display `LL-CARDIS-D V1.1`, com o aviso de que o vermelho é o GND.

## 2.1.0 (27/12/2026)

Firmware novo para o **LILYGO T8-C3** (ESP32-C3), na pasta `tiktok_followers_t8c3`. O da placa original continua na 2.0.0.

### Novo
- Todas as funções da versão 2.0.0 em uma placa sem PSRAM, com 4 MB de flash e um núcleo.
- Telas montadas em faixas, com envio por DMA só das linhas que mudaram.
- Imagens e animações lidas direto da flash, com um decodificador JPEG próprio.
- Com as telas iguais, uma única transmissão alimenta os dois displays.
- Sinal da fita de LEDs por I2S com DMA.
- Botão BOOT com função escolhida na página. Segurado por 10 segundos, volta ao login de fábrica.
- Página: reconhece a placa e mostra os pinos, as dicas e o diagnóstico dela. Demonstração do T8-C3 em `?demo=c3`.
- Página: recusa um firmware feito para outra placa.

### Corrigido
- Página: o espaço livre não era atualizado depois de enviar ou apagar uma animação.

## 2.0.0 (26/12/2026)

As configurações da versão 1.x são mantidas.

### Corrigido
- **Memória interna esgotada:** a conexão segura com o TikTok reservava dois blocos de 16 KB, mais o necessário para a negociação, na memória interna, que o Wi-Fi e o Bluetooth também disputam. Agora ela usa a PSRAM.
- **Memória corrompida ao cair a conexão no meio de um envio:** a tarefa do Bluetooth podia escrever em um buffer já liberado.
- **"Rádio sempre ligado" (energia do Wi-Fi):** opção removida. O ESP32 não aceita Wi-Fi sem economia de energia com o Bluetooth ligado e podia travar.
- **Leitura do TikTok parada por até 2 minutos** em conexões ruins: o limite da negociação segura caiu de 120 s para 20 s.
- **Leituras adiadas sem necessidade** por falta de memória.
- **Insistência em excesso:** falhas seguidas agora esperam cada vez mais. Mudar o intervalo não dispara mais uma leitura.
- **Número do perfil errado:** trocar de perfil no meio de uma leitura podia mostrar o número antigo e disparar uma comemoração.
- **Busca de redes vazia** quando a placa estava tentando conectar com a senha errada.
- **Fita e display 2 no mesmo pino:** era possível no modo "iguais".
- **Primeiro quadro ao ligar** ignorava a configuração de Diamantes.
- **Textos com acento** apareciam com letras faltando; agora a letra aparece sem o acento.
- **Textos sobre os anéis e a barra de meta:** agora se ajustam ao espaço livre.
- **Brilho das telas** passou a valer também para as animações.
- **Rotação da tela 2** não mudava ao alternar entre "iguais" e "diferentes".
- **Engasgo da animação a cada 4 s** com a página aberta.
- **Página:** campos preenchidos e não salvos eram trocados por atualizações da placa; quedas de conexão demoravam a ser avisadas; cancelar não interrompia o envio.
- **Prévia da página:** o contorno da tela selecionada encostava na outra tela, e os LEDs da fita apareciam achatados.

### Novo
- Botões S1 e S2 e LED1, com funções escolhidas na página.
- Senha esquecida: S1 e S2 juntos por 10 segundos.
- Atualização por Bluetooth que volta para a versão anterior se a nova travar.
- Último travamento na página, com a tarefa, o motivo e os endereços; botão para copiar o diagnóstico.
- Modo seguro depois de três reinícios por defeito seguidos, e vigia contra travamentos.
- Limite de corrente e correção de gama na fita.
- Avisos na tela durante a atualização e ao usar os botões.
- Oito temas prontos, cópia de segurança em arquivo e "apagar tudo".
- Motivo da falha do Wi-Fi (senha errada, rede não encontrada) e tempo até a próxima leitura.
- Aviso quando a placa ainda usa a senha de fábrica.

### Melhorado
- Telas: fundo pronto em memória, envio só das linhas que mudaram e degradês sem faixas.
- Fita: ritmo constante de 40 quadros por segundo e pausa de 300 µs entre quadros, exigida pelos WS2812B novos.
- Pinos: a página só oferece os pads que existem na placa (P20, P24, S1, S2 e LED1).

## 1.3.3 (21/12/2026)
- Fita de LEDs por SPI com DMA; LEDs além da quantidade configurada são apagados.
- Buffers de envio na PSRAM.

## 1.3.2 (20/12/2026)
- Diagnóstico da placa: motivos de reinício e memória.

## 1.3.1 (18/12/2026)
- GPIO16 e GPIO17 (PSRAM) retirados das opções de pino da fita.

## 1.3.0
- Diamantes: valor digitado, escolha por tela e comemoração.
