# Contador de Seguidores do TikTok em displays redondos (ESP32 + GC9A01)

![Licença: GPL v3](https://img.shields.io/badge/licen%C3%A7a-GPL%20v3-blue)
![Plataforma: ESP32](https://img.shields.io/badge/plataforma-ESP32-red)
![Configuração: Bluetooth LE](https://img.shields.io/badge/configura%C3%A7%C3%A3o-Bluetooth%20LE-informational)
![IDE: Arduino](https://img.shields.io/badge/IDE-Arduino-00979D)
![LEDs: WS2812B / NeoPixel](https://img.shields.io/badge/LEDs-WS2812B%20%2F%20NeoPixel-green)

![Quatro telas de exemplo: seguidores, Diamantes, meta dourada e estilo digital](docs/telas.png)

Mostra o número de seguidores de um perfil do TikTok em **dois displays redondos GC9A01 (240×240)** da placa *Devil's Eye V6.0* (`LL-CARDIS-M V1.1`, ESP32-D0WD-V3). Toda a configuração é feita por **Bluetooth LE**, em uma **página web hospedada no GitHub Pages**, protegida por **login e senha**: a senha nunca trafega.

O firmware é **um único arquivo `.ino`** e a página é um único `index.html`. Não há servidor nem conta em nuvem: os dados vão do navegador direto para a placa.

**Sumário:** [Funcionalidades](#funcionalidades) · [Hardware](#hardware) · [Instalação](#instalação) · [Primeiros passos](#primeiros-passos) · [Botões e LED1](#botões-e-led1) · [Como funciona](#como-funciona) · [Segurança](#segurança) · [Limitações](#limitações) · [Solução de problemas](#solução-de-problemas) · [Protocolo](#para-desenvolvedores-protocolo) · [Estado dos testes](#estado-dos-testes) · [Licença](#licença)

> [!NOTE]
> Versão atual: **2.0.0**. As mudanças de cada versão estão em [CHANGELOG.md](CHANGELOG.md), e o que já foi testado, em [Estado dos testes](#estado-dos-testes).

## Funcionalidades

**Dados**
- Perfil do TikTok (o "@") e intervalo de atualização, a partir de 15 s.
- Três fontes: página pública do perfil, **URL personalizada** (qualquer JSON seu, com `{u}` no lugar do usuário) ou número manual.
- Ao ligar, a tela já mostra o último número conhecido, sem passar por "---".

**Telas**
- Os dois displays iguais ou cada um com a sua aparência.
- **8 temas prontos**, 14 fontes, e ajuste de tamanho, cor e posição de cada texto.
- Fundo sólido, degradê, imagem ou **animação (GIF ou vídeo curto)**.
- Ícones, ou a sua própria imagem; anéis, arco de meta, sombra, rotação, brilho e contagem animada.
- Biblioteca com 4 imagens e 4 animações gravadas na placa.

**Diamantes**
- O TikTok não publica o total de Diamantes de um criador, então o número é **digitado na página**.
- Cada tela mostra seguidores, Diamantes ou os dois alternando.

**Fita de LEDs (opcional)**
- Fitas WS2812B, WS2811 e NeoPixel, com até 200 LEDs, no pad **P24**.
- Sete efeitos, entre eles as cores do TikTok e uma barra de meta de seguidores.
- **Comemoração** quando chegam seguidores ou Diamantes, com uma festa maior a cada marco.
- **Limite de corrente**, para a fita não derrubar a fonte.

**Placa**
- **Botões S1 e S2** e **LED1** com função escolhida na página.
- Atualização do firmware por Bluetooth, que **volta sozinha para a versão anterior** se a nova travar.
- **Diagnóstico** na página: motivo de cada reinício, memória e o ponto exato do último travamento, sem cabo.
- Cópia de segurança das configurações em um arquivo.

## Hardware

Placa `LL-CARDIS-M V1.1` com ESP32-D0WD-V3, 16 MB de flash e 8 MB de PSRAM, e displays `LL-CARDIS-D V1.1`.

### Pads livres da placa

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

### Pinos dos displays

| Sinal | GPIO |
|---|---|
| SCK | 14 |
| MOSI | 15 |
| DC | 26 |
| RST | 2 |
| CS do display 1 | 27 |
| CS do display 2 | 13 (pad P20) |

### Telas independentes

De fábrica os dois conectores estão em paralelo, então os displays mostram a mesma imagem. Para separar as telas:

1. Solte ou isole o fio **CS** de um dos conectores.
2. Ligue esse fio ao pad **P20**.
3. Na página, escolha **Telas → Diferentes**.

### Fita de LEDs

| Fita | Ligação |
|---|---|
| DIN (dados) | pad **P24** |
| GND | GND da placa **e** da fonte da fita |
| 5 V ou 12 V | fonte **própria**, na tensão da fita |

- **Sentido:** o fio de dados entra na ponta de onde a seta impressa na fita **sai**. Na outra ponta, nada acende.
- **Ordem das cores:** a maioria das WS2812B é GRB. Uma WS2811 de 12 V testada é BGR.
- **Fitas de 12 V (WS2811):** cada chip controla 3 LEDs. Na página, informe a quantidade de grupos.
- **Corrente:** cada LED puxa até 60 mA em branco total. A página calcula o consumo e o limite de corrente segura o excesso.
- **Proteção recomendada:** capacitor de 1000 µF na entrada da fita e resistor de 330 Ω no fio de dados.
- **Sinal:** os 3,3 V da placa costumam bastar com fio curto. Se os LEDs piscarem ao acaso, use um conversor de nível (74HCT125).

## Instalação

### 1. Arduino IDE

1. Em *Arquivo → Preferências → URLs adicionais*, inclua `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
2. No *Gerenciador de Placas*, instale **esp32 (Espressif) 4.0.0**, a versão usada no desenvolvimento. Com a 3.3.13 o projeto não compilou.
3. No *Gerenciador de Bibliotecas*, instale **LovyanGFX** e **NimBLE-Arduino 2.6.0 ou mais nova** (a primeira que compila com o pacote 4.x).
4. Escolha a placa *ESP32 Dev Module* e ajuste:

| Opção | Valor |
|---|---|
| Flash Size | **16MB (128Mb)** |
| PSRAM | **Enabled** |
| Partition Scheme | **Custom** (usa o `partitions.csv` da pasta do `.ino`) |
| Upload Speed | 230400 (ou 512000) |

O `partitions.csv` reserva dois espaços de 3 MB para o programa (necessários para atualizar por Bluetooth) e 9,9 MB para imagens e animações. Ele só entra em vigor na gravação por cabo.

> [!TIP]
> No Windows, se o nome da sua pasta de usuário tiver espaço, a compilação pode falhar com `'C:\Users\Nome' não é reconhecido como um comando`. Ponha o projeto em `C:\Arduino\` e aponte os dados da IDE para `C:\Arduino15` no arquivo `.arduinoIDE\arduino-cli.yaml`.

### 2. Primeira gravação, por cabo

1. **Faça uma cópia da flash original** (`esptool read-flash`).
2. Ligue o pad `DTR` ao GND e o pad `RTS` ao 3V3.
3. Conecte o adaptador USB-serial (TX e RX cruzados, GND em comum) e alimente a placa.
4. Grave pela Arduino IDE.
5. **Remova os dois fios** e desligue e ligue a placa.

### 3. Atualizações seguintes, por Bluetooth

1. Na Arduino IDE: *Sketch → Exportar Binário Compilado*.
2. Na página: *Dispositivo → Atualização do firmware*, com o arquivo `tiktok_followers_display.ino.bin`. Não use o `merged`, o `bootloader` nem o `partitions`.
3. Não desligue a placa durante o envio nem nos **30 segundos** depois de ela reiniciar.

A placa confere o arquivo antes de usá-lo. Se a versão nova travar ou a energia cair nesses 30 segundos, ela volta para a anterior.

### 4. Página no GitHub Pages

Publique a pasta `docs/` em *Settings → Pages → Branch `main`, pasta `/docs`*. O Bluetooth só funciona em endereço `https://`.

**Navegadores:** Chrome e Edge no Windows, macOS, Linux, ChromeOS e Android. No iPhone, use o app **Bluefy**. Firefox e Safari não têm Web Bluetooth.

## Primeiros passos

1. Ligue a placa, abra a página e toque em **Conectar por Bluetooth**. Escolha `TikTok-Display`.
2. Entre com `admin` / `mudar123` e **troque a senha** em *Dispositivo*.
3. Em *Wi-Fi*, escolha a rede. A placa só usa 2,4 GHz.
4. Em *Perfil*, informe o usuário do TikTok e o intervalo.
5. Em *Aparência*, comece por um tema pronto e ajuste o que quiser.

Para conhecer a página sem a placa, abra-a com `?demo` no fim do endereço.

## Botões e LED1

| Botão | Toque curto | Segurar |
|---|---|---|
| **S1** | troca entre seguidores e Diamantes | lê os seguidores na hora |
| **S2** | próximo efeito da fita | liga ou desliga a fita |
| **S1 + S2 por 10 s** | | volta ao login `admin` / `mudar123` |

Essas são as funções de fábrica. Em *Dispositivo → Botões e LED da placa* dá para trocar cada uma e escolher outras: mudar o brilho, fazer uma festa na fita, apagar as telas ou reiniciar. O LED1 vem desligado e pode indicar o Wi-Fi, o Bluetooth, a chegada de seguidores ou a leitura do TikTok.

O firmware espera que o botão ligue o pad ao **GND**. Para conferir a ligação, abra a página e aperte: a bolinha ao lado do nome do botão acende. Se o seu circuito for o contrário, mude `BTN_ACTIVE` no começo do `.ino`.

## Como funciona

```
 Navegador (GitHub Pages)  ──Bluetooth LE──►  ESP32  ──Wi-Fi/HTTPS──►  TikTok (página embed)
   login, ajustes, imagens                      ├──SPI3──►  2 displays GC9A01
                                                └──SPI2──►  fita de LEDs
```

- **Leitura do TikTok:** a placa baixa `tiktok.com/embed/@usuario` e extrai o campo `followerCount`.
- **Novas tentativas:** depois de uma falha de rede, a espera é de 15 s, 30 s, 1, 2 e 4 min. Se o TikTok barrar a placa, é de 5, 10, 20 e 40 min, porque insistir prolonga o bloqueio.
- **Memória:** a conexão segura, as imagens e os buffers ficam na PSRAM. A memória interna fica para o Wi-Fi e o Bluetooth, os únicos que não podem usar outra.
- **Telas:** o fundo fica pronto na memória e só as linhas que mudaram vão para o display.
- **Fita:** o sinal sai pelo SPI2 com DMA. O Wi-Fi e o Bluetooth não conseguem atrasá-lo.
- **Proteções:** um vigia reinicia a placa se o programa parar por 20 s. Depois de três reinícios por defeito seguidos, ela liga em **modo seguro**, sem fita e sem animações, para que a página continue acessível.

## Segurança

- Login por desafio e resposta (HMAC-SHA256), com desafio de uso único. Depois de 5 erros, bloqueio de 15 s que dobra até 5 min.
- A senha do Wi-Fi e a senha nova do login viajam cifradas.
- O Bluetooth em si não é pareado nem cifrado: quem estiver por perto vê o resto do tráfego. Não use em dados críticos.
- **Quem tem a placa na mão pode zerar a senha** segurando S1 e S2. É de propósito: também poderia regravá-la por cabo.
- Quem tem o login pode gravar qualquer firmware, porque os arquivos não são assinados.
- O HTTPS do TikTok é acessado sem validar o certificado.
- "Manter conectado" guarda no navegador uma chave derivada, não a senha. Use só em aparelho seu.

## Limitações

- **A fonte dos dados é frágil.** O TikTok não tem API pública gratuita para isso. Ele pode bloquear a placa ou mudar a página a qualquer momento, e a leitura automática pode contrariar os termos de uso dele. A alternativa estável é a *URL personalizada*.
- **Os Diamantes são manuais.** Nenhuma fonte pública informa o total de um criador.
- **Acentos:** as fontes dos displays não os têm. "Até já" aparece como "Ate ja", na placa e na prévia.
- **Animações:** sem som, de 12 a 20 quadros por segundo. Converta-as no Chrome ou no Edge, de preferência no computador.
- **Logotipo do TikTok:** não vem no projeto. Envie a sua imagem como ícone.
- A prévia da página é aproximada, porque as fontes da placa são diferentes.

## Solução de problemas

**Comece por *Dispositivo → Diagnóstico da placa*.** Ele diz por que a placa reiniciou, em português, e o botão *Copiar diagnóstico* junta tudo o que é preciso para pedir ajuda.

| Sintoma | O que fazer |
|---|---|
| "TikTok-Display" não aparece na lista | Confira o Bluetooth do aparelho e se a página está em `https://`. Toque em **Mostrar todos os dispositivos**. |
| Esqueci a senha | Segure **S1 e S2 juntos por 10 s**. Sem botões: grave com `RESET_AUTH_ON_BOOT` em 1, troque a senha e volte para 0. |
| O número não atualiza | A frase em *Perfil → Situação* diz onde está o problema. Se o TikTok barrou a placa, aumente o intervalo. |
| O Wi-Fi não conecta | A aba *Wi-Fi* diz se a senha está errada ou se a rede não foi encontrada. Redes de 5 GHz não servem. |
| A placa reinicia sozinha | Veja o motivo no diagnóstico. *Queda de tensão*: fonte, cabos ou fita puxando demais. *Travou*: copie o diagnóstico e abra uma *issue*. |
| "Modo seguro" na tela | A placa reiniciou por defeito três vezes seguidas. Corrija a causa e toque em *Reiniciar no modo normal*. |
| "PSRAM DESLIGADA" na tela | Na Arduino IDE, ponha *PSRAM* em *Enabled* e grave de novo. |
| Reinício sem fim, sem Bluetooth | Grave o firmware por cabo; as configurações são mantidas. Se não bastar, grave uma vez com *Erase All Flash Before Sketch Upload* ligado, que apaga tudo, e desligue a opção depois. |
| A fita não acende | Confira a seta da fita, o GND em comum, a fonte e se *Fita ligada* está marcada. |
| Cores trocadas na fita | Mude a *Ordem das cores* na aba *LEDs*. |
| LEDs piscando ao acaso | Fio de dados longo ou sinal fraco: encurte o fio ou use um 74HCT125. |
| O brilho da tela oscila com o Wi-Fi ligado | Em *Dispositivo → Energia do Wi-Fi*, escolha *Desligar o Wi-Fi entre as leituras*. Se persistir, ponha um capacitor de 100 a 470 µF perto do ESP32. |
| Segundo display igual ao primeiro | O CS ainda está em paralelo. Veja [Telas independentes](#telas-independentes). |
| Cores trocadas ou em negativo na tela | Ajuste `PANEL_RGB_ORDER` ou `PANEL_INVERT` no `.ino`. |
| Tela em branco ou com lixo | Reduza `SPI_FREQ_HZ` para 20000000. |
| "Manter conectado" pede para escolher a placa | O navegador não reabre o Bluetooth sozinho. Escolha a placa e você entra sem digitar a senha. |

**Para encontrar a linha de um travamento.** O diagnóstico mostra os endereços do *backtrace*. Com o `.elf` da **mesma** compilação, que a Arduino IDE gera junto com o binário exportado:

```
xtensa-esp32-elf-addr2line -pfiaC -e tiktok_followers_display.ino.elf 0x400d1234 0x400d5678
```

**Pelo Monitor Serial** (115200, com os fios DTR e RTS removidos): `FETCH` mostra cada leitura do TikTok, `MEM` mostra a memória a cada 30 s e `VID`, a animação. `DEBUG_SERIAL 0` desliga essas mensagens.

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
- **Botões e LED1:** `io s1s=&s1l=&s2s=&s2l=&l1=&li=`. Funções: 0 nada, 1 ler agora, 2 trocar tela, 3 fita, 4 efeito, 5 brilho, 6 festa, 7 apagar telas, 8 reiniciar. O evento `btn` avisa cada aperto.
- **Diamantes:** `dia v=&s0=&s1=&alt=&ic=&uc=&col=&gl=&cel=&ms=&lb=`. Em `s0` e `s1`: 0 seguidores, 1 Diamantes, 2 alterna.
- **OTA:** `ota s=<bytes>&h=<sha256>&r=HMAC(K,"ota|"+nonce+"|"+s+"|"+h)`. A placa responde `ready`, confirma com `ack` a cada 16 KB e termina com `done` ou `err`.
- **Animações:** `vid s=&n=&f=&r=`, com o mesmo esquema. Arquivo `.tkv`: `TKV1`, quadros (u16 LE), fps (u8), 0; depois, por quadro, tamanho (u32 LE) e JPEG *baseline* 240×240.
- **Apagar tudo:** `factory r=HMAC(K,"factory|"+nonce)`.
- **Situação (`stat`):** `err` é 1 sem Wi-Fi, 2 sem usuário ou URL, 3 rede, 4 HTTP, 5 sem o número, 6 memória, 7 bloqueio. `nx` são os segundos até a próxima leitura; `wr`, o motivo do Wi-Fi (1 senha, 2 rede não encontrada); `sm`, modo seguro; `rb`, atualização desfeita.
- **Travamento (`crash`):** tarefa, motivo, endereço e *backtrace* do último *core dump*. `dclr` apaga.
- Textos vão em hexadecimal; cores, como `rrggbb`.

## Estrutura

```
tiktok_followers_display/tiktok_followers_display.ino   firmware (arquivo único)
tiktok_followers_display/partitions.csv                 tabela de partições
docs/index.html, docs/sw.js, docs/telas.png             página de controle
README.md, CHANGELOG.md, LICENSE
```

## Estado dos testes

"PC" é teste automático no computador. "Placa" é teste na placa real, feito pelo autor.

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
| Página 2.0.0 (demonstração, celular de 360 px, queda de conexão) | 53 verificações | **a testar** |

## Autoria

Igor Isaias Banlian, com a ajuda do Claude Sonnet 5.5 e do Claude Opus 5.6 (Anthropic). Copyright (C) 2026 Igor Isaias Banlian.

## Licença

**GNU General Public License v3.0 only** (`GPL-3.0-only`). Você pode usar, estudar, modificar e redistribuir, desde que mantenha a mesma licença, os avisos de copyright e o código-fonte disponível. Sem garantia. O texto oficial vai no arquivo `LICENSE`, baixado de <https://www.gnu.org/licenses/gpl-3.0.txt>.

## Créditos

[LovyanGFX](https://github.com/lovyan03/LovyanGFX), [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) e o núcleo Arduino-ESP32 (Espressif).
