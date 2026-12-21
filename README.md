# Contador de Seguidores do TikTok em displays redondos (ESP32 + GC9A01)

![Licença: GPL v3](https://img.shields.io/badge/licen%C3%A7a-GPL%20v3-blue)
![Plataforma: ESP32](https://img.shields.io/badge/plataforma-ESP32-red)
![Configuração: Bluetooth LE](https://img.shields.io/badge/configura%C3%A7%C3%A3o-Bluetooth%20LE-informational)
![IDE: Arduino](https://img.shields.io/badge/IDE-Arduino-00979D)
![LEDs: WS2812B / NeoPixel](https://img.shields.io/badge/LEDs-WS2812B%20%2F%20NeoPixel-green)

Mostra o número de seguidores de um perfil do TikTok em **dois displays redondos GC9A01 (240×240)** da placa *Devil's Eye V6.0* (`LL-CARDIS-M V1.1`, ESP32-D0WD-V3). Toda a configuração é feita por **Bluetooth LE**, a partir de uma **página web hospedada no GitHub Pages**, protegida por **login e senha** (desafio-resposta HMAC-SHA256: a senha nunca trafega).

O firmware é **um único arquivo `.ino`**; a página de controle é um único `index.html`, sem servidor e sem conta em nuvem: os dados vão do seu navegador direto para a placa.

**Sumário:** [Funcionalidades](#funcionalidades) · [Como funciona](#como-funciona) · [Hardware](#hardware) · [Instalação](#instalação) · [Primeiros passos](#primeiros-passos) · [Personalização](#personalização) · [Segurança](#segurança) · [Limitações](#limitações) · [Solução de problemas](#solução-de-problemas) · [Protocolo](#para-desenvolvedores-protocolo) · [Estrutura](#estrutura) · [Estado dos testes](#estado-dos-testes) · [Licença](#licença)

> [!NOTE]
> Compilação na Arduino IDE e funcionamento na placa (displays, Bluetooth, Wi-Fi e leitura do TikTok) **foram testados e estão OK**. Os detalhes estão em [Estado dos testes](#estado-dos-testes).

## Funcionalidades

**Dados**
- Usuário do TikTok (o "@"), fonte dos dados e **intervalo de atualização** (mínimo de 15 s), tudo pela página.
- Fontes: perfil do TikTok (página *embed*), **URL personalizada** (qualquer JSON seu, com `{u}` no lugar do usuário) ou **número manual**.
- **Último número salvo:** ao ligar, o display já mostra o último valor conhecido do perfil, sem passar por "---".

**Rede**
- **Wi-Fi** configurado pela página (busca de redes; a senha vai **cifrada** pelo Bluetooth).
- **Conexão rápida:** a placa lembra o roteador e o canal da última conexão e conecta direto neles.

**Aparência**
- **Telas iguais ou diferentes**, com edição separada e cópia da tela 1 para a 2.
- 14 fontes; tamanho, cor e posição do número, rótulo, usuário e texto livre.
- Fundo sólido ou degradê (vertical, horizontal, diagonal, radial) e imagem de fundo.
- Ícones vetoriais (nota, coração, estrela, pessoa, diamante) ou **a sua própria imagem**.
- Anéis de borda, arco de meta, sombra, rotação, brilho, separador de milhar, abreviação (12,3K / 12,3 mil) e animação de contagem.
- Biblioteca de 4 imagens (convertidas para RGB565 no navegador; magenta = transparente).
- **Animações (GIF e vídeo curto)** como fundo, em loop, com o número e os textos por cima: a página converte o arquivo em quadros JPEG 240×240 (até 4 animações, 12 a 20 quadros por segundo). Cada display pode ter a sua no modo "diferentes".

**Diamantes (valor digitado)**
- O TikTok **não publica** o total de Diamantes de um criador (só o próprio dono vê o saldo no app), então o número é **digitado na página** (aba *Diamantes*) e gravado na placa, com botões de soma rápida (+100, +500, +1.000, +10.000) e zerar.
- **Cada tela escolhe o que mostra:** seguidores, Diamantes ou **os dois alternando** (de 2 a 60 s). No modo "iguais" vale para as duas; no modo "diferentes", uma tela pode mostrar seguidores e a outra, Diamantes.
- Rótulo próprio ("diamantes"), ícone de **diamante** no lugar do ícone da tela, cor própria para o número, meta própria para o arco de progresso e animação de contagem quando o valor muda.
- A fita de LEDs também **comemora** quando os Diamantes sobem (com marco configurável).

**Fita de LEDs endereçável (opcional)**
- Suporte a fita WS2812B/NeoPixel no pad **P24** (GPIO4; o pino é configurável), com quantidade de LEDs (até 200), ordem das cores e brilho máximo ajustáveis pela página (aba *LEDs*).
- Efeitos: **TikTok** (ciano e rosa fluindo), **barra de meta de seguidores**, arco-íris, cometa, respiração, cintilar, cor fixa. Velocidade, cores, sentido e meta configuráveis, com prévia animada na página.
- **Comemoração:** quando o número de seguidores sobe, a fita solta faíscas ciano, rosa e brancas; ao passar de um marco (por padrão, a cada 1000 seguidores), a festa é maior e mais longa. Botões de teste na página.

**Manutenção**
- **Atualização do firmware pelo ar (OTA) por Bluetooth**, com conferência de SHA-256 antes de ativar.
- Campos de senha com botão **Mostrar/Ocultar**; modo de energia do Wi-Fi ajustável (contra oscilação de brilho).
- Troca de usuário e senha, nome Bluetooth, "manter conectado", reconexão automática e modo demonstração (`?demo`).
- Painel de **situação** em português simples (Wi-Fi, sinal, de onde vem o número, o que deu errado na última leitura e o que fazer) e mensagens de erro sem códigos técnicos.

## Como funciona

```
 Navegador (GitHub Pages)  ──Bluetooth LE──►  ESP32  ──Wi-Fi/HTTPS──►  TikTok (página embed)
   login, ajustes, imagens                      │
                                                └──SPI──►  2 displays GC9A01
```

- **Leitura do TikTok:** a placa baixa `tiktok.com/embed/@usuario` (uma página leve, a que funciona na prática) e extrai o `followerCount`. É um único pedido por atualização. Se falhar, tenta de novo em até 60 s.
- **Partida rápida:** o Wi-Fi começa a conectar logo depois de o display ser desenhado, enquanto o Bluetooth ainda está subindo. A cada leitura bem-sucedida a placa guarda o número (por perfil, e só grava quando ele muda, para poupar a flash). A página mostra "último valor salvo; atualizando…" até chegar o número novo.
- **Atalho do Wi-Fi:** na primeira conexão a placa guarda o roteador e o canal. Nas seguintes pula a busca de redes. Se o atalho não funcionar em 8 s (trocou de roteador ou de canal), ela volta ao modo normal sozinha.
- **Bluetooth e Wi-Fi** dividem o mesmo rádio; o firmware reduz a potência do Wi-Fi e usa a economia de energia dele para o Bluetooth não passar fome.

## Hardware

Placa `LL-CARDIS-M V1.1` com ESP32-D0WD-V3 (16 MB de flash, 8 MB de PSRAM) e displays `LL-CARDIS-D V1.1`. Pinos (extraídos do firmware original):

| Sinal | GPIO |
|---|---|
| SCK | 14 |
| MOSI | 15 |
| DC | 26 |
| RST | 2 |
| CS (display 1) | 27 |
| CS (display 2) | configurável (padrão 13) |

### Fita de LEDs (pad P24)

| Fita | Placa / fonte |
|---|---|
| DIN (dados) | pad **P24** (= GPIO4, confirmado com multímetro; ou outro GPIO livre escolhido na página) |
| GND | GND da placa **e** da fonte de 5 V |
| 5V | fonte de 5 V **própria** da fita (não use o regulador da placa) |

- Corrente: no pior caso, cada LED puxa cerca de 60 mA (branco total). A página calcula o consumo conforme a quantidade e o brilho; **o brilho padrão é baixo (24%)** de propósito.
- Coloque um capacitor de 1000 µF na entrada da fita e um resistor de 330 Ω no fio de dados. O sinal de 3,3 V costuma funcionar com fio curto; se houver falhas, use um conversor de nível (74HCT125).
- A placa já tem alimentação fraca em alguns casos (oscilação de brilho, reinício): a fita **não** deve ser alimentada por ela.
- Se as cores saírem trocadas, mude a *ordem das cores* na página (a maioria das WS2812B é GRB; a fita WS2811 de 12 V testada é BGR).
- Fitas de 12 V (WS2811) funcionam: alimente a fita com a fonte de 12 V dela (GND em comum com a placa) e ligue o fio de dados na ponta de **entrada**. O sinal de 3,3 V da placa acionou a fita testada sem conversor de nível. Nessas fitas cada chip controla um grupo de 3 LEDs, então a *quantidade* na página é o número de grupos.
- O sinal sai pelo **SPI2 com DMA** (versão 1.3.3): cada bit do LED vira 3 bits do SPI a 2,4 MHz, e o DMA entrega os bytes sozinho, sem depender de interrupções no instante certo. Assim o Wi-Fi e o Bluetooth não deformam o sinal (o método antigo, RMT, “borrava” fitas com dezenas de LEDs). Se o SPI não abrir, o firmware usa o RMT como reserva (`LED_USE_SPI` no começo da seção da fita). Roda na tarefa `led` do núcleo 0.
- **Quantidade de LEDs menor que a fita:** os LEDs além da quantidade configurada são **apagados** (ao ligar, ao diminuir a quantidade e ao desligar a fita), então dá para testar com poucos LEDs numa fita comprida.
- **Pinos permitidos na página:** GPIO4, 5, 13, 18, 19, 21, 22, 23, 25, 32 e 33. Ficam de fora, de propósito, o GPIO16 e o GPIO17 (**PSRAM**: usá-los trava a placa), os dos displays, os da flash (6–11), o GPIO12 e os de boot/serial.

### Ligações (telas independentes)

De fábrica **todos os pinos dos dois conectores estão em paralelo**, então os dois displays mostram a mesma imagem. Para telas diferentes, levante/isole o fio **CS** de um dos conectores e ligue-o a um GPIO livre (o pad **P20** = GPIO13, ou o pad **P24** = GPIO4; os dois foram confirmados com multímetro). **Testado:** com o CS do display 2 no pad P20 (GPIO13), as duas telas funcionam de forma independente.

**Correspondência confirmada com multímetro** (continuidade do pad até o pino do chip): P20 = GPIO13 (pino 20 do QFN48) e P24 = GPIO4 (pino 24). Para usar um deles, escolha o pino na aba *Dispositivo* (a placa reinicia). Nunca deixe o GPIO12 em nível alto na inicialização.

## Instalação

### 1. Bibliotecas e Arduino IDE

- Bibliotecas: **LovyanGFX** e **NimBLE-Arduino 2.x** (o resto vem com o pacote ESP32).
- Placa: *ESP32 Dev Module*; Flash Size **16MB**; **PSRAM: Enabled**; Upload Speed 230400 (ou 512000).
- **Partition Scheme:** o projeto inclui `tiktok_followers_display/partitions.csv`. Deixado na pasta do `.ino`, a Arduino IDE o usa no lugar do menu: dois aplicativos de 3 MB (permitem OTA) e cerca de 9,9 MB de arquivos (partição `spiffs`, usada como LittleFS) para imagens e animações.
  - Sem o arquivo, escolha no menu `8M with spiffs (3MB APP/1.5MB SPIFFS)` (só 1,5 MB para arquivos: cabem poucos segundos de animação).
  - Não servem esquemas *No OTA* (Huge APP…) nem *FATFS*.
  - A tabela de partições só muda por gravação com cabo.
- Se uma fonte não compilar, comente a linha dela na tabela `FONTS` e ajuste `NUM_FONTS`.
- **Versão do pacote ESP32 (Boards Manager):** use o **esp32 (Espressif) 4.0.0**, a versão com que o projeto foi desenvolvido e testado. Com a 3.3.13 o código **não compila** (dá erros de compilação), então não use a série 3.x. Como o pacote 4.0.0 não aparece na lista padrão da Arduino IDE, adicione em *Arquivo → Preferências → URLs adicionais* o endereço `https://espressif.github.io/arduino-esp32/package_esp32_index.json` e instale a 4.0.0 em *Gerenciador de Placas*.
- **Caminho sem espaços (Windows):** se o nome da sua pasta de usuário tiver espaço, a compilação pode falhar com `'C:\Users\Nome' não é reconhecido como um comando`. Mova o projeto para `C:\Arduino\…` e aponte os dados da IDE para `C:\Arduino15` no arquivo `.arduinoIDE\arduino-cli.yaml`.

### 2. Gravação na placa original

1. Abra `tiktok_followers_display/tiktok_followers_display.ino`.
2. **Faça backup da flash original antes** (`esptool read-flash`).
3. Ligue o pad `DTR` ao GND e o pad `RTS` ao 3V3 da placa, conecte o adaptador USB-serial (TX↔RX cruzados, GND comum) e alimente a placa.
4. Grave pela Arduino IDE, **remova os fios** e reinicie a alimentação.

### 3. Atualizações seguintes (OTA)

*Sketch → Exportar Binário Compilado*, abra a aba *Dispositivo* da página e envie o arquivo `tiktok_followers_display.ino.bin` (não o `merged`, o `bootloader` ou o `partitions`). Leva alguns minutos; a placa confere o SHA-256, ativa a nova versão e reinicia. Se falhar antes do fim, a versão atual continua. Um programa defeituoso, porém, exige gravação por cabo.

### 4. Página no GitHub Pages

Publique a pasta `docs/` (*Settings → Pages →* Branch `main`, pasta `/docs`). A página exige HTTPS (Web Bluetooth).

**Navegadores:** Chrome e Edge (Windows, macOS, Linux, ChromeOS, Android). Firefox e Safari não têm Web Bluetooth; no iPhone, use o app Bluefy (a página foi adaptada a ele, mas essa adaptação ainda não foi verificada num aparelho real; veja [Estado dos testes](#estado-dos-testes)).

## Primeiros passos

1. Ligue a placa, abra a página e toque em **Conectar por Bluetooth**; escolha `TikTok-Display`.
2. Entre com o login de fábrica `admin` / `mudar123` e **troque a senha** na aba *Dispositivo*.
3. Na aba *Wi-Fi*, escolha a rede e digite a senha.
4. Na aba *Perfil*, informe o usuário do TikTok e o intervalo de atualização.
5. Nas abas *Aparência* e *Imagens*, deixe o visual do seu jeito. Se quiser mostrar **Diamantes**, digite o valor na aba *Diamantes* e escolha o que cada tela exibe. Com uma fita de LEDs ligada, configure-a na aba *LEDs*.
6. Para ver tudo sem a placa, abra a página com `?demo`.

Marcando "Manter conectado neste aparelho", a página guarda o login e entra sozinha nas próximas vezes (ela tenta reabrir a placa já autorizada; se o navegador não permitir, basta tocar em Conectar e escolher a placa).

## Personalização

Pela página: tudo o que está em [Funcionalidades](#funcionalidades) (o valor de Diamantes, aliás, só existe pela página: ele é digitado por você). No código (início do `.ino`): pinos, frequência SPI, `PANEL_INVERT` / `PANEL_RGB_ORDER`, nome BLE, potência do Wi-Fi, `MIN_INTERVAL_S`, `DEBUG_SERIAL` e `RESET_AUTH_ON_BOOT` (volta ao login de fábrica).

## Segurança

- Login por desafio-resposta; nonce de uso único (30 s); bloqueio após 5 falhas (15 s dobrando, máximo de 5 min); a autorização vale só para a conexão BLE.
- A senha do Wi-Fi e a nova chave de senha viajam cifradas por um fluxo derivado da chave do login e do nonce. O Bluetooth em si **não** é pareado nem cifrado: quem estiver perto vê o tráfego (mas não a senha). Não é projeto para dados críticos.
- "Manter conectado" guarda no navegador a chave derivada (não a senha): use só em aparelho seu.
- O HTTPS do TikTok é acessado **sem validar o certificado** (`setInsecure`).

## Limitações

- **Diamantes são manuais:** nenhuma fonte pública entrega o total de Diamantes de um criador. O valor mostrado é o que você digitar; a placa não o lê do TikTok.
- **Fonte dos dados frágil:** o TikTok não tem API pública gratuita. A placa lê a página pública *embed* do perfil e procura `followerCount`. O TikTok pode bloquear, exigir verificação ou mudar a página, e isso pode ir contra os termos de uso dele. Alternativa estável: *URL personalizada* para um JSON próprio.
- **Animações:** só JPEG *baseline* (a página já gera assim); sem som; o brilho não afeta o vídeo; a velocidade real depende do conteúdo (quadros grandes = menos quadros por segundo). Perde-se a transparência do GIF. A conversão usa `ImageDecoder` (GIF/WebP) e `<video>` (MP4/WebM): use Chrome ou Edge no computador.
- O OTA não tem *rollback* automático, e não há assinatura do firmware: quem tem o login pode gravar qualquer programa.
- O logotipo do TikTok **não** é incluído: envie a sua própria imagem como ícone.
- Fontes só de dígitos (7 segmentos, dígitos grandes) mostram apenas números.
- A prévia da página é aproximada (as fontes reais da placa são bitmap).

## Solução de problemas

| Sintoma | O que fazer |
|---|---|
| Não aparece "TikTok-Display" | Reinicie a placa; confira que o Bluetooth está ligado e a página em HTTPS. |
| Imagens: "FS não iniciou" | O esquema de partição não tem `SPIFFS`. Use o `partitions.csv` do projeto. |
| Cores trocadas ou negativo | Ajuste `PANEL_RGB_ORDER` / `PANEL_INVERT`. |
| Tela em branco ou com lixo | Reduza `SPI_FREQ_HZ` para 20000000. |
| Segundo display igual ao primeiro | O CS ainda está em paralelo (veja [Ligações](#ligações-telas-independentes)). |
| Fica pedindo login mesmo com "Manter conectado" | O navegador não reabre o Bluetooth sozinho: toque em Conectar e escolha a placa; o login entra sem senha. "Sair" e a troca de senha apagam o login salvo. |
| O brilho do display oscila ("flicker") depois de conectar ao Wi-Fi | O rádio Wi-Fi puxa corrente em rajadas e a alimentação da placa oscila. Na aba *Dispositivo*, em **Energia do Wi-Fi**, teste *Desligar o Wi-Fi entre as leituras* (o Wi-Fi só liga na hora de buscar o número) e, depois, *Rádio sempre ligado* (corrente constante). Se persistir, o conserto é de hardware: um capacitor de 100–470 µF perto do regulador/ESP32 ou uma fonte melhor. |
| A placa reinicia sozinha alguns segundos depois de começar uma animação | Abra o monitor serial (115200, fios DTR/RTS removidos) e leia a linha "Ultimo reinicio" depois da queda: *brownout* = alimentação fraca; *panic* = erro de programa (cole o texto que vem junto); *watchdog* = travamento. Enquanto a animação toca, o log escreve a cada 2 s a linha `VID ...` (memória livre, pilha, tempo por quadro). No início do `.ino` há três chaves de teste: `CPU_MHZ` (160 consome menos), `BROWNOUT_DETECTOR` (0 desliga o detector, só para teste) e `LOOP_STACK_BYTES`. |
| A fita de LEDs não acende ou acende errado | Confira o GND em comum com a fonte de 5 V, a ordem das cores e se *Fita ligada* está marcado. Sem acender nada: confira primeiro o **sentido da fita**. O fio de dados vai na ponta de ENTRADA (a seta impressa na fita aponta para dentro dela); ligado na ponta final, ela não acende. Depois confira 12 V/5 V da fonte da fita, o GND em comum e o resistor de 330 Ω. Só então desconfie do pino: o pad P24 é o GPIO4; se você usar outro pad, escolha na página exatamente o pino ligado à fita. Cores trocadas: mude a *Ordem das cores* na aba LEDs (a fita testada, uma WS2811 de 12 V, é **BGR**). **Não vá testando pinos ao acaso:** cada pino escolhido passa a emitir o sinal da fita na hora. Piscadas ou cores aleatórias: fio de dados longo, falta do resistor de 330 Ω ou necessidade de um conversor de nível. |
| No iPhone (Bluefy) a placa não aparece, a conexão falha ou os comandos não fazem nada | Use o app **Bluefy** (o Safari não tem Web Bluetooth). Se a lista vier vazia, toque em **Mostrar todos os dispositivos** e escolha a placa pelo nome. A página já cuida das diferenças do Bluefy: usa a escrita `writeValue` (ele não tem `writeValueWithResponse`), enfileira as operações, limita os pacotes a ~178 bytes, tenta conectar 3 vezes e traz SHA-256/HMAC próprios caso `crypto.subtle` não exista. Se algo falhar, a página explica em português o que fazer; se ela nem conseguir iniciar, aparece um aviso com uma seção recolhida *Detalhes técnicos*, que ajuda a diagnosticar o problema. |
| A placa reinicia sozinha, desconecta do celular toda hora ou não atualiza o número | Abra a aba **Dispositivo → Diagnóstico da placa** (versão 1.3.2): ela mostra os últimos reinícios e **o motivo de cada um** (queda de tensão, erro de programa, travamento), a memória livre, o PSRAM e a flash. **Queda de tensão:** fonte fraca ou cabo ruim (use 5 V / 2 A, cabo curto, teste sem a fita de LED). **PSRAM “não encontrada” ou flash menor que 16 MB:** opção esquecida na IDE (*PSRAM: Enabled*, *Flash Size: 16MB*) e a placa fica instável; ajuste e grave de novo (a placa mostra “PSRAM DESLIGADA” na tela quando isso acontece). **Erro de programa ou travamento:** abra o Monitor Serial (115200) e guarde as linhas `Guru Meditation` / `Backtrace`. A cada 30 s o firmware escreve na serial uma linha `MEM …` com memória e pilhas. **Número que não atualiza:** a aba *Perfil → Situação* diz em frases simples onde está o problema; `memória` baixa é adiada e repetida em 20 s, e quando o TikTok barra a placa (verificação anti-robô) ela espera 5 min antes de tentar de novo, para não piorar o bloqueio. |
| A placa entrou em reinício infinito depois de eu escolher um pino da fita (e sumiu do Bluetooth) | Os pinos **GPIO16 e GPIO17** são o CS e o clock da PSRAM externa; usá-los como saída trava a placa. A partir da versão 1.3.1 eles não aparecem mais na lista, e a placa se protege: um pino gravado que hoje não é permitido, ou um reinício nos 10 s seguintes à troca de pino, desliga a fita na partida e a página avisa. **Para recuperar uma placa que já está em reinício:** grave o firmware novo por cabo (a configuração é mantida e o pino ruim é descartado na partida). Se ainda assim ela não subir, grave uma vez com *Tools → Erase All Flash Before Sketch Upload → Enabled* (apaga tudo: Wi-Fi, senha, telas, imagens e animações; volta ao login `admin` / `mudar123`) e depois volte a opção para *Disabled*. |
| Esqueci a senha | Defina `RESET_AUTH_ON_BOOT 1`, grave, entre com o login de fábrica, troque a senha e volte para 0. |

**"O TikTok respondeu, mas sem o número de seguidores" / "O TikTok pediu uma verificação anti-robô".** O TikTok reconhece clientes que não são navegadores e pode limitar o seu IP. Pedidos frequentes demais pioram o bloqueio: **aumente** o intervalo de atualização, pois ele limita pedidos por hora. O monitor serial (115200, com os fios DTR/RTS **removidos**) mostra em cada tentativa o código, os bytes lidos e o início da resposta (linhas `FETCH ...`); cole-as num issue para investigar. A saída estável é a **URL personalizada**: aponte para um serviço seu (ou de terceiros, respeitando os termos dele) que devolva JSON como `{"followerCount":12345}` e informe o nome do campo na página.

**O Bluetooth cai ou some depois de ligar o Wi-Fi.** O firmware reduz a potência do Wi-Fi, liga a economia de energia dele, usa timeout de 10 s na conexão BLE, faz buscas de rede mais curtas e refaz o anúncio Bluetooth se ele parar. Se ainda acontecer, abra o monitor serial a 115200 e leia a linha "Ultimo reinicio" e as mensagens `BLE:` / `WiFi:`: *brownout* indica fonte fraca; *panic*, erro de programa (mande o texto). Defina `DEBUG_SERIAL 0` para silenciar.

## Para desenvolvedores (protocolo)

Serviço `7a3c0000-5e1d-4b8a-9c2f-6d4e8b1a30f5`; características:

| UUID | Nome | Uso |
|---|---|---|
| `…0001` | CMD | escrita: `verbo chave=valor&…` (≤ 512 B) |
| `…0002` | EVT | notificação: JSON entre `\n` |
| `…0003` | IMG | escrita: offset LE32 + dados (imagens) |
| `…0004` | OTA | idem, para o firmware |
| `…0005` | VID | idem, para animações |

- **Login:** `nonce` → `{salt,nonce}`; `K = KDF(salt,user,pass)` (SHA-256 de `salt:user:pass` e 1999× `SHA256(h‖salt)`); `auth u=&r=HMAC(K,"auth|"+nonce)`.
- **Comandos após o login:** `all`, `cfg`, `disp d=`, `resetd`, `wifi` (cifrado), `wifi_clear`, `scan`, `led`, `dia`, `ledtest`, `fetch`, `passwd`, `name`, `img`, `img_abort`, `imgdel`, `ota`, `ota_abort`, `vid`, `vid_abort`, `viddel`, `reboot`, `logout`, `status`.
- **OTA:** `nonce`, depois `ota s=<bytes>&h=<sha256>&r=HMAC(K,"ota|"+nonce+"|"+s+"|"+h)`; a placa responde `ready` (tamanho do pedaço, janela de 16 KB); a página envia pedaços na característica OTA e espera os `ack` a cada 16 KB; o fim é `done` ou `err`.
- **Animações:** `vid s=<espaço>&n=<bytes>&f=<quadros>&r=<fps>` → `ready`; pedaços na característica VID com `ack` a cada 16 KB; fim `done` / `err`. Arquivo `.tkv`: `TKV1`, quadros (u16 LE), fps (u8), 0; depois, por quadro, tamanho (u32 LE) + JPEG baseline 240×240.
- **Status (`stat`):** inclui o último erro (`err`: 1 sem Wi-Fi, 2 sem usuário/URL, 3 rede/TLS, 4 HTTP, 5 sem o número, 6 pouca memória, 7 bloqueio/verificação), o código HTTP, os bytes lidos (`lb`), a origem do número (`ls`) e se ele veio da memória (`ca`).
- **Diamantes:** `dia v=<valor>&s0=&s1=&alt=&ic=&uc=&col=&gl=&cel=&ms=&lb=<rótulo em hex>` (`s0`/`s1`: 0 seguidores, 1 Diamantes, 2 alterna). A resposta é o evento `{"t":"dia",…}`, também enviado em `all`. Gravado na flash (namespace `tkdia`).
- Textos são enviados em hexadecimal; cores como `rrggbb`.

## Estrutura

```
tiktok_followers_display/tiktok_followers_display.ino   firmware (arquivo único)
tiktok_followers_display/partitions.csv                  tabela de partições (OTA + ~9,9 MB de arquivos)
docs/index.html, docs/sw.js                              página de controle
README.md, LICENSE
```

## Estado dos testes

| Item | Resultado |
|---|---|
| **Compilação do `.ino` na Arduino IDE** | **OK** |
| **Funcionamento na placa (displays, BLE, Wi-Fi, TikTok)** | **OK** |
| Leitor de `followerCount` e formatação de números (compilados no PC) | OK |
| Derivação de chave/HMAC: JavaScript × código C++ do firmware | resultados idênticos |
| Página em Chrome (modo demonstração): login, Wi-Fi cifrado, troca de senha, envio de imagem, telas diferentes | OK |
| OTA na página (arquivo inválido recusado, envio em pedaços com confirmações, SHA-256 conferido pela placa simulada) | OK |
| Animações: conversão de GIF e WebM no Chrome, envio em pedaços, arquivo `.tkv` lido pela lógica do player do firmware (compilada no PC): 15 fps, loop, quadros JPEG baseline | OK |
| Efeitos da fita de LEDs: a mesma conta no firmware (C++, compilada no PC) e na página (JavaScript), comparadas em milhares de pixels | resultados idênticos |
| Aba *LEDs* da página em modo demonstração (efeitos, ajustes, testes de comemoração) e em celular de 360 px | OK |
| Telas independentes **na placa real** (CS do display 2 no pad P20 / GPIO13) | OK |
| Mensagens de erro e painel de situação da página (erros simulados do Bluetooth e todos os erros de leitura) e atualização dos nomes dos espaços de imagem/animação após o envio | OK |
| Aba *Diamantes* da página em modo demonstração (valor, somas rápidas, escolha por tela, alternância na prévia, rótulo, cor, meta, LED) e em celular de 360 px | OK |
| Valor e ajustes de Diamantes: validação, JSON e limites do firmware (trecho compilado no PC) | OK |
| Exibição de Diamantes, alternância e comemoração de LED **na placa real** | OK |
| Fita de LEDs **na placa real** (sinal RMT, pino P24 = GPIO4 confirmado com multímetro, fita WS2811 de 12 V com ordem BGR) | OK (acende, cores e comemoração testados) |
| Saída da fita por SPI+DMA, apagar LEDs além da quantidade e buffers de envio na PSRAM (versão 1.3.3) | codificação dos bits testada no PC (milhares de quadros, decodificada de volta); **não compilado nem testado na placa** |
| Proteção dos pinos da fita (GPIO16/17 fora da lista, limpeza do pino salvo e trava contra reinício) e painel *Diagnóstico da placa* (motivos de reinício, memória) | página em modo demonstração: OK · firmware **não compilado nem testado na placa** |
| Firmware 1.3.2 (registro de reinícios na RTC, verificação de PSRAM, pedido ao TikTok mais enxuto, tarefa dos LEDs com pilha de 6 KB) | trecho do registro testado no PC; o resto **não compilado nem testado na placa** |
| Caminho do Bluefy simulado no Chrome (sem `writeValueWithResponse` e sem `crypto.subtle`): lista de dispositivos, nova tentativa após falha, login e “Mostrar todos” | OK |
| SHA-256/HMAC em JavaScript puro comparados com o OpenSSL (tamanhos de 0 a 100 000 bytes) | resultados idênticos |
| Funcionamento **no Bluefy real** (iPhone) | OK |
| Página em celular de 360 px de largura (sem rolagem horizontal em nenhuma aba) | OK |
| Envio de animação e OTA **pela placa real** (gravação em arquivo, `Update`, SHA-256) | ainda não verificado separadamente |

## Autoria

Igor Isaias Banlian, com a ajuda do Claude Sonnet 5.5 (Anthropic). Copyright (C) 2026 Igor Isaias Banlian.

## Licença

**GNU General Public License v3.0 only** (`GPL-3.0-only`). Você pode usar, estudar, modificar e redistribuir, desde que mantenha a mesma licença, os avisos de copyright e o código-fonte disponível. Sem garantia. Adicione o texto oficial como `LICENSE`, baixado de <https://www.gnu.org/licenses/gpl-3.0.txt>.

## Créditos

[LovyanGFX](https://github.com/lovyan03/LovyanGFX), [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) e o núcleo Arduino-ESP32 (Espressif).
