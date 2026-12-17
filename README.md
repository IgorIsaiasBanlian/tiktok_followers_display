# Contador de Seguidores do TikTok em displays redondos (ESP32 + GC9A01)

Mostra o número de seguidores de um perfil do TikTok em **dois displays redondos GC9A01 (240×240)** da placa *Devil's Eye V6.0* (`LL-CARDIS-M V1.1`, ESP32-D0WD-V3). Toda a configuração é feita por **Bluetooth LE**, a partir de uma **página web hospedada no GitHub Pages**, protegida por **login e senha** (desafio-resposta HMAC-SHA256: a senha nunca trafega).

> [!IMPORTANT]
> **Estado dos testes:** o firmware **não foi compilado na Arduino IDE nem testado em uma placa real**; a página foi testada só em modo demonstração (placa simulada). Pode haver erros de compilação (nomes de fontes da LovyanGFX, mudanças de API do NimBLE) e ajustes de hardware. Veja "Estado dos testes".

## Funcionalidades

- Usuário do TikTok (o "@"), fonte dos dados e **intervalo de atualização** (mín. 15 s) escolhidos pela página.
- **Wi-Fi** configurado pela página (busca de redes; a senha vai **cifrada** pelo Bluetooth).
- **Telas iguais ou diferentes**; edição separada, copiar tela 1 → 2.
- Personalização: 14 fontes, tamanho, cor, posição de número/rótulo/usuário/texto livre; fundo sólido ou degradê (vertical, horizontal, diagonal, radial); imagem de fundo; ícones vetoriais (nota, coração, estrela, pessoa) ou **sua própria imagem**; anéis de borda; arco de meta; sombra; rotação; brilho; separador de milhar; abreviação (12,3K / 12,3 mil); animação de contagem.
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
- **Partition Scheme: `8M with spiffs (3MB APP/1.5MB SPIFFS)`**: dois espaços de aplicativo (necessário para o OTA) e a partição `spiffs` (as imagens usam LittleFS nela). Não servem esquemas *No OTA* (Huge APP, Large APP…) nem *FATFS*.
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

- **Fonte dos dados frágil:** o TikTok não tem API pública gratuita. A placa lê a página pública do perfil e procura `followerCount`. O TikTok pode bloquear, exigir verificação ou mudar a página, e isso pode ir contra os termos de uso dele. Alternativa: *URL personalizada* para qualquer JSON próprio (use `{u}` para o usuário).
- O OTA não tem *rollback* automático (e não há assinatura do firmware: quem tem o login pode gravar qualquer programa). O logotipo do TikTok **não** é incluído: envie a sua própria imagem como ícone.
- Texto de fontes só-dígitos (7 segmentos, dígitos grandes) mostra só números.
- Prévia da página é aproximada (as fontes reais da placa são bitmap).

## Solução de problemas

- *Não aparece "TikTok-Display":* reinicie a placa; confira que o Bluetooth está ligado e a página em HTTPS.
- *Imagens "FS não iniciou":* esquema de partição sem `SPIFFS`.
- *Cores trocadas/negativo:* ajuste `PANEL_RGB_ORDER` / `PANEL_INVERT`.
- *Tela em branco ou lixo:* reduza `SPI_FREQ_HZ` para 20000000.
- *Segundo display igual ao primeiro:* o CS ainda está em paralelo.
- *"número não encontrado":* o TikTok mudou/bloqueou a página; use a URL personalizada.
- *Esqueci a senha:* `RESET_AUTH_ON_BOOT 1`, grave, entre com o login de fábrica, troque, volte para 0.

## Para desenvolvedores (protocolo)

Serviço `7a3c0000-5e1d-4b8a-9c2f-6d4e8b1a30f5`; características `…0001` CMD (escrita: `verbo chave=valor&…`, ≤512 B), `…0002` EVT (notificação: JSON entre `\n`), `…0003` IMG (escrita: offset LE32 + dados), `…0004` OTA (idem, para o firmware).

- Login: `nonce` → `{salt,nonce}`; `K = KDF(salt,user,pass)` (SHA256 de `salt:user:pass` + 1999× `SHA256(h‖salt)`); `auth u=&r=HMAC(K,"auth|"+nonce)`.
- Comandos após login: `all`, `cfg`, `disp d=`, `resetd`, `wifi` (cifrado), `wifi_clear`, `scan`, `fetch`, `passwd`, `name`, `img`, `img_abort`, `imgdel`, `ota`, `ota_abort`, `reboot`, `logout`, `status`.
- OTA: `nonce`, depois `ota s=<bytes>&h=<sha256>&r=HMAC(K,"ota|"+nonce+"|"+s+"|"+h)`; a placa responde `ready` (tamanho do pedaço, janela de 16 KB); a página envia pedaços na característica OTA e espera os `ack` a cada 16 KB; fim: `done` ou `err`.
- Textos são enviados em hexadecimal; cores como `rrggbb`.

## Estrutura

```
tiktok_followers_display/tiktok_followers_display.ino   firmware (arquivo único)
docs/index.html, docs/sw.js                              página de controle
README.md, LICENSE
```

## Estado dos testes

| Item | Resultado |
|---|---|
| Leitor de `followerCount` e formatação de números (compilados no PC) | OK |
| Derivação de chave/HMAC: JavaScript × código C++ do firmware | resultados idênticos |
| Página em Chrome (modo demonstração): login, Wi-Fi cifrado, troca de senha, envio de imagem, telas diferentes | OK |
| OTA na página (arquivo inválido recusado, envio em pedaços com confirmações, SHA-256 conferido pela placa simulada) | OK |
| **OTA no firmware (`Update`, buffer circular, SHA-256)**: código escrito, não compilado | **não testado** |
| **Compilação do `.ino` na Arduino IDE** | **não testada** |
| **Funcionamento na placa (displays, BLE, Wi-Fi, TikTok)** | **não testado** |

## Autoria

Igor Isaias Banlian, com a ajuda do Claude Sonnet 5.5 (Anthropic). Copyright (C) 2026 Igor Isaias Banlian.

## Licença

**GNU General Public License v3.0 only** (`GPL-3.0-only`). Você pode usar, estudar, modificar e redistribuir, desde que mantenha a mesma licença, os avisos de copyright e o código-fonte disponível. Sem garantia. Adicione o texto oficial como `LICENSE`, baixado de <https://www.gnu.org/licenses/gpl-3.0.txt>.

## Créditos

[LovyanGFX](https://github.com/lovyan03/LovyanGFX), [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino), núcleo Arduino-ESP32 (Espressif).
