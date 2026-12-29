# Contador de Seguidores do TikTok em displays redondos (ESP32 + GC9A01)

Mostra o número de seguidores de um perfil do TikTok em **dois displays redondos**, com uma **fita de LEDs** que comemora cada chegada. Tudo é configurado por **Bluetooth**, em uma página web protegida por login: sem aplicativo, sem nuvem e sem servidor.

![Licença: GPL v3](https://img.shields.io/badge/licen%C3%A7a-GPL%20v3-blue)
![Plataforma: ESP32 e ESP32-C3](https://img.shields.io/badge/plataforma-ESP32%20e%20ESP32--C3-red)
![Configuração: Bluetooth LE](https://img.shields.io/badge/configura%C3%A7%C3%A3o-Bluetooth%20LE-informational)
![IDE: Arduino](https://img.shields.io/badge/IDE-Arduino-00979D)
![LEDs: WS2812B / NeoPixel](https://img.shields.io/badge/LEDs-WS2812B%20%2F%20NeoPixel-green)

<p align="center"><img src="imagens/abertura.gif" alt="Animação: chegam novos seguidores, o número sobe nos dois displays e a fita de LEDs comemora; depois, o segundo display passa a mostrar os Diamantes" width="720"></p>

Criado por **Igor Isaias Banlian**, com a ajuda do **Claude Sonnet 5.5** e do **Claude Opus 5.6**. Licença: [GNU GPL v3](#licença).

> [!NOTE]
> Versões atuais: **2.0.0** para a placa original e **2.3.0** para as placas com ESP32-C3. As mudanças de cada versão estão em [CHANGELOG.md](CHANGELOG.md), e o que já foi testado, em [Estado dos testes](#estado-dos-testes).

Do mesmo autor, para controlar fitas de LEDs: [led_web_control](https://github.com/IgorIsaiasBanlian/led_web_control) (Wi-Fi) e [led_ble_control](https://github.com/IgorIsaiasBanlian/led_ble_control) (Bluetooth).

## Sumário

- [Visão geral](#visão-geral)
- [Funcionalidades](#funcionalidades)
- [Página de controle](#página-de-controle)
- [Hardware](#hardware)
- [Ligações](#ligações)
- [Instalação](#instalação)
- [Primeiros passos](#primeiros-passos)
- [Botões e LED da placa](#botões-e-led-da-placa)
- [O que você pode mudar editando o código](#o-que-você-pode-mudar-editando-o-código)
- [Por dentro do firmware](#por-dentro-do-firmware)
- [Segurança](#segurança)
- [Limitações](#limitações)
- [Solução de problemas](#solução-de-problemas)
- [Para desenvolvedores (protocolo)](#para-desenvolvedores-protocolo)
- [Estrutura do repositório](#estrutura-do-repositório)
- [Estado dos testes](#estado-dos-testes)
- [Autoria](#autoria)
- [Licença](#licença)
- [Créditos](#créditos)

## Visão geral

O projeto usa os dois displays GC9A01 de 240×240 da *Devil's Eye V6.0* e funciona em três placas:

| Placa | Pasta do firmware | Quando usar |
|---|---|---|
| **Original**: *Devil's Eye V6.0* (`LL-CARDIS-M V1.1`, ESP32) | `tiktok_followers_display/` | os displays já vêm ligados; tem muito mais memória para imagens e animações |
| **LILYGO T8-C3** (ESP32-C3) | `tiktok_followers_c3/` | aproveita só os displays; grava pelo próprio cabo USB-C |
| **ESP32-C3 Super Mini** (ESP32-C3) | `tiktok_followers_c3/` | igual à anterior, em uma placa menor e mais barata, com Wi-Fi mais fraco |

Neste README, "placas C3" são o T8-C3 e a Super Mini.

As funções são as mesmas, e a página também: ela reconhece a placa e mostra os pinos e as dicas dela. Cada firmware é **um único arquivo `.ino`**, e a página é um único `index.html`, que você hospeda de graça no GitHub Pages.

![A página de controle fala com a placa por Bluetooth LE; a placa busca o número de seguidores no TikTok por Wi-Fi e comanda os dois displays, a fita de LEDs, os botões S1 e S2 e o LED1](imagens/como-funciona.png)

- A página só serve para configurar. Depois disso, a placa trabalha sozinha: pode fechar o navegador.
- Os dados vão do navegador direto para a placa. Nada passa por outro servidor.
- Os ajustes ficam na memória da placa e voltam depois de desligar.

## Funcionalidades

### Telas

Comece por um dos **8 temas prontos** e mude o que quiser:

![Os oito temas: Clássico, Neon, Ouro, Oceano, Pôr do sol, Digital, Minimalista e Claro](imagens/temas.png)

- Os dois displays iguais ou cada um com a sua aparência (na placa original, [separe um fio](#telas-independentes-na-placa-original)).
- Cinco tipos de fundo, ou uma **imagem** ou **animação (GIF ou vídeo curto)** sua.
- Cinco ícones, ou a sua própria imagem.
- Anéis, barra de meta, sombra, rotação, brilho e contagem animada quando o número muda.

![Os cinco tipos de fundo (cor sólida e degradês vertical, horizontal, diagonal e radial) e os cinco ícones (nota musical, coração, estrela, pessoa e diamante)](imagens/fundos-icones.png)

São **14 fontes**, e cada texto da tela tem a sua fonte, tamanho, cor e posição:

![As 14 fontes disponíveis, cada uma com uma amostra de números e letras](imagens/fontes.png)

As telas acima foram geradas em um computador pelo próprio código de desenho do firmware.

### Seguidores

- Perfil do TikTok (o "@") e intervalo de atualização, a partir de 15 s.
- Três fontes: página pública do perfil, **URL personalizada** (qualquer JSON seu, com `{u}` no lugar do usuário) ou número manual.
- Ao ligar, a tela já mostra o último número conhecido, sem passar por "---".

### Diamantes

- O TikTok não publica o total de Diamantes de um criador, então o número é **digitado na página**.
- Cada tela mostra seguidores, Diamantes ou os dois alternando.

### Fita de LEDs (opcional)

Funciona com fitas WS2812B, WS2811 e NeoPixel, de até 200 LEDs.

| Efeito | O que faz |
|---|---|
| **TikTok** | ciano e rosa escorrendo pela fita |
| **Barra de meta** | enche conforme os seguidores chegam perto da meta e brilha inteira ao alcançá-la |
| **Arco-íris** | todas as cores em movimento |
| **Cometa** | um ponto com cauda corre pela fita, nas cores escolhidas |
| **Respiração** | acende e apaga suavemente, nas cores escolhidas |
| **Cintilar** | LEDs que piscam como estrelas |
| **Cor fixa** | uma cor só |

Quando chegam seguidores ou Diamantes, a fita faz uma **festa**, que é maior e mais longa a cada marco (por exemplo, a cada 1.000 seguidores).

Cada efeito em três momentos, de cima para baixo, em uma fita de 32 LEDs. As imagens foram geradas pelo próprio código dos efeitos, em simulação:

![Os sete efeitos da fita e as duas festas, cada um em três momentos](imagens/efeitos.png)

Um **limite de corrente** ajustável impede que a fita puxe mais do que a fonte aguenta.

### Placa

- **Botões** e **LED da placa** com função escolhida na página.
- Atualização do firmware por Bluetooth, que **volta sozinha para a versão anterior** se a nova travar.
- **Diagnóstico** na página, sem cabo: motivo de cada reinício, memória e o ponto exato do último travamento.
- Cópia de segurança das configurações em um arquivo.

## Página de controle

Funciona no computador e no celular, e a prévia acompanha cada mudança na hora.

![Página de controle no computador, na aba Aparência: prévia das duas telas à esquerda; temas prontos e opções de fundo à direita](imagens/pagina.png)

| Aba | O que dá para mudar |
|---|---|
| **Perfil** | usuário do TikTok, fonte dos dados e intervalo; mostra a situação da última leitura |
| **Aparência** | temas, fundo, número, textos, ícone, anéis, barra de meta, sombra e rotação de cada tela |
| **Wi-Fi** | procurar redes, conectar, esquecer a rede e desligar o Wi-Fi |
| **Imagens** | biblioteca com 4 imagens e 4 animações gravadas na placa |
| **Diamantes** | o número, o que cada tela mostra e a comemoração |
| **LEDs** | quantidade, pino, ordem das cores, brilho, limite de corrente, efeito e comemoração |
| **Dispositivo** | formato do número, brilho das telas, pino do display 2, nome do Bluetooth, usuário e senha, botões, cópia de segurança, diagnóstico e atualização |

<p align="center">
  <img src="imagens/cartao-diamantes.png" alt="Aba Diamantes: número digitado, botões de soma rápida e o que cada tela mostra" width="31%">
  <img src="imagens/cartao-leds.png" alt="Aba LEDs: prévia do efeito, velocidade e comemoração" width="31%">
  <img src="imagens/cartao-imagens.png" alt="Aba Imagens: biblioteca com quatro espaços, dois deles com imagens de exemplo" width="31%">
</p>

As capturas são do modo demonstração, que simula uma placa. Para usá-lo, abra a página com `?demo` no fim do endereço, `?demo=c3` para ver a versão do T8-C3 ou `?demo=mini` para a da Super Mini.

**Navegadores:** Chrome e Edge no Windows, macOS, Linux, ChromeOS e Android. No iPhone, use o app **Bluefy**. Firefox e Safari não têm Web Bluetooth.

## Hardware

| Item | Observação |
|---|---|
| **Uma** das placas | veja a comparação abaixo |
| Dois displays `LL-CARDIS-D V1.1` | GC9A01, redondos, 240×240; vêm com a *Devil's Eye V6.0* |
| Adaptador USB-serial | só para a placa original, na primeira gravação; sinais de 3,3 V |
| Fita de LEDs endereçável (opcional) | WS2812B, WS2811 ou NeoPixel, com fonte própria |
| Resistor de 330 Ω e capacitor de 1000 µF (recomendados) | protegem a entrada da fita |

| | Original (`LL-CARDIS-M V1.1`) | T8-C3 e Super Mini |
|---|---|---|
| Chip | ESP32-D0WD-V3, 2 núcleos de 240 MHz | ESP32-C3, 1 núcleo de 160 MHz |
| Memória | 520 KB de RAM e 8 MB de PSRAM | 400 KB de RAM |
| Flash | 16 MB, com 9,9 MB para imagens e animações | 4 MB, com 384 KB para imagens e animações |
| Botões | S1 e S2 | BOOT e um segundo, opcional |
| Gravação por cabo | adaptador USB-serial | USB-C |

### Pads livres da placa original

Identificados na placa real. **Não há outros pinos disponíveis.**

| Pad | GPIO | Uso no projeto |
|---|---|---|
| **P20** | 13 | CS do display 2 (telas independentes) |
| **P24** | 4 | dados da fita de LEDs |
| **S1** (KEY2) | 22 | botão 1 |
| **S2** (KEY1) | 19 | botão 2 |
| **LED1** | 18 | LED de aviso |

A página deixa trocar o pino da fita e o do CS do display 2 por qualquer um desses pads. Se um pad de botão ou o LED1 for usado assim, a função original dele se desliga sozinha.

> [!WARNING]
> Nunca use o **GPIO16** nem o **GPIO17**: são os pinos da PSRAM, e usá-los faz a placa reiniciar sem parar. A página não os oferece.

### Pinos dos displays na placa original

| Sinal | GPIO |
|---|---|
| SCK | 14 |
| MOSI | 15 |
| DC | 26 |
| RST | 2 |
| CS do display 1 | 27 |
| CS do display 2 | 13 (pad P20) |

### Pinos das placas C3

| Uso no projeto | T8-C3 | Super Mini |
|---|---|---|
| SCK, MOSI, DC e RST dos displays | IO6, IO7, IO2, IO4 | iguais |
| CS do display 1 | IO10 | IO10 |
| CS do display 2 | **IO8** | **IO3** |
| Dados da fita de LEDs | IO1 | IO1 |
| Botão 1 (o BOOT da placa) | IO9 | IO9 |
| Botão 2, opcional | IO5 | IO5 |
| LED de aviso (o da placa) | **IO3**, verde | **IO8**, azul |

A página deixa trocar o pino da fita e o do CS do display 2 por qualquer um que esteja livre. Ela não oferece o IO9 (BOOT), o IO21 (escreve mensagens enquanto a placa liga) nem, no T8-C3, o IO0 (mede a bateria).

## Ligações

### Fios dos displays nas placas C3

Pinagem do `LL-CARDIS-D V1.1`, testada no display real. As letras são as impressas na plaquinha dele.

| Letra | Fio | Função | T8-C3 | Super Mini |
|---|---|---|---|---|
| **3** | cinza | alimentação, 3,3 V | 3V3 | 3.3 |
| **G** | **vermelho** | GND | GND | G |
| **R** | branco | RST | IO4 | 4 |
| **D** | azul | SDA (MOSI) | IO7 | 7 |
| **C** | laranja | SCL (SCK) | IO6 | 6 |
| **DC** | preto | DC | IO2 | 2 |
| **CS** do display 1 | amarelo | CS | IO10 | 10 |
| **CS** do display 2 | amarelo | CS | IO8 | 3 |

> [!CAUTION]
> As cores não seguem o costume: o fio **vermelho é o GND**, e o **preto é o DC**. Ligar o vermelho no 3,3 V inverte a alimentação e pode queimar o display. Confira sempre pela letra.

### Displays no T8-C3

![Pinos do T8-C3, com a antena para cima, e as letras da plaquinha dos displays. Os mesmos fios para os dois displays: 3 no 3V3, G no GND, R no IO4, D no IO7, C no IO6 e DC no IO2. Um fio para cada: o CS do display 1 no IO10 e o CS do display 2 no IO8. A fita usa o IO1, e o botão S2, opcional, o IO5](imagens/ligacao-t8c3.png)

- As cores do desenho são as dos fios. Todos vão aos **dois** displays, menos o CS: cada um tem o seu.
- Use fios curtos, de até uns 15 cm. Se a imagem falhar, reduza `SPI_FREQ_HZ` para `20000000`.
- O **botão S2** é opcional: ligue-o entre o IO5 e o GND, sem resistor.

> [!WARNING]
> - Não ligue uma fonte externa ao pino **5V** com uma **bateria** conectada: a tensão chega direto à bateria.
> - Não use **cartão de memória** no leitor da placa: ele usa pinos dos displays.

### Displays na ESP32-C3 Super Mini

![Pinos da Super Mini, com o USB-C para cima, e as letras da plaquinha dos displays. Os mesmos fios para os dois displays: 3 no 3.3, G no G, R no 4, D no 7, C no 6 e DC no 2. Um fio para cada: o CS do display 1 no 10 e o CS do display 2 no 3. A fita usa o 1, e o botão S2, opcional, o 5](imagens/ligacao-supermini.png)

- A ligação é a mesma do T8-C3, menos o CS do display 2, que vai no **3**: nesta placa, o 8 é o LED.
- A ordem dos pinos muda entre fabricantes. Siga os **números impressos na sua placa**, e não a posição no desenho.
- Deixe a **antena** longe de metal, dos fios e dos displays.
- Na versão *Plus*, com LED RGB, o LED de aviso não funciona.

> [!WARNING]
> Não alimente a Super Mini pelo pino **5V** e pela **USB** ao mesmo tempo.

### Telas independentes na placa original

De fábrica os dois conectores estão em paralelo, então os displays mostram a mesma imagem. Para separar as telas:

![O fio CS do display 2 é separado do CS original da placa e ligado ao pad P20 (GPIO13); os outros sinais continuam compartilhados](imagens/ligacao-displays.png)

1. Solte ou isole o fio **CS** (amarelo) de um dos conectores. Esse passa a ser o display 2.
2. Ligue esse fio ao pad **P20**.
3. Na página, escolha **Telas → Diferentes**.

### Fita de LEDs

O desenho mostra a placa original. Nas placas C3, o fio de dados sai do **IO1**, e o resto é igual.

![A fonte da fita alimenta a fita; o GND da fonte, da fita e da placa fica em comum; o pad P24 vai ao DIN da fita por um resistor de 330 ohms; um capacitor de 1000 µF fica entre o positivo e o GND, junto da fita](imagens/ligacao-fita.png)

- **Sentido:** o fio de dados entra na ponta de onde a seta impressa na fita **sai**. Na outra ponta, nada acende.
- **Alimentação:** use uma fonte **própria** para a fita, na tensão dela, com o GND ligado também ao da placa.
- **Ordem das cores:** a maioria das WS2812B é GRB. Uma WS2811 de 12 V testada é BGR.
- **Fitas de 12 V (WS2811):** cada chip controla 3 LEDs. Na página, informe a quantidade de grupos.
- **Corrente:** cada LED puxa até 60 mA em branco total. A página calcula o consumo e o limite de corrente segura o excesso.
- **Sinal:** os 3,3 V da placa costumam bastar com fio curto. Se os LEDs piscarem ao acaso, use um conversor de nível (74HCT125).

## Instalação

### 1. Arduino IDE

1. Em *Arquivo → Preferências → URLs adicionais*, inclua `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
2. No *Gerenciador de Placas*, instale **esp32 (Espressif) 4.0.0**, a versão usada no desenvolvimento. Com a 3.3.13 o projeto não compilou.
3. No *Gerenciador de Bibliotecas*, instale **LovyanGFX** e **NimBLE-Arduino 2.6.0 ou mais nova** (a primeira que compila com o pacote 4.x).
4. Abra o `.ino` da pasta da sua placa e ajuste no menu *Ferramentas*:

| Opção | Placa original | T8-C3 | Super Mini |
|---|---|---|---|
| Placa | **ESP32 Dev Module** | **ESP32C3 Dev Module** | **MakerGO ESP32 C3 SuperMini** |
| Flash Size | **16MB (128Mb)** | **4MB (32Mb)** | (não aparece) |
| PSRAM | **Enabled** | (não tem) | (não tem) |
| USB CDC On Boot | (não tem) | **Enabled** | **Enabled** |
| Partition Scheme | **Custom** | **Custom** | **Custom** |
| Upload Speed | 230400 (ou 512000) | qualquer uma | qualquer uma |

Nas placas C3, é a opção *Placa* que diz ao firmware quais pinos usar.

O esquema *Custom* usa o `partitions.csv` da pasta do `.ino`. Ele reserva dois espaços para o programa, necessários para atualizar por Bluetooth, e o resto para imagens e animações. Só entra em vigor na gravação por cabo.

> [!NOTE]
> Nas placas C3, cada espaço tem 1.835.008 bytes, e o programa ocupa uns 92% dele. Se você acrescentar código, confira o tamanho no fim da compilação: no esquema *Custom*, a Arduino IDE não avisa quando ele não cabe.

> [!TIP]
> No Windows, se o nome da sua pasta de usuário tiver espaço, a compilação pode falhar com `'C:\Users\Nome' não é reconhecido como um comando`. Ponha o projeto em `C:\Arduino\` e aponte os dados da IDE para `C:\Arduino15` no arquivo `.arduinoIDE\arduino-cli.yaml`.

### 2. Primeira gravação, por cabo

#### T8-C3 e Super Mini

1. Só no T8-C3: ponha a chave da placa em **ON**. Sem isso ela não liga, nem pela USB.
2. Ligue o cabo USB-C ao computador e escolha a porta na Arduino IDE. No T8-C3, **se a porta não aparecer, vire o conector USB-C**: um lado liga a USB do chip, e o outro, a serial.
3. Grave pela Arduino IDE. Se ela não conseguir conectar, segure **BOOT**, aperte e solte **RST**, solte **BOOT** e grave de novo.

#### Placa original

![Adaptador USB-serial ligado à placa: TX no RX, RX no TX e GND no GND. Durante a gravação, o pad DTR fica ligado ao GND e o pad RTS ao 3V3](imagens/gravacao.png)

1. **Faça uma cópia da flash original** (`esptool read-flash`).
2. Ligue o pad `DTR` ao GND e o pad `RTS` ao 3V3.
3. Conecte o adaptador USB-serial (TX e RX cruzados, GND em comum) e alimente a placa.
4. Grave pela Arduino IDE.
5. **Remova os dois fios** e desligue e ligue a placa.

### 3. Atualizações seguintes, por Bluetooth

1. Na Arduino IDE: *Sketch → Exportar Binário Compilado*.
2. Na página: *Dispositivo → Atualização do firmware*, com o arquivo `tiktok_followers_display.ino.bin` ou `tiktok_followers_c3.ino.bin`, conforme a placa. Não use o `merged`, o `bootloader` nem o `partitions`.
3. Não desligue a placa durante o envio nem nos **30 segundos** depois de ela reiniciar.

A página recusa o arquivo de outra placa, e a placa confere o que recebeu antes de usá-lo. Se a versão nova travar ou a energia cair nesses 30 segundos, ela volta para a anterior.

### 4. Página no GitHub Pages

Publique a pasta `docs/` em *Settings → Pages → Branch `main`, pasta `/docs`*. O Bluetooth só funciona em endereço `https://`.

## Primeiros passos

<p align="center">
  <img src="imagens/celular-login.png" alt="No celular: tela de login" width="31%">
  <img src="imagens/celular-inicio.png" alt="No celular: prévia das duas telas e escolha entre iguais e diferentes" width="31%">
  <img src="imagens/celular-wifi.png" alt="No celular: aba Wi-Fi com as redes encontradas" width="31%">
</p>

1. Ligue a placa, abra a página e toque em **Conectar por Bluetooth**. Escolha `TikTok-Display`.
2. Entre com `admin` / `mudar123` e **troque a senha** em *Dispositivo*.
3. Em *Wi-Fi*, escolha a rede. A placa só usa 2,4 GHz.
4. Em *Perfil*, informe o usuário do TikTok e o intervalo.
5. Em *Aparência*, comece por um tema pronto e ajuste o que quiser.

## Botões e LED da placa

| Botão na placa original | Botão nas placas C3 | Toque curto | Segurar |
|---|---|---|---|
| **S1** | **BOOT** | troca entre seguidores e Diamantes | lê os seguidores na hora |
| **S2** | **S2** (opcional, no IO5) | próximo efeito da fita | liga ou desliga a fita |
| **S1 + S2 por 10 s** | **BOOT por 10 s** | | volta ao login `admin` / `mudar123` |

<p align="center"><img src="imagens/cartao-botoes.png" alt="Cartão Botões e LED da placa: função do toque curto e do toque longo de S1 e S2, e função do LED da placa" width="600"></p>

A tabela mostra as funções de fábrica. Em *Dispositivo → Botões e LED da placa* dá para trocar cada uma e escolher outras: mudar o brilho, fazer uma festa na fita, apagar as telas ou reiniciar. O LED da placa (o LED1 na original, o verde no T8-C3, o azul na Super Mini) vem desligado e pode indicar o Wi-Fi, o Bluetooth, a chegada de seguidores ou a leitura do TikTok.

Nas placas C3, não segure o BOOT enquanto liga a placa: ela entraria no modo de gravação.

O firmware espera que o botão ligue o pino ao **GND**. Para conferir a ligação, abra a página e aperte: a bolinha ao lado do nome do botão acende. Se o seu circuito for o contrário, mude `BTN_ACTIVE` no começo do `.ino`.

## O que você pode mudar editando o código

A página cobre o uso normal. O que exige editar o código fica na seção `CONFIGURAÇÕES`, no começo do `.ino`: mude o valor da linha `#define` e grave de novo.

**Placa e displays**

| Opção | Padrão | Descrição |
|---|---|---|
| `PLACA` | `0` | Só nas placas C3: `0` = pela placa escolhida na Arduino IDE; `1` = T8-C3; `2` = Super Mini |
| `LIGACAO` | `0` | Só na Super Mini: `1` = displays ligados como no projeto Muse (R no 3, DC no 1 e CS do display 2 no 0). A fita passa para o 20, e não há botão S2 |
| `CPU_MHZ` | `240` (C3: `160`) | Velocidade do processador: 240 (só na original), 160 ou 80. Menos MHz, menos consumo |
| `DEFAULT_CS_B` | `PIN_P20` (C3: `PIN_CS_B`) | Pino do CS do display 2 na primeira vez (depois vale o da página). `-1` = em paralelo com o display 1 |
| `SPI_FREQ_HZ` | `30000000` | Velocidade dos displays. Se a imagem falhar, use `20000000` |
| `PANEL_INVERT` | `true` | Mude para `false` se as cores saírem em negativo |
| `PANEL_RGB_ORDER` | `false` | Mude para `true` se o vermelho e o azul saírem trocados |
| `BTN_ACTIVE` | `LOW` | Nível do pino com o botão apertado. `LOW` = o botão liga o pino ao GND |
| `LED_USE_I2S` | `1` | Só nas placas C3: sinal da fita por I2S com DMA. `0` = RMT, para comparar se a fita falhar |

**Bluetooth e login**

| Opção | Padrão | Descrição |
|---|---|---|
| `BLE_NAME` | `TikTok-Display` | Nome de fábrica, de 1 a 20 bytes (a página permite trocar) |
| `BLE_TX_DBM` | `9` | Potência do Bluetooth em dBm, de 3 em 3: de -12 a 9 na original, de -24 a 21 nas placas C3 |
| `BLE_MAX_CLIENTS` | `3` | Aparelhos conectados ao mesmo tempo, de 1 a 3 |
| `AUTH_DEFAULT_USER`, `AUTH_DEFAULT_PASS` | `admin`, `mudar123` | Login de fábrica (a página permite trocar) |
| `RESET_AUTH_ON_BOOT` | `0` | `1` = volta ao login de fábrica ao ligar. Depois de usar, volte para `0` |

**Leitura do TikTok e Wi-Fi**

| Opção | Padrão | Descrição |
|---|---|---|
| `MIN_INTERVAL_S` | `15` | Menor intervalo que a página aceita, em segundos |
| `DEFAULT_INTERVAL_S` | `300` | Intervalo de fábrica, em segundos |
| `WIFI_TX_POWER` | `WIFI_POWER_11dBm` (Super Mini: `WIFI_POWER_8_5dBm`) | Potência do Wi-Fi. Mais potência alcança mais longe, mas puxa mais corrente |

**Diagnóstico**

| Opção | Padrão | Descrição |
|---|---|---|
| `DEBUG_SERIAL` | `1` | Mensagens na serial, a 115200. `0` desliga |
| `CRASH_INFO` | `1` | Mostra na página onde o programa travou. `0` desliga |
| `BROWNOUT_DETECTOR` | `1` | `0` desliga o detector de queda de tensão. Use só para teste |

## Por dentro do firmware

- **Leitura do TikTok:** a placa baixa `tiktok.com/embed/@usuario` e extrai o campo `followerCount`.
- **Novas tentativas:** depois de uma falha de rede, a espera é de 15 s, 30 s, 1, 2 e 4 min. Se o TikTok barrar a placa, é de 5, 10, 20 e 40 min, porque insistir prolonga o bloqueio.
- **Proteções:** um vigia reinicia a placa se o programa parar por 20 s. Depois de três reinícios por defeito seguidos, ela liga em **modo seguro**, sem fita e sem animações, para que a página continue acessível.

**Na placa original**

- **Memória:** a conexão segura, as imagens e os buffers ficam na PSRAM. A memória interna fica para o Wi-Fi e o Bluetooth, os únicos que não podem usar outra.
- **Telas:** o fundo fica pronto na memória e só as linhas que mudaram vão para o display.
- **Fita:** o sinal sai pelo SPI2 com DMA. O Wi-Fi e o Bluetooth não conseguem atrasá-lo.

**Nas placas C3**

Uma tela inteira ocupa 115 KB, e estas placas não têm PSRAM. Guardar as duas telas e as imagens na RAM não deixaria espaço para o Wi-Fi e o Bluetooth, então quase tudo o que mexe com imagem foi refeito:

- **Telas em faixas:** cada tela é montada e enviada em faixas de 16 linhas, de 7,5 KB. O programa compara a cena nova com a que está à vista e só redesenha as linhas que mudaram.
- **Telas iguais pelo preço de uma:** os dois CS ficam ativos ao mesmo tempo, e uma única transmissão alimenta os dois displays.
- **Imagens sem usar RAM:** a partição das imagens é mapeada na memória, e os pixels são lidos direto da flash.
- **Decodificador JPEG próprio:** monta cada quadro da animação direto nas faixas, em cerca de metade do tempo do que vem na LovyanGFX. Se faltar tempo, quadros são pulados, e a animação continua na velocidade certa.
- **Espaço sem desperdício:** quando sobram buracos entre as imagens gravadas, o programa junta o espaço livre aos poucos. Uma queda de energia no meio disso não estraga nada.
- **Fita por I2S:** o único SPI livre do chip é dos displays. O sinal da fita sai pelo I2S com DMA, pronto antes de começar, e o Wi-Fi e o Bluetooth não conseguem atrasá-lo.
- **Memória para o TikTok:** se a leitura for adiada três vezes por falta de memória e nenhum celular estiver conectado, o Bluetooth se desliga por alguns segundos, só durante a leitura.

## Segurança

- Login por desafio e resposta (HMAC-SHA256), com desafio de uso único. Depois de 5 erros, bloqueio de 15 s que dobra até 5 min.
- A senha do Wi-Fi e a senha nova do login viajam cifradas.
- O Bluetooth em si não é pareado nem cifrado: quem estiver por perto vê o resto do tráfego. Não use em dados críticos.
- **Quem tem a placa na mão pode zerar a senha** pelos botões. É de propósito: também poderia regravá-la por cabo.
- Quem tem o login pode gravar qualquer firmware, porque os arquivos não são assinados.
- O HTTPS do TikTok é acessado sem validar o certificado.
- "Manter conectado" guarda no navegador uma chave derivada, não a senha. Use só em aparelho seu.

## Limitações

- **A fonte dos dados é frágil.** O TikTok não tem API pública gratuita para isso. Ele pode bloquear a placa ou mudar a página a qualquer momento, e a leitura automática pode contrariar os termos de uso dele. A alternativa estável é a *URL personalizada*.
- **Os Diamantes são manuais.** Nenhuma fonte pública informa o total de um criador.
- **Acentos:** as fontes dos displays não os têm. "Até já" aparece como "Ate ja", na placa e na prévia.
- **Animações:** sem som. Na placa original, de 12 a 20 quadros por segundo. Nas placas C3, até uns 20 (metade com uma animação diferente em cada tela). Converta-as no Chrome ou no Edge, de preferência no computador.
- **Espaço nas placas C3:** 384 KB para imagens e animações. Cabem as 4 imagens se elas forem ícones, 3 imagens de tela cheia ou uns 4 segundos de animação.
- **Logotipo do TikTok:** não vem no projeto. Envie a sua imagem como ícone.
- A prévia da página é aproximada, porque as fontes da placa são diferentes.

## Solução de problemas

**Comece por *Dispositivo → Diagnóstico da placa*.** Ele diz por que a placa reiniciou, em português, e o botão *Copiar diagnóstico* junta tudo o que é preciso para pedir ajuda.

<p align="center"><img src="imagens/cartao-diagnostico.png" alt="Cartão Diagnóstico da placa: reinícios registrados com o motivo de cada um, memória livre e botão para copiar o diagnóstico" width="600"></p>

| Sintoma | O que fazer |
|---|---|
| "TikTok-Display" não aparece na lista | Confira o Bluetooth do aparelho e se a página está em `https://`. Toque em **Mostrar todos os dispositivos**. |
| Esqueci a senha | Segure **S1 e S2 juntos por 10 s** (nas placas C3, só o **BOOT**). Sem botões: grave com `RESET_AUTH_ON_BOOT` em 1, troque a senha e volte para 0. |
| O número não atualiza | A frase em *Perfil → Situação* diz onde está o problema. Se o TikTok barrou a placa, aumente o intervalo. |
| O Wi-Fi não conecta | A aba *Wi-Fi* diz se a senha está errada ou se a rede não foi encontrada. Redes de 5 GHz não servem. |
| A placa reinicia sozinha | Veja o motivo no diagnóstico. *Queda de tensão*: fonte, cabos ou fita puxando demais. *Travou*: copie o diagnóstico e abra uma *issue*. |
| "Modo seguro" na tela | A placa reiniciou por defeito três vezes seguidas. Corrija a causa e toque em *Reiniciar no modo normal*. |
| T8-C3: a porta USB não aparece | Ponha a chave em **ON** e vire o conector USB-C. Troque o cabo se ele for só de carga. |
| Super Mini: o Wi-Fi não conecta ou cai | A antena de muitas delas é ruim. Aproxime a placa do roteador e afaste a antena de metal e fios. Se não bastar, troque `WIFI_TX_POWER` por `WIFI_POWER_5dBm`. |
| Placas C3: tela apagada | Confira o fio 3 (cinza) no 3,3 V e o G (vermelho) no GND, e depois os fios R, DC, C e D. |
| "PSRAM DESLIGADA" na tela | Só na placa original: na Arduino IDE, ponha *PSRAM* em *Enabled* e grave de novo. |
| Reinício sem fim, sem Bluetooth | Grave o firmware por cabo; as configurações são mantidas. Se não bastar, grave uma vez com *Erase All Flash Before Sketch Upload* ligado, que apaga tudo, e desligue a opção depois. |
| A fita não acende | Confira a seta da fita, o GND em comum, a fonte e se *Fita ligada* está marcada. |
| Cores trocadas na fita | Mude a *Ordem das cores* na aba *LEDs*. |
| LEDs piscando ao acaso | Fio de dados longo ou sinal fraco: encurte o fio ou use um 74HCT125. |
| O brilho da tela oscila com o Wi-Fi ligado | Em *Dispositivo → Energia do Wi-Fi*, escolha *Desligar o Wi-Fi entre as leituras*. Se persistir, ponha um capacitor de 100 a 470 µF perto do ESP32. |
| Segundo display igual ao primeiro | O CS ainda está em paralelo. Na placa original, [separe o fio](#telas-independentes-na-placa-original). Nas placas C3, ligue o CS do display 2 ao pino dele (IO8 no T8-C3, 3 na Super Mini) e escolha *Telas → Diferentes*. |
| Cores trocadas ou em negativo na tela | Ajuste `PANEL_RGB_ORDER` ou `PANEL_INVERT` no `.ino`. |
| Tela em branco ou com lixo | Reduza `SPI_FREQ_HZ` para 20000000. |
| "Manter conectado" pede para escolher a placa | O navegador não reabre o Bluetooth sozinho. Escolha a placa e você entra sem digitar a senha. |

**Para encontrar a linha de um travamento.** O diagnóstico mostra os endereços do *backtrace*. Com o `.elf` da **mesma** compilação, que a Arduino IDE gera junto com o binário exportado:

```
xtensa-esp32-elf-addr2line -pfiaC -e tiktok_followers_display.ino.elf 0x400d1234 0x400d5678
riscv32-esp-elf-addr2line -pfiaC -e tiktok_followers_c3.ino.elf 0x42012345 0x42016789
```

A primeira linha é para a placa original, e a segunda, para as placas C3.

**Pelo Monitor Serial** (115200; na original, com os fios DTR e RTS removidos; nas placas C3, pela própria USB): `FETCH` mostra cada leitura do TikTok, `MEM` mostra a memória a cada 30 s e `VID`, a animação. `DEBUG_SERIAL 0` desliga essas mensagens.

## Para desenvolvedores (protocolo)

Serviço `7a3c0000-5e1d-4b8a-9c2f-6d4e8b1a30f5`; características:

| UUID | Nome | Uso |
|---|---|---|
| `…0001` | CMD | escrita: `verbo chave=valor&…` (até 512 bytes) |
| `…0002` | EVT | notificação: JSON entre `\n` |
| `…0003` | IMG | escrita: posição (LE32) + dados da imagem |
| `…0004` | OTA | idem, para o firmware |
| `…0005` | VID | idem, para animações |

- **Login:** `nonce` devolve `{salt,nonce}`. `K` = SHA-256 de `salt:user:pass`, seguido de 1999 vezes `SHA256(h‖salt)`. Depois, `auth u=&r=HMAC(K,"auth|"+nonce)`.
- **Comandos:** `all`, `status`, `cfg`, `disp d=`, `resetd`, `led`, `ledtest`, `dia`, `io`, `fetch`, `scan`, `wifi`, `wifi_clear`, `passwd`, `name`, `img`, `img_abort`, `imgdel`, `vid`, `vid_abort`, `viddel`, `ota`, `ota_abort`, `dclr`, `factory`, `reboot`, `logout`.
- **Botões e LED:** `io s1s=&s1l=&s2s=&s2l=&l1=&li=`. Funções: 0 nada, 1 ler agora, 2 trocar tela, 3 fita, 4 efeito, 5 brilho, 6 festa, 7 apagar telas, 8 reiniciar. O evento `btn` avisa cada aperto.
- **Diamantes:** `dia v=&s0=&s1=&alt=&ic=&uc=&col=&gl=&cel=&ms=&lb=`. Em `s0` e `s1`: 0 seguidores, 1 Diamantes, 2 alterna.
- **OTA:** `ota s=<bytes>&h=<sha256>&r=HMAC(K,"ota|"+nonce+"|"+s+"|"+h)`. A placa responde `ready`, confirma com `ack` ao longo do envio e termina com `done` ou `err`.
- **Animações:** `vid s=&n=&f=&r=`, com o mesmo esquema. Arquivo `.tkv`: `TKV1`, quadros (u16 LE), fps (u8), 0; depois, por quadro, tamanho (u32 LE) e JPEG *baseline* 240×240.
- **Apagar tudo:** `factory r=HMAC(K,"factory|"+nonce)`.
- **Situação (`stat`):** `err` é 1 sem Wi-Fi, 2 sem usuário ou URL, 3 rede, 4 HTTP, 5 sem o número, 6 memória, 7 bloqueio. `nx` são os segundos até a próxima leitura; `wr`, o motivo do Wi-Fi (1 senha, 2 rede não encontrada); `sm`, modo seguro; `rb`, atualização desfeita.
- **Travamento (`crash`):** tarefa, motivo, endereço e *backtrace* do último *core dump*. `dclr` apaga.
- **Placa (`cfg`):** `bd` é `t8c3` no T8-C3, `smini` na Super Mini e não existe na original. `lig` é `1` com `LIGACAO 1`. `csopt` são os pinos livres, `otamax` o maior firmware aceito e `rsv` a folga de espaço exigida ao enviar uma animação. Em `ready`, `win` diz quantos bytes podem ficar sem confirmação.
- Textos vão em hexadecimal; cores, como `rrggbb`.

## Estrutura do repositório

```
├── README.md
├── CHANGELOG.md                      histórico de versões
├── LICENSE                           texto oficial da GPL v3
├── tiktok_followers_display/         placa original
│   ├── tiktok_followers_display.ino  firmware (arquivo único)
│   └── partitions.csv                divisão da memória flash
├── tiktok_followers_c3/              LILYGO T8-C3 e ESP32-C3 Super Mini
│   ├── tiktok_followers_c3.ino       firmware (arquivo único)
│   └── partitions.csv                divisão da memória flash
├── docs/                             página de controle (GitHub Pages)
│   ├── index.html
│   ├── apple-touch-icon.png          ícone do atalho na tela inicial do celular
│   └── sw.js                         faz a página abrir sem internet
└── imagens/                          imagens deste README
```

## Estado dos testes

"PC" é teste automático no computador. "Placa" é teste na placa real, feito pelo autor.

### Firmware da placa original e página

| Item | PC | Placa |
|---|---|---|
| Compilação | checagem completa de tipos contra os cabeçalhos do esp32 4.0.0, NimBLE-Arduino 2.6.1 e LovyanGFX 1.3.2: sem erros | OK até a 1.3.3; **2.0.0 a testar** |
| Displays, Bluetooth, Wi-Fi e leitura do TikTok | | OK nas versões 1.x |
| Telas independentes (CS no pad P20) | | OK |
| Diamantes: exibição, alternância e comemoração | OK | OK |
| Fita de LEDs: cores e comemoração | OK | OK com WS2811 de 12 V (BGR). Na fita de 5 V (GRB) havia ruído até a 1.3.2 |
| Sinal da fita por SPI com DMA (desde a 1.3.3) | codificação dos bits | a confirmar |
| Página no Bluefy (iPhone) | caminho simulado | OK |
| Desenho das telas 2.0.0 (cache, envio parcial, acentos, avisos) | rodando a LovyanGFX real: sem diferença em 300 mudanças aleatórias | **a testar** |
| TLS na PSRAM, novas tentativas, modo seguro e vigia | lógica das esperas e do modo seguro | **a testar** |
| Botões S1 e S2 e LED1 | página | **a testar** |
| Atualização por Bluetooth com volta automática | página, com placa simulada | **a testar** |
| Envio de animação | página e formato do arquivo | a confirmar |
| Página (demonstração, celular, queda de conexão) | 53 verificações | **a testar** |

### Firmware das placas C3

**O firmware 2.3.0 ainda não rodou em um T8-C3 nem em uma Super Mini.** Os pinos do T8-C3 vêm do esquema elétrico oficial da LILYGO, e os da Super Mini, do pacote esp32 e de mapas de pinos publicados.

| Item | PC | Placa |
|---|---|---|
| Compilação | completa para as duas placas, com esp32 4.0.0, NimBLE-Arduino 2.6.1 e LovyanGFX 1.3.2 | **a testar** |
| Desenho das telas em faixas | 6.000 cenas aleatórias comparadas com as da placa original: nenhum pixel diferente | **a testar** |
| Decodificador JPEG | 500 imagens iguais, pixel por pixel, às da LovyanGFX; 8.000 arquivos estragados sem falha | **a testar** |
| Velocidade das animações | 26 a 48 ms por quadro para decodificar, em um simulador do processador | a medir |
| Arrumação da flash | 1.578 quedas de energia simuladas, sem perda | **a testar** |
| Fita por I2S com DMA | codificação dos bits, de 1 a 200 LEDs | **a testar** |
| Uma transmissão para os dois displays | | **a testar** |
| Memória livre com Wi-Fi, Bluetooth e TikTok juntos | | a medir |
| Página com o T8-C3 e com a Super Mini, nas duas ligações | 44 verificações, com placa simulada | **a testar** |

## Autoria

Projeto criado por **Igor Isaias Banlian**, com a ajuda de dois modelos de inteligência artificial da Anthropic:

- **Claude Sonnet 5.5**: colaborou na escrita do código e da documentação.
- **Claude Opus 5.6**: revisou o projeto na versão 2.0.0, corrigiu os problemas encontrados, acrescentou as novidades listadas no [CHANGELOG](CHANGELOG.md) e fez a versão para o LILYGO T8-C3 e a ESP32-C3 Super Mini.

## Licença

Distribuído sob a **GNU General Public License, versão 3** (`GPL-3.0-only`). O texto completo está no arquivo [LICENSE](LICENSE) e em [gnu.org/licenses/gpl-3.0.html](https://www.gnu.org/licenses/gpl-3.0.html).

Resumo informal, que não substitui o texto da licença:

- **Você pode** usar para qualquer finalidade, inclusive comercial, estudar, modificar, compartilhar e gravar em quantas placas quiser.
- **Ao distribuir** o código ou o firmware compilado, mantenha a mesma licença e o aviso de copyright, diga o que mudou e ofereça o código-fonte correspondente.
- **Se entregar um aparelho pronto** com este firmware, quem o recebe precisa conseguir instalar versões modificadas nele.
- O programa é fornecido **sem garantia** de qualquer tipo.

As bibliotecas têm licenças próprias, que continuam valendo: LovyanGFX (FreeBSD), NimBLE-Arduino (Apache 2.0) e Arduino-ESP32 (LGPL 2.1).

TikTok é uma marca de terceiros. Este projeto é independente e não tem vínculo com a empresa.

## Créditos

- [LILYGO T8-C3](https://github.com/Xinyuan-LilyGO/T8-C3): esquema elétrico e mapa de pinos da placa.
- [LovyanGFX](https://github.com/lovyan03/LovyanGFX), de lovyan03: desenho nos displays.
- [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino), de h2zero: Bluetooth LE.
- [Arduino-ESP32](https://github.com/espressif/arduino-esp32), da Espressif: suporte à placa.
