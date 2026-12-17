# Contador de Seguidores do TikTok em displays redondos (ESP32 + GC9A01)

Mostra o número de seguidores de um perfil do TikTok em **dois displays redondos GC9A01 (240×240)** da placa *Devil's Eye V6.0* (`LL-CARDIS-M V1.1`, ESP32-D0WD-V3). Toda a configuração é feita por **Bluetooth LE**, a partir de uma **página web hospedada no GitHub Pages**, protegida por **login e senha** (desafio-resposta HMAC-SHA256: a senha nunca trafega).

> [!IMPORTANT]
> **Estado dos testes:** o firmware **não foi compilado na Arduino IDE nem testado em uma placa real**; a página foi testada só em modo demonstração (placa simulada). Pode haver erros de compilação (nomes de fontes da LovyanGFX, mudanças de API do NimBLE) e ajustes de hardware. Veja "Estado dos testes".

## Funcionalidades

- Usuário do TikTok (o "@"), fonte dos dados e **intervalo de atualização** (mín. 15 s) escolhidos pela página.
- **Wi-Fi** configurado pela página (busca de redes; a senha vai **cifrada** pelo Bluetooth).
- **Telas iguais ou diferentes**; edição separada, copiar tela 1 → 2.
- Personalização: 14 fontes, tamanho, cor, posição de número/rótulo/usuário/texto livre; fundo sólido ou degradê (vertical, horizontal, diagonal, radial); imagem de fundo; ícones vetoriais (nota, coração, estrela, pessoa) ou **sua própria imagem**; anéis de borda; arco de meta; sombra; rotação; brilho; separador de milhar; abreviação (12,3K / 12,3 mil); animação de contagem.
- **Animações (GIF e vídeo curto)** como fundo, em loop, com o número e os textos por cima: a página converte o arquivo em quadros JPEG 240×240 (até 4 animações; 12 a 20 quadros por segundo). Cada display pode ter a sua animação no modo "diferentes".
- Biblioteca de 4 imagens (conversão para RGB565 no navegador; magenta = transparente).
- **Atualização do firmware pelo ar (OTA) por Bluetooth**, com conferência de SHA-256 antes de ativar.
- Troca de usuário/senha, nome Bluetooth, "manter conectado", reconexão automática, modo demonstração (`?demo`).

## Hardware

Placa `LL-CARDIS-M V1.1` com ESP32-D0WD-V3 (16 MB flash, 8 MB PSRAM) e displays `LL-CARDIS-D V1.1`. Pinos (extraídos do firmware original):

| Sinal | GPIO |
|---|---|
| SCK | 14 |
| MOSI | 15 |
| DC | 26 |
| RST | 2 |
| CS (display 1) | 27 |
| CS (display 2) | configurável (padrão 13) |

## Ligações (telas independentes)

De fábrica **todos os pinos dos dois conectores estão em paralelo**, então os dois displays mostram a mesma imagem. Para telas diferentes: levante/isole o fio **CS** de um dos conectores e ligue-o a um GPIO livre (o pad **P20**, que se supõe ser o GPIO13, ou o P24, supostamente GPIO4). **Confirme com o multímetro**, medindo continuidade do pad até o pino do chip (GPIO13 = pino 20, GPIO4 = pino 24 do QFN48). Depois escolha o pino na aba *Dispositivo* (a placa reinicia). Nunca deixe o GPIO12 em nível alto na inicialização.

## Bibliotecas e Arduino IDE

- Bibliotecas: **LovyanGFX** e **NimBLE-Arduino 2.x** (o resto vem com o pacote ESP32).
- Placa: *ESP32 Dev Module*; Flash Size 16MB; **PSRAM: Enabled**; Upload Speed 230400 (ou 512000).
- **Partition Scheme:** o projeto inclui `tiktok_followers_display/partitions.csv`. Deixado na pasta do `.ino`, a Arduino IDE o usa no lugar do menu: dois aplicativos de 3 MB (OTA) e cerca de 9,9 MB de arquivos (partição `spiffs`, usada como LittleFS) para imagens e animações. Sem o arquivo, escolha no menu `8M with spiffs (3MB APP/1.5MB SPIFFS)` (só 1,5 MB para arquivos: cabem poucos segundos de animação). Não servem esquemas *No OTA* (Huge APP…) nem *FATFS*. A tabela só muda por gravação com cabo.
- Se uma fonte não compilar, comente a linha dela na tabela `FONTS` e ajuste `NUM_FONTS`.

## Instalação

1. Abra `tiktok_followers_display/tiktok_followers_display.ino`.
2. Para gravar na placa original: ligue o pad `DTR` ao GND e o pad `RTS` ao 3V3 da placa, conecte o adaptador USB-serial (TX↔RX cruzados, GND comum), alimente a placa, grave, **remova os fios** e reinicie a alimentação. (**Faça backup da flash original antes**, com `esptool read-flash`.)
3. **Atualizações seguintes (OTA):** *Sketch → Exportar Binário Compilado*, abra a aba *Dispositivo* da página e envie o arquivo `tiktok_followers_display.ino.bin` (não o `merged`, `bootloader` ou `partitions`). Leva alguns minutos; a placa confere o SHA-256, ativa a nova versão e reinicia. Se falhar antes do fim, a versão atual continua. Um programa defeituoso, porém, exige gravação por cabo.
4. Login de fábrica: `admin` / `mudar123`. **Troque na primeira vez.**

## GitHub Pages

Publique a pasta `docs/` (Settings → Pages → Branch `main`, pasta `/docs`). A página exige HTTPS (Web Bluetooth).

## Navegadores

Chrome e Edge (Windows, macOS, Linux, ChromeOS, Android). Firefox e Safari não têm Web Bluetooth; no iPhone, use o app Bluefy.

## O que dá para mudar

Pela página: tudo acima. No código (início do `.ino`): pinos, frequência SPI, `PANEL_INVERT`/`PANEL_RGB_ORDER`, nome BLE, potência, `MIN_INTERVAL_S`, `RESET_AUTH_ON_BOOT` (volta ao login de fábrica).

## Segurança

- Login por desafio-resposta; nonce de uso único (30 s); bloqueio após 5 falhas (15 s dobrando, máx. 5 min); a autorização vale só para a conexão BLE.
- A senha do Wi-Fi e a nova chave de senha viajam cifradas por fluxo derivado da chave do login e do nonce. O Bluetooth em si **não** é pareado/cifrado: quem estiver perto vê o tráfego (mas não a senha). Não é projeto para dados críticos.
- "Manter conectado" guarda no navegador a chave derivada: use só em aparelho seu.
- HTTPS do TikTok é acessado **sem validar o certificado** (`setInsecure`).

## Limitações

- **Fonte dos dados frágil (confirmada na prática):** o TikTok não tem API pública gratuita. A placa lê a página pública do perfil e procura `followerCount`. O TikTok pode bloquear, exigir verificação ou mudar a página, e isso pode ir contra os termos de uso dele. Alternativa: *URL personalizada* para qualquer JSON próprio (use `{u}` para o usuário).
- **Animações:** só JPEG *baseline* (a página já gera assim); sem som; o controle de brilho não afeta o vídeo; a velocidade real depende do conteúdo (quadros grandes = menos quadros por segundo). Perde-se a transparência do GIF. A conversão no navegador usa `ImageDecoder` (GIF/WebP) e `<video>` (MP4/WebM): use Chrome ou Edge no computador.
- O OTA não tem *rollback* automático (e não há assinatura do firmware: quem tem o login pode gravar qualquer programa). O logotipo do TikTok **não** é incluído: envie a sua própria imagem como ícone.
- Texto de fontes só-dígitos (7 segmentos, dígitos grandes) mostra só números.
- Prévia da página é aproximada (as fontes reais da placa são bitmap).

## Solução de problemas

- *Não aparece "TikTok-Display":* reinicie a placa; confira que o Bluetooth está ligado e a página em HTTPS.
- *Imagens "FS não iniciou":* esquema de partição sem `SPIFFS`.
- *Cores trocadas/negativo:* ajuste `PANEL_RGB_ORDER` / `PANEL_INVERT`.
- *Tela em branco ou lixo:* reduza `SPI_FREQ_HZ` para 20000000.
- *Segundo display igual ao primeiro:* o CS ainda está em paralelo.
- *"o TikTok respondeu, mas sem o número" / "bloqueou ou pediu verificação":* na fonte "perfil do TikTok" a placa lê a página "embed" do perfil (`/embed/@usuario`), que é leve e a que funciona na prática. Se ela falhar, o TikTok está barrando a placa (comum: ele reconhece clientes que não são navegadores, ou limita o seu IP). O monitor serial (115200, fios DTR/RTS removidos) mostra, em cada tentativa, o código, os bytes lidos e o início da resposta (`FETCH ...`): cole-o num issue para investigar. Não ajuda diminuir o intervalo: o TikTok limita pedidos por hora. A saída estável é a **URL personalizada**: aponte para um serviço seu (ou de terceiros, respeitando os termos dele) que devolva JSON com o número, por exemplo `{"followerCount":12345}`; informe o nome do campo na página.
- *O Bluetooth cai ou some depois de ligar o Wi-Fi:* o firmware 1.1 reduz a potência do Wi-Fi, liga a economia de energia dele (Wi-Fi e Bluetooth dividem o rádio), aumenta o timeout da conexão BLE para 10 s, faz buscas de rede mais curtas e refaz o anúncio Bluetooth se ele parar. Se ainda acontecer, abra o monitor serial a 115200 (com os fios DTR/RTS **removidos**) e leia a linha "Ultimo reinicio" e as mensagens `BLE:`/`WiFi:`: *brownout* indica fonte fraca; *panic*, erro de programa (mande o texto). Defina `DEBUG_SERIAL 0` para silenciar.
- *Esqueci a senha:* `RESET_AUTH_ON_BOOT 1`, grave, entre com o login de fábrica, troque, volte para 0.

## Para desenvolvedores (protocolo)

Serviço `7a3c0000-5e1d-4b8a-9c2f-6d4e8b1a30f5`; características `…0001` CMD (escrita: `verbo chave=valor&…`, ≤512 B), `…0002` EVT (notificação: JSON entre `\n`), `…0003` IMG (escrita: offset LE32 + dados), `…0004` OTA (idem, para o firmware), `…0005` VID (idem, para animações).

- Login: `nonce` → `{salt,nonce}`; `K = KDF(salt,user,pass)` (SHA256 de `salt:user:pass` + 1999× `SHA256(h‖salt)`); `auth u=&r=HMAC(K,"auth|"+nonce)`.
- Comandos após login: `all`, `cfg`, `disp d=`, `resetd`, `wifi` (cifrado), `wifi_clear`, `scan`, `fetch`, `passwd`, `name`, `img`, `img_abort`, `imgdel`, `ota`, `ota_abort`, `vid`, `vid_abort`, `viddel`, `reboot`, `logout`, `status`.
- OTA: `nonce`, depois `ota s=<bytes>&h=<sha256>&r=HMAC(K,"ota|"+nonce+"|"+s+"|"+h)`; a placa responde `ready` (tamanho do pedaço, janela de 16 KB); a página envia pedaços na característica OTA e espera os `ack` a cada 16 KB; fim: `done` ou `err`.
- Animações: `vid s=<espaço>&n=<bytes>&f=<quadros>&r=<fps>` → `ready`; pedaços na característica VID com `ack` a cada 16 KB; fim `done`/`err`. Arquivo `.tkv`: `TKV1`, quadros (u16 LE), fps (u8), 0; depois, por quadro, tamanho (u32 LE) + JPEG baseline 240×240.
- Textos são enviados em hexadecimal; cores como `rrggbb`.

## Estrutura

```
tiktok_followers_display/tiktok_followers_display.ino   firmware (arquivo único)
docs/index.html, docs/sw.js                              página de controle
tiktok_followers_display/partitions.csv                   tabela de partições (OTA + ~9,9 MB de arquivos)
README.md, LICENSE
```

## Estado dos testes

| Item | Resultado |
|---|---|
| Leitor de `followerCount` e formatação de números (compilados no PC) | OK |
| Derivação de chave/HMAC: JavaScript × código C++ do firmware | resultados idênticos |
| Página em Chrome (modo demonstração): login, Wi-Fi cifrado, troca de senha, envio de imagem, telas diferentes | OK |
| OTA na página (arquivo inválido recusado, envio em pedaços com confirmações, SHA-256 conferido pela placa simulada) | OK |
| Animações: conversão de GIF e WebM no Chrome, envio em pedaços, arquivo `.tkv` lido pela lógica do player do firmware (compilada no PC): 15 fps, loop, quadros JPEG baseline | OK |
| **Player e envio de animações no firmware**: código escrito, não compilado | **não testado** |
| **OTA no firmware (`Update`, buffer circular, SHA-256)**: código escrito, não compilado | **não testado** |
| **Compilação do `.ino` na Arduino IDE** | **não testada** |
| **Funcionamento na placa (displays, BLE, Wi-Fi, TikTok)** | **não testado** |

## Autoria

Igor Isaias Banlian, com a ajuda do Claude Sonnet 5.5 (Anthropic). Copyright (C) 2026 Igor Isaias Banlian.

## Licença

**GNU General Public License v3.0 only** (`GPL-3.0-only`). Você pode usar, estudar, modificar e redistribuir, desde que mantenha a mesma licença, os avisos de copyright e o código-fonte disponível. Sem garantia. Adicione o texto oficial como `LICENSE`, baixado de <https://www.gnu.org/licenses/gpl-3.0.txt>.

## Créditos

[LovyanGFX](https://github.com/lovyan03/LovyanGFX), [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino), núcleo Arduino-ESP32 (Espressif).


## Partida rápida

- **Último número salvo:** a cada leitura bem-sucedida a placa guarda o número (por perfil; só grava quando ele muda, para poupar a flash). Ao ligar, o display já mostra esse valor, sem passar por "---", e a página indica "último valor salvo; atualizando…" até chegar o número novo.
- **Wi-Fi mais rápido:** a placa lembra o roteador e o canal da última conexão e tenta direto neles (pulando a busca de redes). Se não funcionar em 8 s (trocou o roteador ou o canal), ela volta ao modo normal sozinha.
- O Wi-Fi começa a conectar logo após desenhar o display, enquanto o Bluetooth ainda está subindo.
