# Histórico de versões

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
