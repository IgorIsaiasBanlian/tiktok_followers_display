/*
  TikTok Followers Display - versão para placas com ESP32-C3: LILYGO T8-C3 e ESP32-C3 Super Mini
  Contador de seguidores do TikTok em dois displays redondos GC9A01 (240x240), controlado por Bluetooth LE a partir da mesma
  página Web (Web Bluetooth) da versão original, hospedada, por exemplo, no GitHub Pages.
  O ESP32-C3 usa o Wi-Fi só para buscar o número de seguidores; toda a configuração é feita por Bluetooth.

  O que o programa faz (versão 2.3.0): tudo o que a versão da placa original faz
    - mostra seguidores (lidos do TikTok), Diamantes (digitados na página) ou os dois alternando, em cada display;
    - personalização completa de cada tela (fontes, cores, fundo, imagens, animações GIF/vídeo, ícones, anéis, meta);
    - fita de LEDs endereçável (WS2812B, WS2811, NeoPixel) com efeitos e comemoração quando os números sobem;
    - botão BOOT da placa (e um segundo botão opcional) e o LED da placa, com função escolhida na página;
    - login e senha por desafio-resposta, Wi-Fi configurado pela página e atualização do firmware pelo ar (OTA), que
      volta sozinha para a versão anterior se a nova não funcionar;
    - diagnóstico na página: motivo de cada reinício, memória e o registro do último travamento.

  O que muda por dentro. O ESP32-C3 tem um núcleo só, 400 KB de RAM, nenhuma PSRAM, 4 MB de flash e um único SPI livre:
    - as telas são montadas em faixas de 16 linhas e enviadas por DMA, e só o que mudou é redesenhado;
    - imagens e animações são lidas direto da flash, mapeada na memória, e um decodificador JPEG próprio monta cada quadro em faixas;
    - com as telas iguais, uma única transmissão alimenta os dois displays ao mesmo tempo;
    - o sinal da fita de LEDs sai pelo I2S com DMA, porque o SPI é das telas;
    - se faltar memória para a conexão segura com o TikTok e nenhum celular estiver conectado, o Bluetooth é desligado por alguns
      segundos, só durante a leitura.

  Autoria: Igor Isaias Banlian, com a ajuda do Claude Sonnet 5.5 e do Claude Opus 5.6 (Anthropic).

  Copyright (C) 2026 Igor Isaias Banlian
  SPDX-License-Identifier: GPL-3.0-only

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, version 3 of the License.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <https://www.gnu.org/licenses/>.

  Hardware alvo: LILYGO T8-C3 ou ESP32-C3 Super Mini (as duas com 4 MB de flash e sem PSRAM), com dois displays redondos
  "LL-CARDIS-D V1.1" (GC9A01, 240x240). As letras são as impressas na plaquinha do display. CUIDADO: o fio VERMELHO é o GND:

                            fio         T8-C3     Super Mini
      3   (alimentação)     cinza       3V3       3.3
      G   (terra)           VERMELHO    GND       G
      R   (reset)           branco      IO4       4
      D   (dados, SDA/MOSI) azul        IO7       7
      C   (clock, SCL/SCK)  laranja     IO6       6
      DC  (comando ou dado) preto       IO2       2
      CS  do display 1      amarelo     IO10      10
      CS  do display 2      amarelo     IO8       3
      Fita de LEDs (dados)              IO1       1
      Botão S1 (é o BOOT da placa)      IO9       9
      Botão S2 (opcional, até o GND)    IO5       5
      LED de aviso (o da placa)         IO3       8

  Todos os fios, menos os dois CS, são comuns aos dois displays.
  No T8-C3, não use um cartão de memória no leitor da placa: ele divide os pinos IO4, IO6 e IO7 com as telas.

  Pacote da placa (Gerenciador de Placas): "esp32" da Espressif, versão 4.0.0 (a usada no desenvolvimento).
  Bibliotecas necessárias (Gerenciador de Bibliotecas):
    - "LovyanGFX"        (lovyan03)
    - "NimBLE-Arduino"   (h2zero), versão 2.6.0 ou mais nova (a primeira que compila com o pacote 4.x)
  (WiFi, HTTPClient, WiFiClientSecure e Preferences já vêm com o suporte ao ESP32.)

  Configuração da placa na Arduino IDE:
    Placa: "ESP32C3 Dev Module" para o T8-C3 ou "MakerGO ESP32 C3 SuperMini" para a Super Mini. É essa escolha que define os pinos.
    USB CDC On Boot: "Enabled"     (as mensagens de diagnóstico saem pela própria USB)
    Flash Size: "4MB (32Mb)"       (só aparece no T8-C3)
    Partition Scheme: "Custom"     (usa o "partitions.csv" que acompanha este .ino e precisa estar na MESMA pasta: dois espaços de
                      aplicativo, para a atualização pelo ar, e o resto para imagens e animações).
                      Sem esse arquivo, use "Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)".
                      A tabela de partições só muda na gravação por cabo.

  Gravação: pelo próprio cabo USB-C. No T8-C3, se a porta não aparecer, vire o conector USB-C: um dos lados liga a USB do chip e o outro
  liga a serial. Se ainda assim não gravar, segure BOOT, aperte e solte RST e solte BOOT.

  Atualização do firmware pelo ar (OTA, por Bluetooth): na Arduino IDE use "Sketch > Exportar Binário Compilado" e, na página (aba
  Dispositivo), envie o arquivo  tiktok_followers_c3.ino.bin  (NÃO o "merged", nem o "bootloader", nem o "partitions"). A placa
  recusa o programa feito para outra placa. Não a desligue nos 30 s seguintes ao reinício: é o tempo que a versão nova tem para provar
  que funciona.

  Como usar:
    1) Grave o código.
    2) Abra a página do projeto (pasta "docs", publicada no GitHub Pages) no Chrome ou no Edge (no iPhone, use o
       app Bluefy), toque em "Conectar por Bluetooth" e escolha "TikTok-Display".
    3) Login de fábrica: usuário "admin" / senha "mudar123" (troque na própria página, aba "Dispositivo").
       Esqueceu a senha? Segure o botão BOOT por 10 segundos, com a placa já ligada: ela volta ao login de fábrica.

  SOBRE A FONTE DOS DADOS: o TikTok não oferece uma API gratuita e aberta para o número de seguidores. Por
  padrão o programa lê a página "embed" do perfil (tiktok.com/embed/@usuario), que traz o número embutido.
  Isso depende do TikTok servir essa página ao ESP32 e pode parar de funcionar a qualquer momento. Por isso
  existe também a fonte "URL personalizada" (qualquer endereço que devolva um JSON com o número) e o modo
  manual. Já o total de Diamantes NÃO é público: ele é digitado na aba "Diamantes" da página.
*/

#include <sdkconfig.h>
#if !defined(CONFIG_IDF_TARGET_ESP32C3)
#error "Este programa é para placas com ESP32-C3. Na Arduino IDE, escolha ESP32C3 Dev Module (T8-C3) ou MakerGO ESP32 C3 SuperMini. Para a placa original, use a pasta tiktok_followers_display."
#endif
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <esp_random.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#include <esp_app_desc.h>
#include <esp_app_format.h>
#include <esp_ota_ops.h>            // grava, confirma e desfaz uma atualização pelo ar
#include <esp_partition.h>          // imagens e animações, lidas direto da flash
#include <esp_task_wdt.h>
#include <driver/i2s_std.h>         // saída da fita de LEDs por I2S + DMA
#include <soc/soc.h>
#include <soc/rtc_cntl_reg.h>
#include <mbedtls/md.h>
#if __has_include(<esp_core_dump.h>)
#include <esp_core_dump.h>          // lê o registro do último travamento, que o ESP32 grava sozinho na flash
#define HAS_COREDUMP 1
#else
#define HAS_COREDUMP 0
#endif
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <stddef.h>
#include <math.h>
#include <functional>

// A Arduino IDE cria sozinha os protótipos das funções e os coloca ANTES das definições dos "struct" abaixo.
// Estas declarações antecipadas evitam o erro "'BleClient' was not declared in this scope" (e parecidos).
struct TxtCfg;
struct DispCfg;
struct BleClient;
struct BleEvent;
struct VidPlay;
struct LedCfg;
struct LedFxParams;
struct BaseL;
struct BarL;
struct IconL;
struct TextL;
struct RingL;
struct Scene;
struct Mask;
struct Btn;
class LGFX_Disp;
// O pacote ESP32 confirma toda atualização pelo ar assim que ela liga. Devolver true aqui adia isso: o loop() só confirma
// depois de OTA_CONFIRM_MS funcionando. Se a versão nova travar antes, o ESP32 volta sozinho para a anterior.
extern "C" bool verifyRollbackLater();
extern "C" bool verifyRollbackLater() { return true; }

// ====================== CONFIGURAÇÕES ======================
#define CPU_MHZ           160         // 160 ou 80. Com 80 MHz a placa consome menos, mas as animações ficam mais lentas
#define BROWNOUT_DETECTOR 1           // 0 = DESLIGA o detector de queda de tensão (SÓ PARA TESTE: se as reinicializações pararem, a causa é a alimentação)
#define LOOP_STACK_BYTES  8192        // pilha da tarefa principal
#define NET_STACK_BYTES   9216        // pilha da tarefa de rede (a conexão segura com o TikTok usa ~6 KB)
#define LED_STACK_BYTES   3584        // pilha da tarefa da fita
#define CRASH_INFO        1           // 1 = mostra na página onde o programa travou da última vez (0 = desliga, se der erro ao compilar)
#define DEBUG_SERIAL      1           // 1 = escreve diagnósticos na serial (USB, com "USB CDC On Boot" ligado). Ajuda a achar quedas e reinícios
#if DEBUG_SERIAL
#define DLOG(...) Serial.printf(__VA_ARGS__)
#else
#define DLOG(...) ((void)0)
#endif
#define FW_VERSION        "2.3.0"
#define PROTOCOL_VERSION  1

// ----- Placa -----
// 0 = pela opção escolhida em Ferramentas > Placa; 1 = LILYGO T8-C3; 2 = ESP32-C3 Super Mini
#define PLACA             0
// ----- Ligação dos displays -----
// 0 = a deste projeto (a tabela do começo do arquivo)
// 1 = a do projeto Muse na ESP32-C3 Super Mini, para testar este projeto nela sem trocar nenhum fio. Mudam três pinos: R no 3, DC no 1 e CS do display 2
//     no 0. Por isso a fita passa para o 20, e o botão S2 não existe: os pinos 2, 4 e 5 ficam sem uso, porque lá eles são do microfone.
#define LIGACAO           0
#if LIGACAO == 1 && PLACA == 1
#error "LIGACAO 1 (projeto Muse) é só para a ESP32-C3 Super Mini. Para o T8-C3, use LIGACAO 0."
#endif
#if PLACA == 2 || LIGACAO == 1 || (PLACA == 0 && (defined(ARDUINO_MAKERGO_C3_SUPERMINI) || defined(ARDUINO_NOLOGO_ESP32C3_SUPER_MINI)))
#define SUPER_MINI        1
#else
#define SUPER_MINI        0
#endif

// ----- Pinos comuns às duas placas -----
#define PIN_SCK       6        // "C" na plaquinha do display. IO6 e IO7 são os pinos diretos do SPI do ESP32-C3
#define PIN_MOSI      7        // "D"
#define PIN_CS_A     10        // "CS" do display 1
#define PIN_S1        9        // botão S1: é o botão BOOT da placa
#define BTN_ACTIVE   LOW       // nível lido com o botão apertado (os botões ligam o pino ao GND)

// ----- Pinos de cada ligação -----
#if LIGACAO == 1
#define PIN_RST       3        // "R"
#define PIN_DC        1        // "DC"
#define PIN_CS_B      0        // "CS" do display 2
#define PIN_STRIP    20        // dados da fita de LEDs
#define PIN_S2       -1        // sem botão S2
#define LIG_NAME     ", ligacao do Muse"
#define LIG_JSON     "\"lig\":1,"
#else
#define PIN_RST       4        // "R"
#define PIN_DC        2        // "DC"
#if SUPER_MINI
#define PIN_CS_B      3        // "CS" do display 2
#else
#define PIN_CS_B      8        // "CS" do display 2 (o resistor da placa mantém o display 2 quieto enquanto ela liga)
#endif
#define PIN_STRIP     1        // dados da fita de LEDs
#define PIN_S2        5        // botão S2 (opcional): ligue um botão entre o IO5 e o GND
#define LIG_NAME     ""
#define LIG_JSON     ""
#endif

// ----- O que muda de placa para placa -----
#if SUPER_MINI
#define BOARD_ID     "smini"   // a página usa isto para mostrar os nomes dos pinos e as dicas da placa
#define BOARD_NAME   "ESP32-C3 Super Mini" LIG_NAME
#define PIN_LED1      8        // LED azul da placa
#define LED1_ON      LOW       // ele acende em nível baixo
#define WIFI_TX_POWER WIFI_POWER_8_5dBm     // a antena de muitas Super Mini não aguenta a potência normal: com mais que isto, há relatos de várias que não conectam
#else
#define BOARD_ID     "t8c3"
#define BOARD_NAME   "LILYGO T8-C3"
#define PIN_LED1      3        // LED verde da placa
#define LED1_ON      HIGH
#define WIFI_TX_POWER WIFI_POWER_11dBm      // potência do Wi-Fi: menos picos de corrente e menos briga com o Bluetooth (WIFI_POWER_19_5dBm = máximo)
#endif
// Pinos que a página oferece para o CS do display 2 e para a fita. Ficam de fora DE PROPÓSITO: IO9 (botão BOOT), IO18 e IO19 (USB), IO21 (escreve
// mensagens enquanto a placa liga, o que acenderia a fita ao acaso) e, no T8-C3, o IO0 (medição da bateria, com um capacitor que estraga o sinal).
#if LIGACAO == 1
static const int8_t FREE_PINS[] = {PIN_CS_B, PIN_STRIP, PIN_LED1};
#elif SUPER_MINI
static const int8_t FREE_PINS[] = {PIN_CS_B, PIN_STRIP, PIN_S2, PIN_LED1, 0, 20};
#else
static const int8_t FREE_PINS[] = {PIN_CS_B, PIN_STRIP, PIN_S2, PIN_LED1, 20};
#endif
#ifndef DEFAULT_CS_B
#define DEFAULT_CS_B PIN_CS_B  // display 2 (padrão da 1ª vez; depois vale o que for escolhido na página). -1 = em paralelo com o 1
#endif
#define SPI_FREQ_HZ  30000000  // com fios curtos, 40000000 costuma funcionar; se a imagem falhar, tente 20000000
#define PANEL_INVERT     true  // o GC9A01 normalmente precisa de inversão de cores
#define PANEL_RGB_ORDER  false // se vermelho e azul aparecerem trocados, mude para true

// ----- Fita de LEDs -----
#define LED_USE_I2S       1    // 1 = sinal por I2S com DMA (recomendado); 0 = RMT

// ----- Bluetooth -----
#ifndef BLE_NAME
#define BLE_NAME "TikTok-Display"       // nome de fábrica (a página permite trocar; 1 a 20 bytes)
#endif
#define BLE_TX_DBM            9         // em dBm: de -24 a 21, de 3 em 3
#define BLE_CONN_MIN_INTERVAL 12        // em unidades de 1,25 ms (12 = 15 ms)
#define BLE_CONN_MAX_INTERVAL 24
#define BLE_MAX_CLIENTS       3         // 1 a 3
#define BLE_SUP_TIMEOUT       1000      // timeout de supervisão da conexão, em 10 ms (1000 = 10 s): aguenta as pausas do Wi-Fi e da gravação na flash
#define BLE_AUTH_TIMEOUT_MS   120000UL  // quem conecta e não faz login é desconectado depois disto

// ----- Login (desafio-resposta, a senha nunca trafega) -----
#define AUTH_DEFAULT_USER  "admin"      // login de FÁBRICA (a página permite trocar)
#define AUTH_DEFAULT_PASS  "mudar123"
#define RESET_AUTH_ON_BOOT 0            // 1 = volta ao login de fábrica no próximo boot

// ----- Dados -----
#define MIN_INTERVAL_S      15          // menor intervalo de atualização aceito (segundos). Não abuse: o TikTok pode bloquear
#define DEFAULT_INTERVAL_S  300
#define NUM_SLOTS           4           // imagens guardadas na flash (cada uma de até 240x240)
#define NUM_VIDS            4           // animações (GIF/vídeo) guardadas na flash
#define VID_MAX_FPS         30          // maior fps aceito. O C3 chega a uns 20 (metade, com uma animação diferente em cada display) e pula os que não der tempo de mostrar
#define HTTP_TIMEOUT_MS     12000
#define TLS_TIMEOUT_S       20          // o padrão da biblioteca é 120 s: uma conexão ruim deixava a placa 2 minutos parada
#define OTA_CONFIRM_MS      30000UL     // a versão nova precisa funcionar este tempo para ser confirmada
#define WDT_TIMEOUT_MS      20000       // se o programa principal parar por este tempo, o ESP32 reinicia e registra onde travou
#define MAX_PAGE_BYTES      3500000UL   // desiste de procurar o número depois deste tamanho de resposta
// Navegador "de verdade": o TikTok costuma recusar clientes sem User-Agent de navegador.
#define HTTP_USER_AGENT "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/124.0.0.0 Safari/537.36"
// ===========================================================

// ---------------------------- Utilidades ----------------------------
static const char HEXD[] = "0123456789abcdef";
static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
static void toHex(const uint8_t* in, size_t n, char* out) {
  for (size_t i = 0; i < n; i++) { out[i * 2] = HEXD[in[i] >> 4]; out[i * 2 + 1] = HEXD[in[i] & 15]; }
  out[n * 2] = 0;
}
static bool fromHex(const char* in, uint8_t* out, size_t n) {
  if (strlen(in) != n * 2) return false;
  for (size_t i = 0; i < n; i++) {
    int a = hexVal(in[i * 2]), b = hexVal(in[i * 2 + 1]);
    if (a < 0 || b < 0) return false;
    out[i] = (uint8_t)((a << 4) | b);
  }
  return true;
}
static String textToHex(const char* s) {
  String o;
  size_t n = strlen(s);
  o.reserve(n * 2);
  for (size_t i = 0; i < n; i++) { uint8_t b = (uint8_t)s[i]; o += HEXD[b >> 4]; o += HEXD[b & 15]; }
  return o;
}
// Texto em hexadecimal -> buffer com terminador. Devolve false se for inválido ou não couber.
static bool hexToText(const String& hex, char* out, size_t cap) {
  size_t n = hex.length();
  if ((n & 1) || n / 2 >= cap) return false;
  for (size_t i = 0; i < n / 2; i++) {
    int a = hexVal(hex[i * 2]), b = hexVal(hex[i * 2 + 1]);
    if (a < 0 || b < 0) return false;
    out[i] = (char)((a << 4) | b);
    if (out[i] == 0) return false;
  }
  out[n / 2] = 0;
  return true;
}
// As fontes dos displays só têm os caracteres ASCII: letras acentuadas simplesmente sumiam. Troca cada uma pela letra sem acento.
// ===== FOLD_BEGIN =====
static void asciiFold(const char* in, char* out, size_t cap) {
  static const char L1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";   // U+00C0 a U+00FF
  size_t o = 0;
  const uint8_t* p = (const uint8_t*)in;
  while (*p && o + 1 < cap) {
    uint8_t c = *p;
    if (c < 0x80) { out[o++] = (char)c; p++; continue; }
    if (c == 0xC3 && p[1] >= 0x80 && p[1] <= 0xBF) { out[o++] = L1[p[1] - 0x80]; p += 2; continue; }
    if (c == 0xC2 && (p[1] == 0xAA || p[1] == 0xBA)) { out[o++] = p[1] == 0xAA ? 'a' : 'o'; p += 2; continue; }   // ª e º
    if (c == 0xE2 && p[1] == 0x80 && p[2]) {                       // travessões e aspas curvas
      uint8_t d = p[2];
      if (d == 0x93 || d == 0x94) out[o++] = '-';
      else if (d == 0x98 || d == 0x99) out[o++] = '\'';
      else if (d == 0x9C || d == 0x9D) out[o++] = '"';
      p += 3; continue;
    }
    p++;                                                            // o resto (emoji etc.) não existe nas fontes: pula o caractere todo
    while ((*p & 0xC0) == 0x80) p++;
  }
  out[o] = 0;
}
// ===== FOLD_END =====
// true se o texto é um inteiro de até 10 dígitos, com "-" opcional na frente
static long long toLL(const String& s) { return strtoll(s.c_str(), nullptr, 10); }
static bool intText(const String& t) {
  int n = (int)t.length(), i = 0;
  if (n > 0 && t[0] == '-') i = 1;
  if (n - i < 1 || n - i > 10) return false;
  for (; i < n; i++) if (t[i] < '0' || t[i] > '9') return false;
  return true;
}
static String argGet(const String& args, const char* key) {
  int start = 0;
  size_t kl = strlen(key);
  while (start < (int)args.length()) {
    int amp = args.indexOf('&', start);
    if (amp < 0) amp = args.length();
    if (amp - start > (int)kl && args.startsWith(key, start) && args[start + kl] == '=') return args.substring(start + kl + 1, amp);
    start = amp + 1;
  }
  return String();
}
SET_LOOP_TASK_STACK_SIZE(LOOP_STACK_BYTES);

// ---------------------------- Configuração geral (salva na flash) ----------------------------
#define CFG_VER 1
struct Cfg {
  uint8_t  ver;
  uint8_t  src;        // 0 = página pública do TikTok, 1 = URL personalizada, 2 = valor manual (teste)
  uint8_t  mode;       // 0 = os dois displays iguais, 1 = cada um com a sua configuração
  int8_t   cs2;        // GPIO do CS do display 2 (-1 = em paralelo com o display 1)
  uint8_t  bri;        // brilho em software, 10-100 %
  uint8_t  num;        // 0 sem separador, 1 "12.345", 2 "12,345", 3 "12 345"
  uint8_t  cmp;        // 0 completo, 1 "12.3K", 2 "12,3 mil"
  uint8_t  anim;       // 1 = contagem animada quando o número muda
  uint8_t  wen;        // 1 = Wi-Fi ligado
  uint32_t iv;         // intervalo entre atualizações, em segundos
  uint32_t man;        // valor manual
  char     user[25];   // "@" do perfil, sem o "@"
  char     url[121];   // modelo de URL, com {u} no lugar do usuário
  char     key[25];    // chave do JSON que contém o número
} cfg;

static bool isFreePin(int p) {
  for (size_t i = 0; i < sizeof(FREE_PINS); i++) if (FREE_PINS[i] == p) return true;
  return false;
}
static bool cs2Allowed(int p) { return p == -1 || isFreePin(p); }
static void cfgDefaults() {
  memset(&cfg, 0, sizeof cfg);
  cfg.ver = CFG_VER; cfg.src = 0; cfg.mode = 0; cfg.cs2 = DEFAULT_CS_B; cfg.bri = 100;
  cfg.num = 1; cfg.cmp = 0; cfg.anim = 1; cfg.wen = 1; cfg.iv = DEFAULT_INTERVAL_S; cfg.man = 12345;
  strcpy(cfg.key, "followerCount");
  strcpy(cfg.url, "https://example.com/api/{u}");
}
static Preferences prefs;
static bool ligChanged = false;                          // a ligação dos displays (LIGACAO) mudou desde a última gravação
static void cfgLoad() {
  cfgDefaults();
  prefs.begin("tkcfg", false);
  Cfg t;
  if (prefs.getBytesLength("g") == sizeof(Cfg) && prefs.getBytes("g", &t, sizeof t) == sizeof t && t.ver == CFG_VER) {
    cfg = t;
    cfg.user[24] = 0; cfg.url[120] = 0; cfg.key[24] = 0;
    if (!cs2Allowed(cfg.cs2)) cfg.cs2 = -1;
    if (cfg.iv < MIN_INTERVAL_S || cfg.iv > 86400) cfg.iv = DEFAULT_INTERVAL_S;
    if (cfg.bri < 10 || cfg.bri > 100) cfg.bri = 100;
  }
  // Os pinos escolhidos na página valem para uma ligação só. Se ela mudou, o CS do display 2 e a fita (em ledLoad) voltam ao padrão da ligação nova.
  if (prefs.getUChar("lig", 0) != LIGACAO) {
    ligChanged = true;
    cfg.cs2 = DEFAULT_CS_B;
    prefs.putBytes("g", &cfg, sizeof cfg);
    prefs.putUChar("lig", LIGACAO);
  }
  prefs.end();
}
static void cfgSave() {
  prefs.begin("tkcfg", false);
  prefs.putBytes("g", &cfg, sizeof cfg);
  prefs.end();
}

// ---------------------------- Configuração de cada display ----------------------------
// A tabela FIELDS (mais abaixo) liga cada chave curta usada na página a um campo desta estrutura.
struct TxtCfg { uint8_t en, f, s, m; uint32_t c; int16_t x, y; char t[25]; };
#define DISP_VER 2
struct DispCfg {
  uint8_t  ver;
  uint8_t  bgm, bgi, rot, sh, vid;      // fundo, imagem de fundo, rotação, sombra do texto, animação de fundo
  uint8_t  rg, rgw, rg2, ar, arw;       // anel, espessura, anel fino, barra de meta, espessura
  uint8_t  ic, ics, icz;                // ícone: tipo, imagem, tamanho
  int16_t  icx, icy;
  uint32_t c1, c2, rgc, rg2c, arg, arc, art, icc, shc;
  TxtCfg   n, l, u, t;                  // número, rótulo, usuário, texto livre
} dcfg[2];

// Fontes (a ordem precisa bater com a lista da página). Se o compilador reclamar de alguma, apague a linha
// e ajuste NUM_FONTS (e a lista da página).
#define NUM_FONTS 14
static const lgfx::IFont* FONTS[NUM_FONTS] = {
  &lgfx::fonts::Font7,               // 0  7 segmentos (só dígitos)
  &lgfx::fonts::Font8,               // 1  dígitos grandes (só dígitos)
  &lgfx::fonts::FreeSansBold24pt7b,  // 2
  &lgfx::fonts::FreeSans24pt7b,      // 3
  &lgfx::fonts::FreeSerifBold24pt7b, // 4
  &lgfx::fonts::FreeMonoBold24pt7b,  // 5
  &lgfx::fonts::DejaVu24,            // 6
  &lgfx::fonts::DejaVu40,            // 7
  &lgfx::fonts::Orbitron_Light_32,   // 8
  &lgfx::fonts::Roboto_Thin_24,      // 9
  &lgfx::fonts::Satisfy_24,          // 10
  &lgfx::fonts::Yellowtail_32,       // 11
  &lgfx::fonts::Font4,               // 12
  &lgfx::fonts::Font2,               // 13
};
#define NUMERIC_FONT(i) ((i) <= 1)

enum FT : uint8_t { F_U8, F_I16, F_U32, F_RGB, F_STR };
struct Field { const char* key; FT type; uint16_t off; int32_t mn, mx; uint8_t len; };
#define OFF(m) ((uint16_t)offsetof(DispCfg, m))
#define TXT_FIELDS(P, m) \
  {P "e", F_U8,  OFF(m.en), 0, 1, 0},               {P "f", F_U8,  OFF(m.f), 0, NUM_FONTS - 1, 0}, \
  {P "s", F_U8,  OFF(m.s),  3, 60, 0},              {P "c", F_RGB, OFF(m.c), 0, 0, 0}, \
  {P "x", F_I16, OFF(m.x),  -120, 120, 0},          {P "y", F_I16, OFF(m.y), -120, 120, 0}
static const Field FIELDS[] = {
  {"bgm", F_U8, OFF(bgm), 0, 4, 0},  {"bgi", F_U8, OFF(bgi), 0, NUM_SLOTS, 0}, {"rot", F_U8, OFF(rot), 0, 3, 0}, {"vid", F_U8, OFF(vid), 0, NUM_VIDS, 0},
  {"c1", F_RGB, OFF(c1), 0, 0, 0},   {"c2", F_RGB, OFF(c2), 0, 0, 0},
  {"sh", F_U8, OFF(sh), 0, 1, 0},    {"shc", F_RGB, OFF(shc), 0, 0, 0},
  {"rg", F_U8, OFF(rg), 0, 1, 0},    {"rgw", F_U8, OFF(rgw), 1, 20, 0},  {"rgc", F_RGB, OFF(rgc), 0, 0, 0},
  {"rg2", F_U8, OFF(rg2), 0, 1, 0},  {"rg2c", F_RGB, OFF(rg2c), 0, 0, 0},
  {"ar", F_U8, OFF(ar), 0, 1, 0},    {"arw", F_U8, OFF(arw), 2, 24, 0},  {"arg", F_U32, OFF(arg), 1, 2000000000, 0},
  {"arc", F_RGB, OFF(arc), 0, 0, 0}, {"art", F_RGB, OFF(art), 0, 0, 0},
  {"ic", F_U8, OFF(ic), 0, 6, 0},    {"ics", F_U8, OFF(ics), 1, NUM_SLOTS, 0}, {"icz", F_U8, OFF(icz), 16, 140, 0},
  {"icc", F_RGB, OFF(icc), 0, 0, 0}, {"icx", F_I16, OFF(icx), -120, 120, 0}, {"icy", F_I16, OFF(icy), -120, 120, 0},
  TXT_FIELDS("n", n), TXT_FIELDS("l", l), TXT_FIELDS("u", u), TXT_FIELDS("t", t),
  {"um", F_U8, OFF(u.m), 0, 1, 0},
  {"lt", F_STR, OFF(l.t), 0, 0, 24}, {"tt", F_STR, OFF(t.t), 0, 0, 24},
};
static const size_t NFIELDS = sizeof(FIELDS) / sizeof(FIELDS[0]);

static void txtSet(TxtCfg& t, uint8_t en, uint8_t f, uint8_t s, uint32_t c, int x, int y, const char* txt) {
  memset(&t, 0, sizeof t);
  t.en = en; t.f = f; t.s = s; t.c = c; t.x = (int16_t)x; t.y = (int16_t)y;
  strncpy(t.t, txt, sizeof(t.t) - 1);
}
static void dispDefaults(DispCfg& d) {
  memset(&d, 0, sizeof d);
  d.ver = DISP_VER;
  d.bgm = 4; d.c1 = 0x20203A; d.c2 = 0x050508; d.bgi = 0; d.rot = 0; d.sh = 1; d.shc = 0x000000;
  d.rg = 1; d.rgw = 4; d.rgc = 0x25F4EE; d.rg2 = 1; d.rg2c = 0xFE2C55;
  d.ar = 0; d.arw = 8; d.arg = 1000; d.arc = 0x25F4EE; d.art = 0x22222E;
  d.ic = 2; d.ics = 1; d.icz = 56; d.icc = 0xFFFFFF; d.icx = 0; d.icy = -62;
  txtSet(d.n, 1, 2, 14, 0xFFFFFF, 0, 8, "");
  txtSet(d.l, 1, 3, 6, 0xB8B8C8, 0, 46, "seguidores");
  txtSet(d.u, 1, 2, 6, 0x25F4EE, 0, 76, "");
  txtSet(d.t, 0, 3, 7, 0xFFFFFF, 0, -92, "");
}
static void dispLoad(int i) {
  dispDefaults(dcfg[i]);
  char ns[8];
  snprintf(ns, sizeof ns, "tkd%d", i);
  prefs.begin(ns, false);
  DispCfg t;
  if (prefs.getBytesLength("d") == sizeof(DispCfg) && prefs.getBytes("d", &t, sizeof t) == sizeof t && t.ver == DISP_VER) {
    dcfg[i] = t;
    dcfg[i].l.t[24] = 0; dcfg[i].t.t[24] = 0;
  }
  prefs.end();
}
static void dispSave(int i) {
  char ns[8];
  snprintf(ns, sizeof ns, "tkd%d", i);
  prefs.begin(ns, false);
  prefs.putBytes("d", &dcfg[i], sizeof(DispCfg));
  prefs.end();
}
// Aplica "chave=valor" a um display. Devolve true se a chave existe e o valor é válido.
static bool dispApply(int d, const String& k, const String& v) {
  for (size_t i = 0; i < NFIELDS; i++) {
    const Field& f = FIELDS[i];
    if (k != f.key) continue;
    uint8_t* base = (uint8_t*)&dcfg[d] + f.off;
    if (f.type == F_STR) {
      char tmp[32];
      if (v.length() == 0) { memset(base, 0, f.len + 1); return true; }
      if (!hexToText(v, tmp, f.len + 1)) return false;
      memset(base, 0, f.len + 1);
      strcpy((char*)base, tmp);
      return true;
    }
    if (f.type == F_RGB) {
      if (v.length() != 6) return false;
      uint32_t c = 0;
      for (int j = 0; j < 6; j++) { int h = hexVal(v[j]); if (h < 0) return false; c = (c << 4) | (uint32_t)h; }
      *(uint32_t*)base = c;
      return true;
    }
    if (!intText(v)) return false;
    long long x = toLL(v);
    if (x < f.mn || x > f.mx) return false;
    if (f.type == F_U8) *base = (uint8_t)x;
    else if (f.type == F_I16) *(int16_t*)base = (int16_t)x;
    else *(uint32_t*)base = (uint32_t)x;
    return true;
  }
  return false;
}
static String dispJson(int d) {
  String j = "{\"t\":\"disp\",\"d\":" + String(d) + ",\"v\":{";
  for (size_t i = 0; i < NFIELDS; i++) {
    const Field& f = FIELDS[i];
    const uint8_t* p = (const uint8_t*)&dcfg[d] + f.off;
    if (i) j += ",";
    j += "\""; j += f.key; j += "\":";
    if (f.type == F_STR) { j += "\""; j += textToHex((const char*)p); j += "\""; }
    else if (f.type == F_RGB) { char b[8]; snprintf(b, sizeof b, "%06x", (unsigned)(*(const uint32_t*)p & 0xFFFFFF)); j += "\""; j += b; j += "\""; }
    else if (f.type == F_U8) j += String((unsigned)*p);
    else if (f.type == F_I16) j += String((int)*(const int16_t*)p);
    else j += String((unsigned long)*(const uint32_t*)p);
  }
  j += "}}";
  return j;
}

// ---------------------------- Diamantes (número digitado à mão na página) ----------------------------
// O TikTok não mostra publicamente o total de Diamantes de um criador, então o valor é informado por quem
// tem acesso ao app (a página só repassa o número). Cada display escolhe o que mostra: seguidores, Diamantes
// ou os dois alternando. Tudo fica gravado na flash e sobrevive a reinícios.
#define DIA_VER 1
struct DiaCfg {
  uint8_t  ver, s0, s1, alt, ic, uc, cel, pad;    // s0/s1: o que o display 1/2 mostra (0 seguidores, 1 Diamantes, 2 alterna)
  uint32_t v, goal, col, ms;                      // valor, meta da barra, cor do número, passo do marco (LED)
  char     lab[25];                               // rótulo mostrado no lugar de "seguidores"
} dia;
static volatile uint32_t diaNow = 0;              // cópia lida pela tarefa dos LEDs
static bool dirtyDia = false;
static void diaDefaults() {
  memset(&dia, 0, sizeof dia);
  dia.ver = DIA_VER; dia.s0 = 0; dia.s1 = 0; dia.alt = 6; dia.ic = 1; dia.uc = 0; dia.cel = 1;
  dia.v = 0; dia.goal = 10000; dia.col = 0x5EE7FF; dia.ms = 1000;
  strcpy(dia.lab, "diamantes");
}
static void diaLoad() {
  diaDefaults();
  Preferences pf;
  pf.begin("tkdia", false);
  DiaCfg t;
  if (pf.getBytesLength("c") == sizeof(DiaCfg) && pf.getBytes("c", &t, sizeof t) == sizeof t && t.ver == DIA_VER) { dia = t; dia.lab[24] = 0; }
  pf.end();
  diaNow = dia.v;
}
static void diaSave() { Preferences pf; pf.begin("tkdia", false); pf.putBytes("c", &dia, sizeof(DiaCfg)); pf.end(); }
static bool diaApply(const String& k, const String& v) {
  auto small = [&](uint8_t& dst, long lo, long hi) { if (!intText(v)) return false; long long x = toLL(v); if (x < lo || x > hi) return false; dst = (uint8_t)x; return true; };
  auto big = [&](uint32_t& dst, long long lo, long long hi) { if (!intText(v)) return false; long long x = toLL(v); if (x < lo || x > hi) return false; dst = (uint32_t)x; return true; };
  if (k == "v")   { bool ok = big(dia.v, 0, 4000000000LL); if (ok) diaNow = dia.v; return ok; }
  if (k == "s0")  return small(dia.s0, 0, 2);
  if (k == "s1")  return small(dia.s1, 0, 2);
  if (k == "alt") return small(dia.alt, 2, 60);
  if (k == "ic")  return small(dia.ic, 0, 1);
  if (k == "uc")  return small(dia.uc, 0, 1);
  if (k == "cel") return small(dia.cel, 0, 1);
  if (k == "gl")  return big(dia.goal, 1, 2000000000LL);
  if (k == "ms")  return big(dia.ms, 0, 2000000000LL);
  if (k == "col") {
    if (v.length() != 6) return false;
    uint32_t c = 0;
    for (int j = 0; j < 6; j++) { int h = hexVal(v[j]); if (h < 0) return false; c = (c << 4) | (uint32_t)h; }
    dia.col = c; return true;
  }
  if (k == "lb") {
    char tmp[32];
    if (v.length() == 0) { memset(dia.lab, 0, sizeof dia.lab); return true; }
    if (!hexToText(v, tmp, sizeof dia.lab)) return false;
    memset(dia.lab, 0, sizeof dia.lab); strcpy(dia.lab, tmp); return true;
  }
  return false;
}
static String diaJson() {
  char col[8];
  snprintf(col, sizeof col, "%06x", (unsigned)(dia.col & 0xFFFFFF));
  String j = "{\"t\":\"dia\",\"v\":" + String((unsigned long)dia.v) + ",\"s0\":" + String(dia.s0) + ",\"s1\":" + String(dia.s1) + ",\"alt\":" + String(dia.alt);
  j += ",\"ic\":" + String(dia.ic) + ",\"uc\":" + String(dia.uc) + ",\"cel\":" + String(dia.cel) + ",\"gl\":" + String((unsigned long)dia.goal);
  j += ",\"ms\":" + String((unsigned long)dia.ms) + ",\"col\":\"" + col + "\",\"lb\":\"" + textToHex(dia.lab) + "\"}";
  return j;
}
static bool altPhase = false;                     // quando o display alterna, diz qual dos dois está à vista
static bool viewFlip = false;                     // botão "trocar a tela": inverte seguidores <-> Diamantes até ser apertado de novo
static bool diaShow(int d) {
  uint8_t s = d == 0 ? dia.s0 : dia.s1;
  return (s == 2 ? altPhase : s == 1) != viewFlip;
}

// ---------------------------- Memória de imagens e animações ----------------------------
// O ESP32-C3 não tem PSRAM: uma única imagem de tela cheia (115 KB) já não caberia na memória livre. Por isso as imagens e as animações ficam
// numa partição própria da flash ("media") que é MAPEADA na memória: o programa lê os pixels e os quadros JPEG direto de lá, sem copiar nada
// para a RAM. Cada arquivo ocupa setores seguidos; o índice (onde começa, tamanho, dimensões) fica na NVS e é trocado de uma vez só, então
// uma queda de energia no meio de um envio não estraga o que já estava gravado.
// ===== MEDIA_BEGIN =====
#define IMG_KEY    0xF81F                         // magenta = transparente (a página converte as imagens para RGB565 little-endian)
#define MED_ITEMS  (NUM_SLOTS + NUM_VIDS)         // 0 a 3: imagens; 4 a 7: animações
#define MED_IMG(s) ((s) - 1)
#define MED_VID(s) (NUM_SLOTS + (s) - 1)
#define MED_SECT   4096UL
#define MED_VER    1
struct MedItem { uint32_t off, len; uint16_t a, b; };                    // len 0 = vazio; a e b: largura e altura, ou quadros e fps
struct MedDir  { uint8_t ver, mv, pad[2]; uint32_t mvTo; MedItem it[MED_ITEMS]; };   // mv: item em mudança (índice + 1); mvTo: destino
static MedDir   med;
static uint32_t medPos = 0;                       // quantos bytes do item em mudança já estão no lugar novo
static uint32_t medSize = 0;
static const uint8_t* medMap = nullptr;           // a partição inteira, vista como memória
static bool     fsOk = false;
static uint32_t imgVer = 0;                       // muda quando uma imagem é enviada ou apagada

static bool medErase(uint32_t off);                                        // um setor
static bool medWrite(uint32_t off, const void* d, uint32_t n);
static void medSaveDir();
static void medSavePos();

static inline uint32_t medRound(uint32_t n) { return (n + MED_SECT - 1) & ~(MED_SECT - 1); }
static uint32_t medFree() {
  uint32_t used = 0;
  for (int i = 0; i < MED_ITEMS; i++) used += medRound(med.it[i].len);
  return medSize > used ? medSize - used : 0;
}
// Copia n bytes a partir da posição off do item. Funciona também enquanto o item está sendo mudado de lugar: a parte já copiada é lida do
// endereço novo e o resto do antigo, então a tela não percebe a arrumação.
static void medRead(int i, uint32_t off, void* dst, uint32_t n) {
  const MedItem& t = med.it[i];
  uint8_t* o = (uint8_t*)dst;
  if (off >= t.len) { memset(o, 0, n); return; }
  if (n > t.len - off) { memset(o + (t.len - off), 0, n - (t.len - off)); n = t.len - off; }
  if (med.mv == i + 1 && off < medPos) {
    uint32_t k = medPos - off;
    if (k > n) k = n;
    memcpy(o, medMap + med.mvTo + off, k);
    o += k; off += k; n -= k;
  }
  if (n) memcpy(o, medMap + t.off + off, n);
}
static uint32_t medSpan(int i, uint32_t off, uint32_t n, const uint8_t*& p) {      // endereço na flash e quantos bytes seguidos há a partir dali
  const MedItem& t = med.it[i];
  p = medMap;
  if (off >= t.len) return 0;
  if (n > t.len - off) n = t.len - off;
  bool moved = med.mv == i + 1 && off < medPos;
  p = medMap + (moved ? med.mvTo : t.off) + off;
  return moved && n > medPos - off ? medPos - off : n;
}
static int medSorted(uint8_t* ix) {               // itens que existem, pela ordem em que estão na flash
  int n = 0;
  for (int i = 0; i < MED_ITEMS; i++) {
    if (!med.it[i].len) continue;
    int k = n++;
    while (k > 0 && med.it[ix[k - 1]].off > med.it[i].off) { ix[k] = ix[k - 1]; k--; }
    ix[k] = (uint8_t)i;
  }
  return n;
}
static int32_t medGap(uint32_t need) {            // primeiro espaço seguido em que cabem "need" bytes (-1 = nenhum)
  uint8_t ix[MED_ITEMS];
  int n = medSorted(ix);
  uint32_t cur = 0;
  for (int k = 0; k < n; k++) {
    const MedItem& t = med.it[ix[k]];
    if (t.off - cur >= need) return (int32_t)cur;
    cur = t.off + medRound(t.len);
  }
  return medSize - cur >= need ? (int32_t)cur : -1;
}
// Arrumação: apagar um arquivo deixa um buraco, e um arquivo grande precisa de setores seguidos. Cada chamada muda UM setor de lugar (~60 ms)
// e devolve false quando não há mais o que fazer. O andamento fica na NVS: se faltar energia no meio, continua do ponto em que parou, sem perder
// nada (o destino está sempre antes da origem, então um setor só é sobrescrito depois de já ter sido copiado).
static bool medStep(uint8_t* tmp4k) {
  if (!med.mv) {
    uint8_t ix[MED_ITEMS];
    int n = medSorted(ix);
    uint32_t cur = 0;
    for (int k = 0; k < n; k++) {
      const MedItem& t = med.it[ix[k]];
      if (t.off > cur) { medPos = 0; medSavePos(); med.mvTo = cur; med.mv = (uint8_t)(ix[k] + 1); medSaveDir(); break; }
      cur = t.off + medRound(t.len);
    }
    if (!med.mv) return false;
  }
  MedItem& t = med.it[med.mv - 1];
  if (medPos < t.len) {
    memcpy(tmp4k, medMap + t.off + medPos, MED_SECT);
    if (!medErase(med.mvTo + medPos) || !medWrite(med.mvTo + medPos, tmp4k, MED_SECT)) { t.len = 0; med.mv = 0; medSaveDir(); imgVer++; return false; }
    medPos += MED_SECT;
    medSavePos();
  }
  if (medPos >= t.len) { t.off = med.mvTo; med.mv = 0; medSaveDir(); }
  return true;
}
static void medDrop(int i) {                      // apaga um item (os dados ficam lá até outro usar o espaço)
  if (med.mv == i + 1) med.mv = 0;
  med.it[i].len = 0; med.it[i].a = med.it[i].b = 0;
  medSaveDir();
}
static void medCheck() {                          // na partida: descarta do índice o que não fizer sentido
  if (med.ver != MED_VER) { memset(&med, 0, sizeof med); med.ver = MED_VER; medPos = 0; }
  if (med.mv > MED_ITEMS || (med.mv && (!med.it[med.mv - 1].len || med.mvTo >= med.it[med.mv - 1].off || (medPos & (MED_SECT - 1))))) med.mv = 0;
  for (int i = 0; i < MED_ITEMS; i++) {
    MedItem& t = med.it[i];
    if (t.len && ((t.off & (MED_SECT - 1)) || t.off > medSize || medRound(t.len) > medSize - t.off)) t.len = 0;
    if (t.len && i < NUM_SLOTS && (t.a < 1 || t.a > 240 || t.b < 1 || t.b > 240 || t.len != (uint32_t)t.a * t.b * 2)) t.len = 0;
    for (int k = 0; k < i && t.len; k++) {
      const MedItem& u = med.it[k];
      if (u.len && t.off < u.off + medRound(u.len) && u.off < t.off + medRound(t.len)) t.len = 0;
    }
    if (!t.len) { t.a = t.b = 0; if (med.mv == i + 1) med.mv = 0; }
  }
}
static bool imgHas(int s) { return s >= 1 && s <= NUM_SLOTS && med.it[MED_IMG(s)].len; }
static int  imgW(int s) { return med.it[MED_IMG(s)].a; }
static int  imgH(int s) { return med.it[MED_IMG(s)].b; }
// ===== MEDIA_END =====

static const esp_partition_t* medPart = nullptr;
static bool medErase(uint32_t off) { return esp_partition_erase_range(medPart, off, MED_SECT) == ESP_OK; }
static bool medWrite(uint32_t off, const void* d, uint32_t n) { return esp_partition_write(medPart, off, d, n) == ESP_OK; }
static void medSaveDir() { Preferences pf; pf.begin("tkmed", false); pf.putBytes("d", &med, sizeof med); pf.end(); }
static void medSavePos() { Preferences pf; pf.begin("tkmed", false); pf.putUInt("p", medPos); pf.end(); }
static void medInit() {
  medPart = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "media");
  if (!medPart) medPart = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);    // sem o partitions.csv do projeto: usa a partição de arquivos que houver
  if (!medPart) return;
  static esp_partition_mmap_handle_t h;
  const void* p = nullptr;
  if (esp_partition_mmap(medPart, 0, medPart->size, ESP_PARTITION_MMAP_DATA, &p, &h) != ESP_OK) return;
  medMap = (const uint8_t*)p;
  medSize = medPart->size;
  Preferences pf;
  pf.begin("tkmed", false);
  if (pf.getBytesLength("d") == sizeof med) pf.getBytes("d", &med, sizeof med);
  medPos = pf.getUInt("p", 0);
  pf.end();
  medCheck();
  fsOk = true;
}

// ---------------------------- Animações (GIF / vídeo) ----------------------------
// Formato:  "TKV1", quadros (u16 LE), fps (u8), 0  e depois, para cada quadro: tamanho (u32 LE) + JPEG (baseline, 240x240). A página converte
// o GIF ou o vídeo. O quadro é decodificado direto da flash para as faixas da tela, sem passar pela RAM.
// ===== VID_BEGIN =====
struct VidPlay { uint8_t slot, tried, fps, bad; uint16_t frames; uint32_t t0, shown, at, len, next, retryAt; };   // at/len: quadro atual; next: posição do próximo
static VidPlay vp[2];                             // um player por display
static bool needVid[2] = {false, false};
static bool safeMode = false;                     // a placa reiniciou por defeito 3 vezes seguidas logo depois de ligar: sem fita e sem animações
static bool vidHeader(int slot, uint16_t& frames, uint8_t& fps) {
  const MedItem& t = med.it[MED_VID(slot)];
  if (t.len < 16) return false;
  uint8_t h[8];
  medRead(MED_VID(slot), 0, h, 8);
  if (h[0] != 'T' || h[1] != 'K' || h[2] != 'V' || h[3] != '1') return false;
  frames = (uint16_t)(h[4] | (h[5] << 8)); fps = h[6];
  return frames >= 1 && fps >= 1 && fps <= VID_MAX_FPS;
}
static void vidClose(VidPlay& p) { p.slot = 0; p.len = 0; }
static bool vidOpen(VidPlay& p, int slot, uint32_t now) {
  vidClose(p);
  if (!fsOk || slot < 1 || slot > NUM_VIDS || !vidHeader(slot, p.frames, p.fps)) return false;
  p.slot = (uint8_t)slot; p.t0 = now; p.shown = 0; p.next = 8; p.bad = 0;
  return true;
}
static bool vidNext(VidPlay& p) {                 // passa para o próximo quadro (no fim, volta ao começo)
  const int it = MED_VID(p.slot);
  const uint32_t total = med.it[it].len;
  for (int tries = 0; tries < 2; tries++) {
    if (p.next + 4 > total) { p.next = 8; continue; }
    uint8_t b[4];
    medRead(it, p.next, b, 4);
    uint32_t n = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    if (n == 0 || n > total - p.next - 4) return false;
    p.at = p.next + 4; p.len = n; p.next += 4 + n;
    return true;
  }
  return false;
}
static void vidReset() { for (int i = 0; i < 2; i++) vp[i].tried = 255; }       // força reabrir
static void vidDropSlot(int s) { for (int i = 0; i < 2; i++) if (vp[i].slot == s) vidClose(vp[i]); vidReset(); }
// Chamada a cada volta do loop(). O quadro é escolhido pelo RELÓGIO: se decodificar demorar mais que o intervalo, os quadros do meio são
// pulados e a animação continua na velocidade certa, em vez de ficar em câmera lenta.
static void vidTick(uint32_t now) {
  for (int i = 0; i < 2; i++) {
    VidPlay& p = vp[i];
    int want = (safeMode || (cfg.mode == 0 && i == 1)) ? 0 : dcfg[i].vid;      // no modo "iguais" só o player 0 trabalha
    bool again = want && !p.slot && p.retryAt && (int32_t)(now - p.retryAt) >= 0;
    if (want != p.tried || again) {
      p.tried = (uint8_t)want; p.retryAt = 0;
      if (want) vidOpen(p, want, now); else vidClose(p);
      needVid[i] = true;
    }
    if (!p.slot) continue;
    uint32_t due = (uint32_t)((uint64_t)(now - p.t0) * p.fps / 1000ULL) + 1;    // quantos quadros já deveriam ter aparecido
    if (due <= p.shown) continue;
    uint32_t skip = due - p.shown;
    if (skip > p.fps || now - p.t0 > 86400000UL) { p.t0 = now; p.shown = 0; skip = 1; }       // parou por mais de 1 s: segue daqui, sem correr atrás
    bool ok = true;
    while (skip-- && ok) { ok = vidNext(p); p.shown++; }
    if (!ok || p.bad >= 5) { vidClose(p); p.retryAt = (now + 3000) | 1; }
    needVid[i] = true;
  }
}
// ===== VID_END =====

// ---------------------------- Leitor do número de seguidores ----------------------------
// ===== SCAN_BEGIN =====
// Recebe a resposta aos pedaços e procura  "chave" : número   (o número pode vir entre aspas, como em
// "followerCount":"123"). Não guarda a página: a do TikTok tem centenas de KB.
class FollowScan : public Stream {
public:
  bool     found = false;
  uint32_t value = 0;
  uint32_t total = 0;
  uint8_t  flags = 0;        // marcas vistas na página: 1 "captcha", 2 "__UNIVERSAL_DATA", 4 "FRONTITY_CONNECT", 8 "SIGI_STATE"
  char     head[161];        // início da resposta (só para o log)
  uint8_t  hl = 0;
  void begin(const char* key) {
    snprintf(pat_, sizeof pat_, "\"%s\"", key);
    plen_ = (uint8_t)strlen(pat_);
    st_ = 0; mi_ = 0; acc_ = 0; quoted_ = false; found = false; value = 0; total = 0;
    flags = 0; hl = 0; head[0] = 0; memset(pm_, 0, sizeof pm_);
  }
  // Devolve false quando terminou (achou ou desistiu).
  bool feed(uint8_t c) {
    if (found) return false;                   // já achou: ignora o que o HTTPClient ainda tentar entregar
    if (++total > MAX_PAGE_BYTES) return false;
    if (hl < 160) { head[hl++] = (c >= 32 && c < 127) ? (char)c : '.'; head[hl] = 0; }
    {                                          // procura marcas que ajudam a entender uma resposta sem o número
      static const char* const P[4] = {"captcha", "__universal_data", "frontity_connect", "sigi_state"};
      char lc = (c >= 'A' && c <= 'Z') ? (char)(c + 32) : (char)c;
      for (int k = 0; k < 4; k++) {
        if (lc == P[k][pm_[k]]) { if (!P[k][++pm_[k]]) { flags |= (uint8_t)(1 << k); pm_[k] = 0; } }
        else pm_[k] = (lc == P[k][0]) ? 1 : 0;
      }
    }
    switch (st_) {
      case 0:                                   // procurando "chave"
        if (c == (uint8_t)pat_[mi_]) { if (++mi_ == plen_) { st_ = 1; mi_ = 0; } }
        else mi_ = (c == (uint8_t)pat_[0]) ? 1 : 0;
        break;
      case 1:                                   // espera ':'
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') break;
        if (c == ':') { st_ = 2; quoted_ = false; } else { st_ = 0; mi_ = (c == (uint8_t)pat_[0]) ? 1 : 0; }
        break;
      case 2:                                   // espera o número (aspas opcionais)
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') break;
        if (c == '"' && !quoted_) { quoted_ = true; break; }
        if (c >= '0' && c <= '9') { acc_ = c - '0'; st_ = 3; } else { st_ = 0; mi_ = (c == (uint8_t)pat_[0]) ? 1 : 0; }
        break;
      default:                                  // lendo dígitos
        if (c >= '0' && c <= '9') { acc_ = acc_ * 10 + (c - '0'); if (acc_ > 4000000000ULL) acc_ = 4000000000ULL; break; }
        value = (uint32_t)acc_;
        found = true;
        return false;
    }
    return true;
  }
  size_t write(uint8_t c) override { return feed(c) ? 1 : 0; }
  size_t write(const uint8_t* b, size_t n) override {
    for (size_t i = 0; i < n; i++) if (!feed(b[i])) return i;   // devolver menos que n faz o HTTPClient parar
    return n;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
private:
  char     pat_[40];
  uint8_t  plen_ = 0, st_ = 0, mi_ = 0;
  uint64_t acc_ = 0;
  bool     quoted_ = false;
  uint8_t  pm_[4];
};
// ===== SCAN_END =====

// ---------------------------- Formatação do número ----------------------------
// ===== FMT_BEGIN =====
// num: 0 sem separador, 1 "12.345" (pt-BR), 2 "12,345", 3 "12 345".  cmp: 0 completo, 1 "12.3K", 2 "12,3 mil".
// Os valores compactos são TRUNCADOS (não arredondados), como o TikTok faz.
static void fmtNumber(uint32_t v, uint8_t num, uint8_t cmp, char* out, size_t cap) {
  char dec = (num == 1 || cmp == 2) ? ',' : '.';
  if (cmp != 0 && v >= 10000UL) {
    double d; const char* suf;
    if (v >= 1000000000UL) { d = v / 1e9; suf = (cmp == 1) ? "B" : " bi"; }
    else if (v >= 1000000UL) { d = v / 1e6; suf = (cmp == 1) ? "M" : " mi"; }
    else { d = v / 1e3; suf = (cmp == 1) ? "K" : " mil"; }
    uint32_t t = (uint32_t)(d * 10.0 + 1e-6);          // uma casa, truncada
    if (t % 10) snprintf(out, cap, "%u%c%u%s", (unsigned)(t / 10), dec, (unsigned)(t % 10), suf);
    else        snprintf(out, cap, "%u%s", (unsigned)(t / 10), suf);
    return;
  }
  char raw[16];
  snprintf(raw, sizeof raw, "%lu", (unsigned long)v);
  char sep = num == 1 ? '.' : (num == 2 ? ',' : (num == 3 ? ' ' : 0));
  size_t n = strlen(raw), o = 0;
  for (size_t i = 0; i < n && o + 2 < cap; i++) {
    if (sep && i > 0 && (n - i) % 3 == 0) out[o++] = sep;
    out[o++] = raw[i];
  }
  out[o] = 0;
}
// ===== FMT_END =====

// ---------------------------- Registro dos reinícios (sobrevive a reinícios, não à falta de energia) ----------------------------
// Fica na memória RTC: a cada partida guarda POR QUE a placa reiniciou, por quanto tempo ela tinha ficado ligada e o menor valor
// de memória livre daquela vez. A página mostra isso na aba Dispositivo (assim dá para saber a causa sem cabo serial).
#define RST_HIST 6
#define RST_MAGIC 0x54B0D15Au
struct RstLog { uint32_t magic, boots; uint8_t n, rr[RST_HIST]; uint32_t up[RST_HIST], minh[RST_HIST], curUp, curMin; };
RTC_NOINIT_ATTR static RstLog rstLog;
static void rstLogBoot() {
  uint8_t reason = (uint8_t)esp_reset_reason();
  uint32_t pUp = 0, pMin = 0;
  if (rstLog.magic != RST_MAGIC || rstLog.n > RST_HIST) { memset(&rstLog, 0, sizeof rstLog); rstLog.magic = RST_MAGIC; }
  else { pUp = rstLog.curUp; pMin = rstLog.curMin; }
  for (int i = RST_HIST - 1; i > 0; i--) { rstLog.rr[i] = rstLog.rr[i - 1]; rstLog.up[i] = rstLog.up[i - 1]; rstLog.minh[i] = rstLog.minh[i - 1]; }
  rstLog.rr[0] = reason; rstLog.up[0] = pUp; rstLog.minh[0] = pMin;     // up/minh: da execução ANTERIOR (a que terminou neste reinício)
  if (rstLog.n < RST_HIST) rstLog.n++;
  rstLog.boots++;
  rstLog.curUp = 0; rstLog.curMin = 0;
}
static String rstLogJson() {
  String j = "[";
  for (int i = 0; i < rstLog.n && i < RST_HIST; i++) {
    if (i) j += ",";
    j += "[" + String((unsigned)rstLog.rr[i]) + "," + String((unsigned long)rstLog.up[i]) + "," + String((unsigned long)rstLog.minh[i]) + "]";
  }
  return j + "]";
}
// true se as 3 últimas execuções terminaram por defeito (erro, travamento ou queda de tensão) em menos de 2 minutos cada
static bool rstCrashLoop() {
  if (rstLog.n < 3) return false;
  for (int i = 0; i < 3; i++) {
    uint8_t r = rstLog.rr[i];
    if (!((r >= 4 && r <= 7) || r == 9) || rstLog.up[i] >= 120) return false;
  }
  return true;
}
// ----- Último travamento -----
// Quando o programa trava, o próprio ESP32 grava um "core dump" na partição "coredump". Aqui ele é resumido (tarefa, motivo e uma lista de
// endereços do caminho até o erro) para a página mostrar, sem precisar de cabo nem do Monitor Serial.
// O RISC-V não informa o "backtrace" pronto. A lista sai da pilha da tarefa: valem os números que são endereços de programa e vêm logo depois de
// uma instrução de chamada. Podem aparecer um ou dois a mais (sobras de chamadas anteriores), mas a ordem é a do caminho.
extern "C" { extern char _text_start, _text_end, _iram_text_start, _iram_text_end; }
static bool inCode(uint32_t a) {
  return (a >= (uint32_t)&_text_start && a < (uint32_t)&_text_end) || (a >= (uint32_t)&_iram_text_start && a < (uint32_t)&_iram_text_end);
}
static uint32_t code16(uint32_t a) { uint32_t w = *(const volatile uint32_t*)(a & ~3UL); return (a & 2) ? w >> 16 : w & 0xFFFF; }      // lido em 32 bits: a IRAM não aceita leituras menores
// ===== RET_BEGIN =====
// As instruções de chamada do RV32IMC: jal ra, jalr ra (4 bytes), c.jal e c.jalr (2 bytes). h2: a meia palavra logo antes do endereço; h4: a de dois antes.
static bool isCallBefore(uint32_t h4, uint32_t h2) {
  if ((h4 & 0xFFF) == 0x0EF || ((h4 & 0xFFF) == 0x0E7)) return true;                // jal ra, x  /  jalr ra, x(reg)
  if ((h2 & 0xE003) == 0x2001) return true;                                         // c.jal
  return (h2 & 0xF07F) == 0x9002 && (h2 & 0x0F80) != 0;                             // c.jalr
}
// ===== RET_END =====
static bool isReturnAddr(uint32_t a) { return !(a & 1) && inCode(a) && inCode(a - 4) && isCallBefore(code16(a - 4), code16(a - 2)); }
static const char* trapText(uint32_t c) {
  switch (c) {
    case 0: return "endereco de instrucao desalinhado"; case 1: return "acesso invalido ao buscar instrucao"; case 2: return "instrucao invalida";
    case 3: return "ponto de parada (abort)"; case 4: return "leitura desalinhada"; case 5: return "leitura em endereco invalido";
    case 6: return "escrita desalinhada"; case 7: return "escrita em endereco invalido"; default: return "";
  }
}
static bool otaUndone = false;                    // a última atualização pelo ar não funcionou e o ESP32 voltou para a versão anterior
static String crashJson = "{\"t\":\"crash\",\"have\":0}";
static void crashLoad() {
  crashJson = "{\"t\":\"crash\",\"have\":0}";
#if CRASH_INFO && HAS_COREDUMP && CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH
  if (esp_core_dump_image_check() != ESP_OK) return;
  esp_core_dump_summary_t* cd = (esp_core_dump_summary_t*)calloc(1, sizeof(esp_core_dump_summary_t));
  if (!cd) return;
  if (esp_core_dump_get_summary(cd) == ESP_OK) {
    char why[96] = "", task[17], hx[12], cur[17] = "";
    if (esp_core_dump_get_panic_reason(why, sizeof why) != ESP_OK) why[0] = 0;
    why[sizeof why - 1] = 0;
    if (!why[0]) snprintf(why, sizeof why, "%s (0x%08lx)", trapText(cd->ex_info.mcause), (unsigned long)cd->ex_info.mtval);
    memcpy(task, cd->exc_task, 16); task[16] = 0;
    esp_app_get_elf_sha256(cur, sizeof cur);
    char sha[9]; memcpy(sha, cd->app_elf_sha256, 8); sha[8] = 0;
    cur[8] = 0;
    const bool same = strncmp(sha, cur, 8) == 0;                 // o travamento foi nesta mesma versão?
    String j = "{\"t\":\"crash\",\"have\":1,\"task\":\"" + textToHex(task) + "\",\"why\":\"" + textToHex(why) + "\",\"cause\":" + String((unsigned long)cd->ex_info.mcause);
    snprintf(hx, sizeof hx, "%08lx", (unsigned long)cd->exc_pc);
    j += String(",\"pc\":\"") + hx + "\",\"bt\":[";
    int n = 0;
    auto add = [&](uint32_t a) { snprintf(hx, sizeof hx, "%08lx", (unsigned long)a); j += String(n++ ? ",\"" : "\"") + hx + "\""; };
    add(cd->exc_pc);
    if (inCode(cd->ex_info.ra)) add(cd->ex_info.ra);
    const uint32_t words = (cd->exc_bt_info.dump_size < sizeof cd->exc_bt_info.stackdump ? cd->exc_bt_info.dump_size : sizeof cd->exc_bt_info.stackdump) / 4;
    for (uint32_t i = 0; same && i < words && n < 16; i++) {
      uint32_t a;
      memcpy(&a, cd->exc_bt_info.stackdump + i * 4, 4);
      if (isReturnAddr(a)) add(a);
    }
    j += String("],\"same\":") + (same ? "1" : "0") + ",\"id\":\"" + textToHex(sha) + "\"}";
    crashJson = j;
    DLOG("Ultimo travamento: tarefa=%s pc=%08lx %s\n", task, (unsigned long)cd->exc_pc, why);
  }
  free(cd);
#endif
}
static void crashClear() {
#if CRASH_INFO && HAS_COREDUMP
  esp_core_dump_image_erase();
#endif
  crashLoad();
  uint32_t up = rstLog.curUp;
  memset(&rstLog, 0, sizeof rstLog);
  rstLog.magic = RST_MAGIC; rstLog.curUp = up;
}
static TaskHandle_t hNet = nullptr, hLed = nullptr;
static uint32_t stackLeft(TaskHandle_t h) { return h ? (uint32_t)uxTaskGetStackHighWaterMark(h) : 0; }   // no ESP-IDF já vem em bytes

// ---------------------------- Estado da rede / dados ----------------------------
static SemaphoreHandle_t cfgMux;
static char     wifiSsid[33] = "";
static char     wifiPass[64] = "";
static volatile int      wifiSt = 0;          // 0 desligado, 1 sem rede configurada, 2 conectando, 3 conectado
static volatile uint32_t follVal = 0;
static volatile bool     follHave = false;
static volatile uint32_t lastOkAt = 0;
static volatile uint8_t  lastErr = 0;         // 0 nenhum, 1 sem Wi-Fi, 2 sem usuário/URL, 3 falha de rede, 4 erro HTTP, 5 número não encontrado, 6 pouca memória
static volatile int      lastHttp = 0;
static volatile uint32_t fetchOk = 0, fetchFail = 0;
static volatile bool     otaBusy = false;         // atualização de firmware em andamento
static volatile bool     xferBusy = false;        // qualquer envio da página em andamento (imagem, animação ou firmware)
static volatile bool     fetchNow = true, wifiApply = true, scanReq = false;
static volatile uint32_t valEpoch = 0;            // muda quando o perfil ou a fonte muda: descarta leituras antigas e evita comemoração falsa
static volatile uint8_t  wifiWhy = 0;             // por que o Wi-Fi não conecta: 0 nada, 1 senha errada, 2 rede não encontrada, 3 outro motivo
static volatile uint32_t fetchDueAt = 0;          // quando será a próxima leitura (millis); 0 = não sei
static volatile bool     statDirty = true;
static volatile uint16_t scanHandle = 0;
struct ScanRes { char ssid[33]; int8_t rssi; uint8_t enc; };
static ScanRes scanList[12];
static volatile int scanCount = -1;           // -1 nada pronto

// Modo de energia do Wi-Fi (escolhido na página, aba Dispositivo). Existe por causa do "flicker" dos displays: o rádio Wi-Fi puxa
// corrente em rajadas, e isso pode fazer o brilho oscilar.
//   0 economia mínima do modem (padrão)   2 Wi-Fi desligado entre as leituras
// O antigo modo 1 ("rádio sempre ligado") foi REMOVIDO: a Espressif não permite Wi-Fi sem economia de energia com o Bluetooth ligado, e o
// ESP32 podia travar e reiniciar. Quem tinha o modo 1 gravado passa para o 0.
static volatile uint8_t wpm = 0;
static void wpmLoad() { Preferences pf; pf.begin("tkopt", false); uint8_t v = pf.getUChar("wpm", 0); pf.end(); wpm = v == 2 ? 2 : 0; }
static void wpmSave() { Preferences pf; pf.begin("tkopt", false); pf.putUChar("wpm", wpm); pf.end(); }

static uint8_t fastB[6];                      // roteador e canal da última conexão: pulam a busca de redes e conectam mais rápido
static int     fastCh = 0;

static void wifiLoad() {
  prefs.begin("tkwifi", false);
  String s = prefs.getString("s", ""), p = prefs.getString("p", "");
  String fs = prefs.getString("fs", "");
  if (fs == s && s.length() && prefs.getBytesLength("fb") == 6) { prefs.getBytes("fb", fastB, 6); fastCh = prefs.getInt("fc", 0); }
  prefs.end();
  strncpy(wifiSsid, s.c_str(), sizeof(wifiSsid) - 1);
  strncpy(wifiPass, p.c_str(), sizeof(wifiPass) - 1);
}
static void wifiSave() {
  prefs.begin("tkwifi", false);
  prefs.putString("s", wifiSsid);
  prefs.putString("p", wifiPass);
  prefs.remove("fs"); prefs.remove("fb"); prefs.remove("fc");   // rede nova: esquece o atalho
  prefs.end();
  fastCh = 0;
}
static void wifiFastSave() {                   // chamada pela tarefa de rede quando conecta
  Preferences pf;
  pf.begin("tkwifi", false);
  pf.putString("fs", wifiSsid);
  pf.putBytes("fb", fastB, 6);
  pf.putInt("fc", fastCh);
  pf.end();
}

// Último número de seguidores conhecido (por perfil), para já aparecer no display ao ligar.
static volatile bool follCached = false;       // o número mostrado veio da memória, ainda não da internet
static void lastLoad(const char* user, uint8_t src) {
  if (src == 2 || (src == 0 && !user[0])) return;
  Preferences pf;
  pf.begin("tklast", false);
  String u = pf.getString("u", "");
  if (u == user && pf.getUChar("s", 255) == src && pf.isKey("v")) { follVal = pf.getUInt("v", 0); follHave = true; follCached = true; }
  pf.end();
}
static void lastSave(const char* user, uint8_t src, uint32_t v) {
  Preferences pf;
  pf.begin("tklast", false);
  if (pf.getString("u", "") != user || pf.getUChar("s", 255) != src || pf.getUInt("v", 0xFFFFFFFFu) != v) {   // só grava quando muda (poupa a flash)
    pf.putString("u", user); pf.putUChar("s", src); pf.putUInt("v", v);
  }
  pf.end();
}

static volatile uint32_t lastBytes = 0;       // bytes lidos na última tentativa
static volatile uint8_t  lastSrcIdx = 0;      // de onde veio o último número: 2 página "embed" do perfil, 3 URL personalizada (1 era a página do perfil, que não é mais usada)

// Uma tentativa em um endereço. Devolve 0 (achou), 3 rede/TLS, 4 erro HTTP, 5 a página veio sem o número,
// 6 pouca memória, 7 parece uma página de bloqueio/verificação anti-robô.
static int fetchOne(const String& full, const char* key, uint32_t& valueOut, int& httpOut, uint32_t& bytesOut) {
  const bool https = full.startsWith("https://");
  // A conexão segura (TLS) precisa de ~35 KB durante a negociação e de um bloco seguido de ~17 KB para receber cada pedaço da página. Olhar só o
  // total engana: com a memória fragmentada, o total passa e a conexão falha.
  const uint32_t needFree = https ? 40000 : 16000, needBig = https ? 18000 : 6000;
  uint32_t freeNow = ESP.getFreeHeap(), bigNow = (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  if (freeNow < needFree || bigNow < needBig) { DLOG("FETCH adiado: memoria livre=%u maior_bloco=%u (precisa de %u e %u)\n", (unsigned)freeNow, (unsigned)bigNow, (unsigned)needFree, (unsigned)needBig); return 6; }
  WiFiClientSecure sec;
  WiFiClient plain;
  HTTPClient http;
  if (https) { sec.setInsecure(); sec.setHandshakeTimeout(TLS_TIMEOUT_S); }       // sem validação do certificado (veja a seção de segurança do README)
  http.setReuse(false);
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setUserAgent(HTTP_USER_AGENT);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setRedirectLimit(3);
  bool began = https ? http.begin(sec, full) : http.begin(plain, full);
  if (!began) return 3;
  // Pedido enxuto, como na versão 1.0 (que lia a página sem problemas). Os cabeçalhos "Sec-Fetch-*" que existiam aqui diziam ser um
  // navegador completo, mas sem o resto de um navegador de verdade: isso só chama a atenção do anti-robô do TikTok.
  http.addHeader("Accept", "text/html,application/json,*/*;q=0.8");
  http.addHeader("Accept-Language", "pt-BR,pt;q=0.9,en-US;q=0.8,en;q=0.7");
  http.addHeader("Accept-Encoding", "identity");
  int code = http.GET();
  httpOut = code;
  if (code <= 0) {
    char te[80] = "";
    if (https) sec.lastError(te, sizeof te);
    DLOG("FETCH falhou: %s | TLS: %s | heap=%u maior=%u min=%u wifi_rssi=%d\n", HTTPClient::errorToString(code).c_str(), te, (unsigned)ESP.getFreeHeap(),
         (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)ESP.getMinFreeHeap(), (int)WiFi.RSSI());
    http.end(); return 3;
  }
  if (code != 200) { http.end(); return 4; }
  static FollowScan scan;
  scan.begin(key);
  int r = http.writeToStream(&scan);
  http.end();
  bytesOut = scan.total;
  if (scan.found) { valueOut = scan.value; return 0; }
  DLOG("FETCH sem numero: %u bytes, marcas=0x%02x, inicio=\"%s\"\n", (unsigned)scan.total, scan.flags, scan.head);
  if ((scan.flags & 1) && !(scan.flags & (2 | 4 | 8))) return 7;     // fala em "captcha" e não tem os dados da página
  if (scan.total < 2000 && !(scan.flags & (2 | 4 | 8))) return 7;    // resposta minúscula e sem dados: quase sempre um bloqueio
  if (r < 0 && scan.total == 0) return 3;
  return 5;
}

// Faz a busca. Devolve 0 se deu certo; senão, o código do erro (também guardado em lastErr).
// Na fonte "perfil do TikTok" lê a página "embed" do perfil (/embed/@usuario), que é a que funciona e é mais leve que a do perfil.
static volatile bool fetchBusy = false;                 // true durante a leitura
static bool memTight() { return fetchBusy && ESP.getFreeHeap() < 20000; }   // aperto de memória: o resto do programa evita alocar
static int doFetchInner() {
  char user[25], url[121], key[25];
  uint8_t src;
  xSemaphoreTake(cfgMux, portMAX_DELAY);
  strcpy(user, cfg.user); strcpy(url, cfg.url); strcpy(key, cfg.key); src = cfg.src;
  uint32_t epoch = valEpoch;
  xSemaphoreGive(cfgMux);

  auto fail = [&](int e) { lastErr = (uint8_t)e; fetchFail = fetchFail + 1; statDirty = true; return e; };
  if (WiFi.status() != WL_CONNECTED) return fail(1);
  String full;
  if (src == 0) {
    if (!user[0]) return fail(2);
    full = String("https://www.tiktok.com/embed/@") + user;
    strcpy(key, "followerCount");
  } else {
    full = url;
    full.replace("{u}", user);
    if (!(full.startsWith("https://") || full.startsWith("http://"))) return fail(2);
    if (!key[0]) strcpy(key, "followerCount");
  }
  uint32_t v = 0, bytes = 0;
  int hc = 0;
  int r = fetchOne(full, key, v, hc, bytes);
  if (r == 3 && WiFi.status() == WL_CONNECTED) { vTaskDelay(pdMS_TO_TICKS(3000)); r = fetchOne(full, key, v, hc, bytes); }   // muitas vezes é só um soluço do Wi-Fi
  lastHttp = hc; lastBytes = bytes;
  DLOG("FETCH %s -> codigo %d (http %d, %u bytes, minimo de memoria %u)\n", full.c_str(), r, hc, (unsigned)bytes, (unsigned)ESP.getMinFreeHeap());
  if (epoch != valEpoch) return -1;                     // o perfil ou a fonte mudou no meio da leitura: este número não vale mais
  if (r != 0) return fail(r);
  follVal = v; follHave = true; follCached = false; lastOkAt = millis(); lastErr = 0; lastSrcIdx = src == 0 ? 2 : 3;
  lastSave(user, src, v);
  fetchOk = fetchOk + 1; statDirty = true;
  return 0;
}
// ----- Saída de emergência quando falta memória -----
// O Bluetooth ocupa uns 50 KB. Se a leitura foi adiada 3 vezes seguidas por falta de memória, a tarefa de rede pede ao loop() para desligá-lo; o loop()
// só aceita se nenhum aparelho estiver conectado. A leitura é feita e o Bluetooth volta a anunciar em seguida (fica fora do ar por uns 5 a 10 s).
enum : uint8_t { PARK_NO = 0, PARK_ASK, PARK_OFF, PARK_BACK };
static volatile uint8_t blePark = PARK_NO;
static int doFetch() {
  static uint8_t memFails = 0;
  fetchBusy = true;
  int r = doFetchInner();
  if (r == 6) {
    if (memFails < 3) memFails++;
    if (memFails >= 3) {
      blePark = PARK_ASK;
      for (int i = 0; i < 60 && blePark == PARK_ASK; i++) vTaskDelay(pdMS_TO_TICKS(50));
      if (blePark == PARK_OFF) { r = doFetchInner(); blePark = PARK_BACK; }
      else if (blePark == PARK_ASK) blePark = PARK_NO;
    }
  } else if (r == 0) memFails = 0;
  fetchBusy = false;
  return r;
}

// ===== WAIT_BEGIN =====
// Quanto esperar até a próxima leitura (ms). r: resultado da última (0 = deu certo); fails: falhas seguidas, contando esta.
//   Falha de rede: 15 s, 30 s, 60 s, 2 min, 4 min (nunca mais que o intervalo escolhido).
//   TikTok barrou (r = 7): 5, 10, 20 e 40 min. Insistir a cada minuto só prolonga o bloqueio.
static uint32_t nextWaitMs(int r, uint32_t ivSecs, uint32_t fails) {
  uint32_t iv = ivSecs * 1000UL, n = fails ? fails - 1 : 0;
  if (r == 0 || r == 2) return iv;                      // 2 = falta o usuário/URL: não adianta insistir
  if (r == 6) return iv < 20000UL ? iv : 20000UL;       // faltou memória: tenta logo
  if (r == 7) { uint32_t w = 300000UL << (n > 3 ? 3 : n); return w > iv ? w : iv; }
  uint32_t w = 15000UL << (n > 4 ? 4 : n);
  return w < iv ? w : iv;
}
// ===== WAIT_END =====

static void netTask(void*) {
  bool began = false, fastTry = false, wasConn = false, didFetch = false;
  uint8_t psCur = 255;
  uint32_t lastBegin = 0, lastFetchAt = 0, fails = 0, netFails = 0;
  int lastR = 0;
  WiFi.persistent(false);                      // ANTES de ligar o rádio: a rede é guardada por este programa; o driver não precisa gravar outra cópia na flash
  WiFi.setHostname("tiktok-display");
  WiFi.setMinSecurity(WIFI_AUTH_WPA_PSK);      // aceita também roteadores antigos, só WPA
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
    uint8_t r = info.wifi_sta_disconnected.reason;
    if (r == WIFI_REASON_ASSOC_LEAVE) return;                                        // fomos nós que desligamos
    if (r == WIFI_REASON_NO_AP_FOUND) wifiWhy = 2;
    else if (r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || r == WIFI_REASON_AUTH_FAIL || r == WIFI_REASON_HANDSHAKE_TIMEOUT) wifiWhy = 1;
    else if (wifiWhy == 0) wifiWhy = 3;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  for (;;) {
    bool want, haveSsid;
    uint32_t iv; uint8_t src;
    char ssid[33], pass[64];                   // cópias: a página pode trocar a rede enquanto esta tarefa conecta
    xSemaphoreTake(cfgMux, portMAX_DELAY);
    want = cfg.wen; haveSsid = wifiSsid[0] != 0; iv = cfg.iv; src = cfg.src;
    memcpy(ssid, wifiSsid, sizeof ssid); memcpy(pass, wifiPass, sizeof pass);
    xSemaphoreGive(cfgMux);

    // próxima leitura: contada a partir da última, então mudar o intervalo na página vale na hora, sem disparar um pedido ao TikTok
    uint32_t waitMs = nextWaitMs(lastR, iv, fails), sinceMs = millis() - lastFetchAt;
    bool due = !didFetch || sinceMs >= waitMs;
    uint32_t leftMs = due ? 0 : waitMs - sinceMs;
    fetchDueAt = (src != 2 && didFetch) ? ((millis() + leftMs) | 1) : 0;

    bool applied = wifiApply;
    if (applied) { wifiApply = false; began = false; wasConn = false; fastTry = false; didFetch = false; wifiWhy = 0; if (WiFi.getMode() != WIFI_OFF) WiFi.disconnect(false); }
    int prevSt = wifiSt;
    // modo 2: entre as leituras o Wi-Fi fica desligado (sem rajadas de corrente); liga 12 s antes da próxima
    bool pause = (wpm == 2) && want && haveSsid && didFetch && !applied && !fetchNow && !scanReq && !otaBusy && (src == 2 || leftMs > 12000);
    if (pause) {
      if (WiFi.getMode() != WIFI_OFF) { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); }
      wifiSt = 4; began = false; wasConn = false; fastTry = false; psCur = 255;
    } else if (!want || !haveSsid) {
      if (WiFi.getMode() != WIFI_OFF) { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); }
      wifiSt = want ? 1 : 0;
      began = false; psCur = 255;
    } else {
      if (WiFi.getMode() != WIFI_STA) { WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true); WiFi.setTxPower(WIFI_TX_POWER); psCur = 255; }
      if (psCur != 1) { WiFi.setSleep(WIFI_PS_MIN_MODEM); psCur = 1; }      // obrigatório com o Bluetooth ligado: os dois dividem o mesmo rádio
      if (!began || (WiFi.status() != WL_CONNECTED && millis() - lastBegin > (fastTry ? 8000UL : 30000UL))) {
        if (fastTry) fastCh = 0;                   // o atalho não funcionou (roteador/canal mudou): conecta do jeito normal
        if (fastCh > 0) { WiFi.begin(ssid, pass, fastCh, fastB); fastTry = true; }
        else { WiFi.begin(ssid, pass); fastTry = false; }
        began = true; lastBegin = millis();
      }
      bool conn = WiFi.status() == WL_CONNECTED;
      if (conn && !wasConn) {                      // acabou de conectar: guarda roteador e canal para a próxima vez
        uint8_t* b = WiFi.BSSID();
        int ch = WiFi.channel();
        if (b && ch > 0 && (ch != fastCh || memcmp(b, fastB, 6) != 0)) { memcpy(fastB, b, 6); fastCh = ch; wifiFastSave(); }
        fastTry = false; wifiWhy = 0; netFails = 0;
      }
      wasConn = conn;
      wifiSt = conn ? 3 : 2;
    }
    if (wifiSt != prevSt) { statDirty = true; DLOG("WiFi: estado %d -> %d (heap %u)\n", prevSt, (int)wifiSt, (unsigned)ESP.getFreeHeap()); }

    if (scanReq) {                                    // busca de redes pedida pela página
      scanReq = false;
      bool wasOff = WiFi.getMode() == WIFI_OFF;
      if (wasOff) WiFi.mode(WIFI_STA);
      else if (WiFi.status() != WL_CONNECTED) {       // tentando conectar (senha errada, por exemplo) o ESP32 RECUSA a busca: para de tentar antes
        WiFi.setAutoReconnect(false); WiFi.disconnect(false); vTaskDelay(pdMS_TO_TICKS(150));
      }
      int n = WiFi.scanNetworks(false, false, false, 110);
      if (n < 0) { vTaskDelay(pdMS_TO_TICKS(500)); n = WiFi.scanNetworks(false, false, false, 110); }
      int cnt = 0;
      for (int i = 0; i < n && cnt < 12; i++) {       // a lista já vem ordenada pelo sinal
        String s = WiFi.SSID(i);
        if (s.length() == 0 || s.length() > 32) continue;
        bool dup = false;
        for (int k = 0; k < cnt; k++) if (s == scanList[k].ssid) dup = true;
        if (dup) continue;
        strcpy(scanList[cnt].ssid, s.c_str());
        scanList[cnt].rssi = (int8_t)WiFi.RSSI(i);
        scanList[cnt].enc = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
        cnt++;
      }
      WiFi.scanDelete();
      scanCount = cnt;
      if (wasOff) WiFi.mode(WIFI_OFF);
      else if (WiFi.status() != WL_CONNECTED) { WiFi.setAutoReconnect(true); began = false; }    // volta a tentar conectar
    }

    if (wifiSt == 3 && src != 2 && !xferBusy && (fetchNow || due)) {
      fetchNow = false;
      int r = doFetch();
      if (r < 0) fetchNow = true;                     // o perfil mudou durante a leitura: lê de novo, já com o novo
      else {
        lastFetchAt = millis(); didFetch = true;
        fails = r == 0 ? 0 : fails + 1;
        lastR = (r == 4 && (lastHttp == 403 || lastHttp == 429)) ? 7 : r;       // recusa de acesso: espera como num bloqueio
        netFails = r == 3 ? netFails + 1 : 0;
        if (netFails >= 3) {                          // "conectado", mas nada passa: refaz a conexão com o roteador do zero
          DLOG("WiFi: 3 falhas de rede seguidas, refazendo a conexao\n");
          netFails = 0; WiFi.disconnect(false); began = false; wasConn = false;
        }
      }
    } else if (fetchNow && src == 2) {
      fetchNow = false; didFetch = true; lastFetchAt = millis(); lastR = 0;
    }
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

// ---------------------------- Displays ----------------------------
class LGFX_Disp : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 _panel;
  lgfx::Bus_SPI      _bus;
public:
  LGFX_Disp(int cs, int rst) {
    {
      auto c = _bus.config();
      c.spi_host = SPI2_HOST;    // o único SPI livre do ESP32-C3
      c.spi_mode = 0;
      c.freq_write = SPI_FREQ_HZ;
      c.freq_read = 16000000;
      c.spi_3wire = true;
      c.use_lock = true;
      c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = PIN_SCK;
      c.pin_mosi = PIN_MOSI;
      c.pin_miso = -1;
      c.pin_dc = PIN_DC;
      _bus.config(c);
      _panel.setBus(&_bus);
    }
    {
      auto c = _panel.config();
      c.pin_cs = cs;
      c.pin_rst = rst;
      c.pin_busy = -1;
      c.panel_width = 240;
      c.panel_height = 240;
      c.offset_x = 0;
      c.offset_y = 0;
      c.offset_rotation = 0;
      c.readable = false;
      c.invert = PANEL_INVERT;
      c.rgb_order = PANEL_RGB_ORDER;
      c.dlen_16bit = false;
      c.bus_shared = true;       // dois displays no mesmo barramento
      _panel.config(c);
    }
    setPanel(&_panel);
  }
};
static LGFX_Disp lcdA(PIN_CS_A, PIN_RST);
static LGFX_Disp* lcdB = nullptr;                // só existe se o display 2 tem um CS próprio
static int8_t csB = -1;                          // o pino desse CS (o escolhido na página só vale depois de reiniciar)

// ===== DRAW_BEGIN =====
// Uma tela inteira tem 115 KB e não cabe na RAM livre do ESP32-C3. O desenho é feito em FAIXAS de 16 linhas (7,5 KB), e o resultado é igual ao de
// uma tela inteira. Com uma animação tocando entra um segundo buffer: enquanto o DMA envia uma faixa, o processador já monta a próxima no outro.
// Cada quadro é descrito por uma "cena" (fundo, anéis, barra, ícone e quatro textos). Comparando a cena nova com a que está à vista, só as
// linhas que mudaram são redesenhadas e enviadas.
#define SCR   240
#define BAND  16                                 // múltiplo da altura dos blocos JPEG (8 ou 16)
static uint16_t bandBuf[SCR * BAND] __attribute__((aligned(4)));
static uint16_t* bandPx[2] = {bandBuf, nullptr};  // RGB565 com os dois bytes trocados (a ordem em que vão para o display). O 2º só existe durante as animações
static lgfx::LGFX_Sprite band[2];                // os mesmos buffers, para as funções de desenho da biblioteca
static uint8_t bandNow = 0;
static void bandDouble(bool want) {              // só entre um quadro e outro, com o DMA parado
  if (want == (bandPx[1] != nullptr)) return;
  if (want) {
    if (heap_caps_get_largest_free_block(MALLOC_CAP_DMA) < 40000) return;           // deixa folga para a conexão segura com o TikTok
    bandPx[1] = (uint16_t*)heap_caps_malloc(sizeof bandBuf, MALLOC_CAP_DMA);
    if (bandPx[1]) band[1].setBuffer(bandPx[1], SCR, BAND, 16);
  } else { heap_caps_free(bandPx[1]); bandPx[1] = nullptr; bandNow = 0; }
}

static uint8_t briLut[256];
static void briUpdate() {
  static int last = -1;
  if (last == cfg.bri) return;
  last = cfg.bri;
  for (int i = 0; i < 256; i++) briLut[i] = (uint8_t)(i * cfg.bri / 100);
}
// Aplica o brilho de software e devolve a cor no tipo que a biblioteca entende sem ambiguidade.
static inline lgfx::rgb888_t C(uint32_t rgb) {
  return lgfx::rgb888_t(briLut[(rgb >> 16) & 255], briLut[(rgb >> 8) & 255], briLut[rgb & 255]);
}
static inline uint16_t pack565(uint32_t r, uint32_t g, uint32_t b) {              // já com os bytes trocados
  return (uint16_t)((r & 0xF8) | (g >> 5) | ((((g << 3) & 0xE0) | (b >> 3)) << 8));
}
static inline uint16_t C16(uint32_t rgb) { return pack565(briLut[(rgb >> 16) & 255], briLut[(rgb >> 8) & 255], briLut[rgb & 255]); }
static inline uint32_t lerpRgb(uint32_t a, uint32_t b, int t /*0..256*/) {
  int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255;
  int br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
  return (uint32_t)(((ar + ((br - ar) * t >> 8)) << 16) | ((ag + ((bg - ag) * t >> 8)) << 8) | (ab + ((bb - ab) * t >> 8)));
}

// ----- Cena -----
struct RingL { int16_t in, out; uint32_t col; };                                  // out 0 = não tem
struct BaseL { uint8_t bgm, bgi, bri, pad; uint32_t c1, c2, iv; RingL r[3]; };     // fundo, imagem de fundo e anéis fixos
struct BarL  { uint8_t on, full, bri, pad; int16_t in, out; uint32_t col; float a1; };                    // parte cheia da barra de meta
struct IconL { uint8_t kind, img, bri, pad; int16_t cx, cy, s, pad2; uint32_t col, iv; };                 // kind 1 = imagem
struct TextL { uint8_t on, f, sz, sh; int16_t x, y; float R; uint32_t col, shc; uint8_t bri, pad[3]; char s[40]; };
struct Scene { BaseL base; BarL bar; IconL icon; TextL t[4]; };                   // sempre zerada antes de preencher: é comparada com memcmp

// ----- Fundo -----
// O C3 não tem unidade de ponto flutuante: o degradê radial é feito só com inteiros. A distância ao centro muda no máximo ~2 níveis de um pixel
// para o outro, então basta acompanhar o nível atual e os seus limites, sem calcular nenhuma raiz quadrada.
// A cor vai com R, G e B separados num só número de 32 bits, e o pontilhado (que evita as faixas nos degradês escuros) é uma única soma.
static uint32_t gradLut[257];
static inline uint32_t gradAt(uint32_t k) { return (k * k * 225 + 255) / 256; }          // o nível k começa em r² = (k * 15/16)², com r em meios pixels
static void gradSetup(uint32_t c1, uint32_t c2) {
  static uint32_t k1 = 0, k2 = 0; static int kb = -1;
  if (kb == cfg.bri && k1 == c1 && k2 == c2) return;
  k1 = c1; k2 = c2; kb = cfg.bri;
  for (int i = 0; i <= 256; i++) {
    uint32_t c = lerpRgb(c1, c2, i), r = briLut[(c >> 16) & 255], g = briLut[(c >> 8) & 255], b = briLut[c & 255];
    if (r > 248) r = 248;                        // assim a soma do pontilhado nunca passa de 255
    if (g > 252) g = 252;
    if (b > 248) b = 248;
    gradLut[i] = (r << 20) | (g << 10) | b;
  }
}
static void bgRows(uint16_t* p, int y0, int n, const BaseL& s) {
  if (s.bgm == 0) {
    uint16_t c = C16(s.c1);
    uint32_t cc = ((uint32_t)c << 16) | c;
    uint32_t* q = (uint32_t*)p;
    for (int i = 0; i < SCR * n / 2; i++) q[i] = cc;
    return;
  }
  gradSetup(s.c1, s.c2);
  static const uint8_t B[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  for (int y = y0; y < y0 + n; y++) {
    uint32_t D[4];
    for (int i = 0; i < 4; i++) { uint32_t t = B[y & 3][i]; D[i] = ((t >> 1) << 20) | ((t >> 2) << 10) | (t >> 1); }
    int dx = -239, dy = 2 * y - 239, t = 256;
    uint32_t r2 = (uint32_t)(dx * dx + dy * dy), lo = gradAt(256), hi = 0xFFFFFFFFu;             // o nível atual vale de lo até hi
    for (int x = 0; x < SCR; x++) {
      switch (s.bgm) {
        case 1: t = y * 256 / 239; break;                          // vertical
        case 2: t = x * 256 / 239; break;                          // horizontal
        case 3: t = (x + y) * 256 / 478; break;                    // diagonal
        default:                                                   // radial: cor 1 no centro, cor 2 nas bordas
          while (r2 >= hi) { t++; lo = hi; hi = t < 256 ? gradAt(t + 1) : 0xFFFFFFFFu; }
          while (r2 < lo) { t--; hi = lo; lo = gradAt(t); }
          r2 += (uint32_t)(4 * dx + 4); dx += 2;
      }
      uint32_t v = gradLut[t] + D[x & 3];
      *p++ = pack565((v >> 20) & 255, (v >> 10) & 255, v & 255);
    }
  }
}
// Trecho visível de uma imagem, lido linha por linha da flash
static void imgRows(uint16_t* buf, int by, int n, int slot, int x0, int y0) {
  if (!imgHas(slot)) return;
  const int w = imgW(slot), h = imgH(slot), xa = x0 < 0 ? -x0 : 0, xb = x0 + w > SCR ? SCR - x0 : w;       // parte visível
  if (xb <= xa) return;
  uint16_t row[SCR];
  for (int y = by > y0 ? by : y0; y < by + n && y < y0 + h; y++) {
    medRead(MED_IMG(slot), ((uint32_t)(y - y0) * w + xa) * 2, row, (uint32_t)(xb - xa) * 2);
    uint16_t* out = buf + (y - by) * SCR + x0 + xa;
    for (int x = 0; x < xb - xa; x++) {
      uint16_t p = row[x];
      if (p == IMG_KEY) continue;
      if (cfg.bri < 100) {
        int r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
        out[x] = pack565(briLut[(r << 3) | (r >> 2)], briLut[(g << 2) | (g >> 4)], briLut[(b << 3) | (b >> 2)]);
      } else out[x] = (uint16_t)((p << 8) | (p >> 8));
    }
  }
}
static uint32_t isqrt32(uint32_t v) {
  uint32_t r = 0;
  for (uint32_t b = 1UL << 30; b; b >>= 2) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; }
  return r;
}
static void ringRows(uint16_t* buf, int by, int n, int in, int out, uint32_t rgb) {      // anel completo, centro em (120, 120), só com inteiros
  if (out <= in) return;
  const uint16_t c = C16(rgb);
  const int32_t O = out * (out + 1), I = in * (in - 1);
  for (int i = 0; i < n; i++) {
    int32_t dy = by + i - 120, y2 = dy * dy;
    if (O - y2 <= 0) continue;
    int xo = (int)isqrt32((uint32_t)(O - y2 - 1)), xi = I - y2 > 0 ? (int)isqrt32((uint32_t)(I - y2 - 1)) + 1 : 0;       // xi <= |x| <= xo
    uint16_t* p = buf + i * SCR + 120;
    for (int x = xi > 0 ? xi : 1; x <= xo; x++) { if (x < 120) p[x] = c; if (x <= 120) p[-x] = c; }
    if (xi == 0) p[0] = c;
  }
}
// ----- Ícones -----
static void drawIconVector(lgfx::LGFX_Sprite& g, int by, int kind, int cx, int cy0, int s, uint32_t col) {
  auto c = C(col);
  const int cy = cy0 - by;
  switch (kind) {
    case 2: {   // nota musical genérica
      int hr = s * 17 / 100; if (hr < 2) hr = 2;
      int hx = cx - s * 12 / 100, hy = cy + s * 30 / 100;
      int sx = hx + hr - 1, top = cy - s * 40 / 100;
      int sw = s * 8 / 100; if (sw < 2) sw = 2;
      g.fillCircle(hx, hy, hr, c);
      g.fillRect(sx - sw + 1, top, sw, hy - top, c);
      g.fillTriangle(sx, top, sx + s * 36 / 100, top + s * 18 / 100, sx, top + s * 30 / 100, c);
      break;
    }
    case 3: {   // coração
      int r = s * 25 / 100; if (r < 2) r = 2;
      g.fillCircle(cx - r * 95 / 100, cy - r * 35 / 100, r, c);
      g.fillCircle(cx + r * 95 / 100, cy - r * 35 / 100, r, c);
      g.fillTriangle(cx - r * 188 / 100, cy + r * 5 / 100, cx + r * 188 / 100, cy + r * 5 / 100, cx, cy + r * 190 / 100, c);
      break;
    }
    case 4: {   // estrela
      static float ux[10], uy[10];
      static bool rdy = false;
      if (!rdy) { rdy = true; for (int i = 0; i < 10; i++) { float a = -M_PI / 2 + i * M_PI / 5; ux[i] = cosf(a); uy[i] = sinf(a); } }
      float R = s * 0.5f, r = R * 0.42f;
      int px[10], py[10];
      for (int i = 0; i < 10; i++) { float rr = (i & 1) ? r : R; px[i] = (int)(cx + ux[i] * rr); py[i] = (int)(cy0 + uy[i] * rr) - by; }
      for (int i = 0; i < 10; i++) { int j = (i + 1) % 10; g.fillTriangle(cx, cy, px[i], py[i], px[j], py[j], c); }
      break;
    }
    case 5: {   // pessoa
      g.fillCircle(cx, cy - s * 22 / 100, s * 18 / 100, c);
      g.fillArc(cx, cy + s * 48 / 100, 0, s * 38 / 100, 180, 360, c);
      break;
    }
    case 6: {   // diamante (gema lapidada)
      int tw = s * 30 / 100, hw = s * 50 / 100, ty = cy - s * 28 / 100, gy = cy - s * 6 / 100, bot = cy + s * 46 / 100;
      g.fillTriangle(cx - tw, ty, cx + tw, ty, cx - hw, gy, c);                 // coroa (trapézio)
      g.fillTriangle(cx + tw, ty, cx + hw, gy, cx - hw, gy, c);
      g.fillTriangle(cx - hw, gy, cx + hw, gy, cx, bot, c);                     // pavilhão
      uint32_t dk = ((((col >> 16) & 0xFF) * 6 / 10) << 16) | ((((col >> 8) & 0xFF) * 6 / 10) << 8) | ((col & 0xFF) * 6 / 10);
      auto d = C(dk);                                                           // facetas mais escuras
      g.drawLine(cx - hw, gy, cx + hw, gy, d);
      g.drawLine(cx - tw, ty, cx - tw / 2, gy, d);
      g.drawLine(cx + tw, ty, cx + tw / 2, gy, d);
      g.drawLine(cx - tw / 2, gy, cx, bot, d);
      g.drawLine(cx + tw / 2, gy, cx, bot, d);
      break;
    }
  }
}
static void iconSpan(const IconL& k, int& y0, int& y1) {                          // linhas que o ícone ocupa
  if (!k.kind) { y0 = y1 = 0; return; }
  if (k.kind == 1) { y0 = k.cy - imgH(k.img) / 2; y1 = y0 + imgH(k.img); return; }
  y0 = k.cy - k.s * 52 / 100 - 2; y1 = k.cy + k.s * 52 / 100 + 3;
}

// ----- Textos -----
// Desenhar letras ampliadas é a parte mais lenta. Cada texto é desenhado UMA vez numa máscara de 1 bit por pixel (1 a 2 KB) e, a partir daí,
// só copiado para as faixas, na cor da letra e na da sombra. Durante a contagem, só a máscara do número é refeita.
struct Mask { TextL key; bool ok; int16_t x, y, w, h; uint8_t* bits; };           // w é múltiplo de 8
static Mask mask[2][4];
static void textStyle(lgfx::LGFX_Sprite& g, const TextL& t) {                      // fonte e tamanho (reduzido se o texto não couber no círculo)
  g.setFont(FONTS[t.f]);
  float sc = t.sz / 10.0f;
  g.setTextSize(sc);
  g.setTextDatum(lgfx::middle_center);
  float ay = fabsf((float)t.y) + g.fontHeight() / 2.0f;
  float chord = (ay < t.R - 4.0f) ? 2.0f * sqrtf(t.R * t.R - ay * ay) : 40.0f;
  int w = g.textWidth(t.s);
  if (w > chord && w > 0) { sc *= chord / w; g.setTextSize(sc); }
}
static bool maskSame(const TextL& a, const TextL& b) { return a.on == b.on && a.f == b.f && a.sz == b.sz && a.x == b.x && a.y == b.y && a.R == b.R && strcmp(a.s, b.s) == 0; }
static void maskMake(Mask& m, const TextL& t) {
  if (m.ok && maskSame(m.key, t)) { m.key = t; return; }
  if (m.bits) { free(m.bits); m.bits = nullptr; }
  m.key = t; m.ok = true; m.x = m.y = m.w = m.h = 0;
  if (!t.on) return;
  lgfx::LGFX_Sprite g;
  g.setPsram(false);
  g.setColorDepth(lgfx::grayscale_1bit);
  textStyle(g, t);
  const int fh = g.fontHeight(), tw = g.textWidth(t.s), px = 120 + t.x, py = 120 + t.y;
  int x0 = px - tw / 2 - fh / 3 - 4, x1 = px + tw / 2 + fh / 3 + 5, y0 = py - fh / 2 - fh / 4 - 2, y1 = py + fh / 2 + fh / 4 + 3;      // com folga: algumas letras passam da caixa
  if (x0 < -2) x0 = -2;                                                             // -2: a sombra é a mesma máscara, 2 pixels para baixo e para a direita
  if (y0 < -2) y0 = -2;
  if (x1 > SCR) x1 = SCR;
  if (y1 > SCR) y1 = SCR;
  if (x1 <= x0 || y1 <= y0) return;
  const int rb = (x1 - x0 + 7) / 8, h = y1 - y0;
  if (!g.createSprite(rb * 8, h)) { m.ok = false; return; }                        // sem memória: o texto é desenhado direto nas faixas
  g.setTextColor(lgfx::rgb888_t(255, 255, 255));
  g.drawString(t.s, px - x0, py - y0);
  const uint8_t* src = (const uint8_t*)g.getBuffer();
  int ya = h, yb = -1, ba = rb, bb = -1;                                            // recorta só a parte usada
  for (int y = 0; y < h; y++) for (int b = 0; b < rb; b++) if (src[y * rb + b]) { if (y < ya) ya = y; yb = y; if (b < ba) ba = b; if (b > bb) bb = b; }
  if (yb >= 0) {
    const int nb = bb - ba + 1, nh = yb - ya + 1;
    m.bits = (uint8_t*)malloc((size_t)nb * nh);
    if (m.bits) {
      for (int y = 0; y < nh; y++) memcpy(m.bits + y * nb, src + (ya + y) * rb + ba, nb);
      m.x = (int16_t)(x0 + ba * 8); m.y = (int16_t)(y0 + ya); m.w = (int16_t)(nb * 8); m.h = (int16_t)nh;
    } else m.ok = false;
  }
  g.deleteSprite();
}
static void maskBlit(uint16_t* buf, int by, int n, const Mask& m, int off, uint16_t col) {
  const int nb = m.w / 8, ya = m.y + off, x0 = m.x + off;
  for (int y = by > ya ? by : ya; y < by + n && y < ya + m.h; y++) {
    const uint8_t* s = m.bits + (y - ya) * nb;
    uint16_t* o = buf + (y - by) * SCR + x0;
    for (int b = 0; b < nb; b++, o += 8) {
      uint32_t v = s[b];
      while (v) { int k = __builtin_clz(v) - 24; if ((unsigned)(x0 + b * 8 + k) < SCR) o[k] = col; v &= ~(0x80u >> k); }
    }
  }
}
static void textRows(int by, int n, const Mask& m) {
  const TextL& t = m.key;
  if (!t.on) return;
  if (m.ok) {
    if (!m.bits) return;
    uint16_t* buf = bandPx[bandNow];
    if (t.sh) maskBlit(buf, by, n, m, 2, C16(t.shc));
    maskBlit(buf, by, n, m, 0, C16(t.col));
    return;
  }
  lgfx::LGFX_Sprite& g = band[bandNow];                                             // reserva, quando faltou memória para a máscara
  textStyle(g, t);
  if (t.sh) { g.setTextColor(C(t.shc)); g.drawString(t.s, 122 + t.x, 122 + t.y - by); }
  g.setTextColor(C(t.col));
  g.drawString(t.s, 120 + t.x, 120 + t.y - by);
}

// ----- Montagem de uma faixa -----
static void bandOver(const Scene& s, int idx, int by, int n) {                     // tudo o que fica por cima do fundo
  uint16_t* buf = bandPx[bandNow];
  lgfx::LGFX_Sprite& g = band[bandNow];
  for (int i = 0; i < 3; i++) if (s.base.r[i].out) ringRows(buf, by, n, s.base.r[i].in, s.base.r[i].out, s.base.r[i].col);
  if (s.bar.on) {
    if (s.bar.full) ringRows(buf, by, n, s.bar.in, s.bar.out, s.bar.col);
    else {
      auto c = C(s.bar.col);
      if (s.bar.a1 <= 360.0f) { if (by <= 120) g.fillArc(120, 120 - by, s.bar.in, s.bar.out, 270, s.bar.a1, c); }
      else { if (by <= 120) g.fillArc(120, 120 - by, s.bar.in, s.bar.out, 270, 360, c); g.fillArc(120, 120 - by, s.bar.in, s.bar.out, 0, s.bar.a1 - 360.0f, c); }
    }
  }
  if (s.icon.kind) {
    int y0, y1;
    iconSpan(s.icon, y0, y1);
    if (y0 < by + n && y1 > by) {
      if (s.icon.kind == 1) imgRows(buf, by, n, s.icon.img, s.icon.cx - imgW(s.icon.img) / 2, y0);
      else drawIconVector(g, by, s.icon.kind, s.icon.cx, s.icon.cy, s.icon.s, s.icon.col);
    }
  }
  for (int i = 0; i < 4; i++) textRows(by, n, mask[idx][i]);
}
static void bandBase(const Scene& s, int by, int n) {
  bgRows(bandPx[bandNow], by, n, s.base);
  if (s.base.bgi && imgHas(s.base.bgi)) imgRows(bandPx[bandNow], by, n, s.base.bgi, (SCR - imgW(s.base.bgi)) / 2, (SCR - imgH(s.base.bgi)) / 2);
}
static void bandPush(LGFX_Disp* d, int by, int n) {                                // manda a faixa por DMA e passa para o outro buffer (se houver só um, espera)
  d->pushImageDMA(0, by, SCR, n, (const lgfx::swap565_t*)bandPx[bandNow]);
  if (bandPx[1]) bandNow ^= 1; else d->waitDMA();
}

// ===== JPG_BEGIN =====
#pragma GCC push_options
#pragma GCC optimize("O2")                         // aqui a velocidade vale mais que o tamanho
// ----- Decodificador JPEG para o ESP32-C3 -----
// O da LovyanGFX serve para qualquer placa, e por isso passa cada pixel por três formatos. Este faz só o que as animações precisam, com o mesmo
// resultado, pixel por pixel, em cerca de metade do tempo:
//   - lê os dados direto da flash mapeada, 32 bits por vez, e resolve quase todos os códigos de Huffman com uma consulta de tabela;
//   - a transformada (IDCT) pula as linhas e colunas que só têm zeros, que são a maioria;
//   - cada pixel sai de YCbCr direto para o formato do display, já com o brilho aplicado.
// Aceita JPEG "baseline" de 240x240, colorido (4:4:4, 4:2:2 ou 4:2:0) ou em tons de cinza. É o que a página gera.
namespace jpg {                                       // num "namespace" a Arduino IDE não cria protótipos (ela se atrapalha com os templates)
struct JpgHuff { uint16_t fast[256]; uint32_t lim[17]; int16_t delta[17]; uint8_t sym[256]; };      // fast: tamanho << 8 | símbolo (0 = código com mais de 8 bits)
struct JpgIn   { const uint8_t *p, *e, *p2, *e2; uint32_t acc; int n, over; uint8_t mark; };        // dois trechos, porque a arrumação da flash pode ter partido o item
struct JpgMem  { JpgHuff h[2][2]; int32_t qt[2][64]; int32_t tmp[64]; int16_t mcu[6 * 64]; uint16_t R[256], G[256], B[256]; };
static JpgMem* jpgMem = nullptr;                      // só existe enquanto há animação (6,5 KB)

static const uint8_t JPG_ZIG[64] = { 0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5, 12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,
  35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51, 58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63 };
#define JF(a) (uint16_t)((a) * 8192)
static const uint16_t JPG_AAN[64] = {                 // fatores do algoritmo de Arai, já embutidos na tabela de quantização
  JF(1.00000), JF(1.38704), JF(1.30656), JF(1.17588), JF(1.00000), JF(0.78570), JF(0.54120), JF(0.27590), JF(1.38704), JF(1.92388), JF(1.81226), JF(1.63099), JF(1.38704), JF(1.08979), JF(0.75066), JF(0.38268),
  JF(1.30656), JF(1.81226), JF(1.70711), JF(1.53636), JF(1.30656), JF(1.02656), JF(0.70711), JF(0.36048), JF(1.17588), JF(1.63099), JF(1.53636), JF(1.38268), JF(1.17588), JF(0.92388), JF(0.63638), JF(0.32442),
  JF(1.00000), JF(1.38704), JF(1.30656), JF(1.17588), JF(1.00000), JF(0.78570), JF(0.54120), JF(0.27590), JF(0.78570), JF(1.08979), JF(1.02656), JF(0.92388), JF(0.78570), JF(0.61732), JF(0.42522), JF(0.21677),
  JF(0.54120), JF(0.75066), JF(0.70711), JF(0.63638), JF(0.54120), JF(0.42522), JF(0.29290), JF(0.14932), JF(0.27590), JF(0.38268), JF(0.36048), JF(0.32442), JF(0.27590), JF(0.21678), JF(0.14932), JF(0.07612) };
#undef JF
static const int8_t JPG_BAYER[16] = { 0, 4, 1, 5, -2, 2, -1, 3, 1, 5, 0, 4, -1, 3, -2, 2 };      // pontilhado leve: disfarça os degraus de cor do RGB565

static inline int jpgByte(JpgIn& b) {
  if (b.p == b.e) {
    if (b.p2 == b.e2) return -1;
    b.p = b.p2; b.e = b.e2; b.p2 = b.e2;
  }
  return *b.p++;
}
static __attribute__((noinline)) void jpgFill(JpgIn& b) {                          // deixa pelo menos 25 bits prontos em acc (alinhados à esquerda)
  while (b.n <= 24) {
    int c = b.mark ? -1 : jpgByte(b);
    if (c < 0 && !b.mark) b.mark = 0xD9;                                           // acabaram os dados
    if (c == 0xFF) {
      int m = jpgByte(b);
      while (m == 0xFF) m = jpgByte(b);
      if (m) { b.mark = m < 0 ? 0xD9 : (uint8_t)m; c = -1; }                       // achou um marcador: daqui em diante só zeros
    }
    if (c > 0) b.acc |= (uint32_t)c << (24 - b.n);
    else if (c < 0) b.over += 8;                                                   // bits inventados: se forem usados, o quadro está cortado
    b.n += 8;
  }
}
static inline int jpgSym(JpgIn& b, const JpgHuff& h) {
  if (b.n < 16) jpgFill(b);
  uint32_t f = h.fast[b.acc >> 24];
  if (f) { int l = (int)(f >> 8); b.acc <<= l; b.n -= l; return (int)(f & 255); }
  uint32_t v = b.acc >> 16;
  for (int l = 9; l <= 16; l++)
    if (v < h.lim[l]) { b.acc <<= l; b.n -= l; return h.sym[((int)(v >> (16 - l)) + h.delta[l]) & 255]; }
  return -1;
}
static inline int jpgBits(JpgIn& b, int s) {                                       // s bits (1 a 15), com sinal no jeito do JPEG
  if (b.n < s) jpgFill(b);
  int v = (int)(b.acc >> (32 - s));
  b.acc <<= s; b.n -= s;
  return v >> (s - 1) ? v : v - (1 << s) + 1;
}
static bool jpgHuffMake(JpgHuff& h, const uint8_t* cnt, const uint8_t* sym, int total) {
  memcpy(h.sym, sym, (size_t)total);
  memset(h.fast, 0, sizeof h.fast);
  uint32_t code = 0;
  int k = 0;
  h.lim[0] = 0; h.delta[0] = 0;
  for (int l = 1; l <= 16; l++) {
    int n = cnt[l - 1];
    h.delta[l] = (int16_t)(k - (int)code);
    if (code + (uint32_t)n > (1u << l)) return false;                              // mais códigos do que cabem nesse tamanho
    if (l <= 8) for (int i = 0; i < n; i++) {
      uint32_t at = (code + (uint32_t)i) << (8 - l);
      for (uint32_t j = 0; j < (1u << (8 - l)); j++) h.fast[at + j] = (uint16_t)((l << 8) | sym[k + i]);
    }
    k += n; code += (uint32_t)n;
    h.lim[l] = code << (16 - l);
    code <<= 1;
  }
  return true;
}
// Transformada de Arai, como a da LovyanGFX. "cols" = colunas com algum coeficiente fora da primeira linha; "all" = colunas com qualquer coeficiente; LO = só
// as 4 primeiras linhas (ou colunas) têm valores, e as contas com as outras somem.
static inline int32_t jpgMul(int32_t a, uint32_t k) { return (int32_t)((uint32_t)a * k) >> 8; }
template <bool LO> static inline void jpgCol(int32_t* s) {
  const uint32_t M13 = 362, M2 = 277, M4 = 668, M5 = 473;                          // raiz de 2, 1,08239, 2,61313 e 1,84776, vezes 256
  int32_t v4 = LO ? 0 : s[56], v5 = s[8], v6 = LO ? 0 : s[40], v7 = s[24];
  int32_t t10 = v5 - v4, t11 = v5 + v4, t12 = v6 - v7;
  v7 += v6;
  v5 = jpgMul(t11 - v7, M13);
  int32_t t13 = jpgMul(t10 + t12, M5);
  v6 = t13 - ((jpgMul(t12, M4)) + (v7 += t11));
  v4 = t13 - ((jpgMul(t10, M2)) + (v5 -= v6));
  int32_t v0 = s[0], v2 = LO ? 0 : s[32];
  t10 = v0 + v2; t12 = v0 - v2;
  int32_t v1 = s[16], v3 = LO ? 0 : s[48];
  t11 = jpgMul(v1 - v3, M13);
  v3 += v1; t11 -= v3;
  v0 = t10 + v3; v3 = t10 - v3; v1 = t12 + t11; v2 = t12 - t11;
  s[0] = v0 + v7; s[56] = v0 - v7; s[8] = v1 + v6; s[48] = v1 - v6; s[16] = v2 + v5; s[40] = v2 - v5; s[24] = v3 + v4; s[32] = v3 - v4;
}
template <bool LO> static inline void jpgRow(const int32_t* s, int16_t* d) {
  const uint32_t M13 = 362, M2 = 277, M4 = 668, M5 = 473;                          // raiz de 2, 1,08239, 2,61313 e 1,84776, vezes 256
  int32_t v4 = s[1], v5 = LO ? v4 : s[7] + v4;
  v4 = v4 * 2 - v5;
  int32_t v6 = LO ? 0 : s[5], v7 = s[3] + v6;
  v6 = v6 * 2 - v7;
  v7 += v5;
  v5 = v5 * 2 - v7;
  int32_t t13 = jpgMul(v4 + v6, M5);
  v6 = (jpgMul(v6, M4)) + v7;
  v6 = t13 - v6;
  v5 = (jpgMul(v5, M13)) - v6;
  v4 = (jpgMul(v4, M2)) + v5;
  v4 = t13 - v4;
  int32_t v0 = s[0] + (128 << 8), v2 = LO ? 0 : s[4];
  int32_t t10 = v0 + v2, t12 = v0 - v2;
  int32_t v1 = s[2], v3 = LO ? v1 : s[6] + v1;
  int32_t t11 = (jpgMul(v1 * 2 - v3, M13)) - v3;
  v0 = t10 + v3; v3 = t10 - v3; v1 = t12 + t11; v2 = t12 - t11;
  d[0] = (int16_t)((v0 + v7) >> 8); d[7] = (int16_t)((v0 - v7) >> 8); d[1] = (int16_t)((v1 + v6) >> 8); d[6] = (int16_t)((v1 - v6) >> 8);
  d[2] = (int16_t)((v2 + v5) >> 8); d[5] = (int16_t)((v2 - v5) >> 8); d[3] = (int16_t)((v3 + v4) >> 8); d[4] = (int16_t)((v3 - v4) >> 8);
}
static __attribute__((noinline)) void jpgIdct(int32_t* s, int16_t* d, uint32_t cols, uint32_t all, bool loRows) {
  for (int i = 0; i < 8; i++) {
    if (!(all >> i & 1)) continue;                                                 // coluna toda em zero: continua em zero
    if (!(cols >> i & 1)) { int32_t v = s[i]; for (int k = 8; k < 64; k += 8) s[i + k] = v; }
    else if (loRows) jpgCol<true>(s + i);
    else jpgCol<false>(s + i);
  }
  if (!(all & 0xFE)) for (int i = 0; i < 8; i++, s += 8, d += 8) { int16_t v = (int16_t)((s[0] + (128 << 8)) >> 8); for (int k = 0; k < 8; k++) d[k] = v; }
  else if (!(all & 0xF0)) for (int i = 0; i < 8; i++, s += 8, d += 8) jpgRow<true>(s, d);
  else for (int i = 0; i < 8; i++, s += 8, d += 8) jpgRow<false>(s, d);
}
static __attribute__((noinline)) bool jpgBlock(JpgIn& b, JpgMem& m, int id, const int32_t* q, int32_t& dc, int16_t* out) {      // um bloco de 8x8
  int s = jpgSym(b, m.h[id][0]);
  if (s < 0 || s > 15) return false;
  if (s) dc += jpgBits(b, s);
  int32_t* t = m.tmp;
  const JpgHuff& h = m.h[id][1];
  uint32_t cols = 0, all = 0, seen = 0;
  for (int i = 1; i < 64; i++) {
    s = jpgSym(b, h);
    if (s <= 0) { if (s < 0) return false; break; }                                // 0 = fim do bloco
    i += s >> 4;
    if (s &= 15) {
      if (i >= 64) return false;
      if (!all) { memset(t, 0, 64 * sizeof(int32_t)); }
      int z = JPG_ZIG[i];
      t[z] = (int32_t)((uint32_t)jpgBits(b, s) * (uint32_t)q[z]) >> 8;
      all |= 1u << (z & 7); seen |= (uint32_t)z;
      if (z > 7) cols |= 1u << (z & 7);
    }
  }
  int32_t d0 = (int32_t)((uint32_t)dc * (uint32_t)q[0]) >> 8;
  if (!all) {                                                                      // bloco liso
    uint32_t v = (uint16_t)((d0 >> 8) + 128);
    v |= v << 16;
    uint32_t* o = (uint32_t*)out;
    for (int i = 0; i < 32; i += 4) { o[i] = v; o[i + 1] = v; o[i + 2] = v; o[i + 3] = v; }
    return true;
  }
  t[0] = d0;
  jpgIdct(t, out, cols, all | 1, !(seen & 32));
  return true;
}
static inline uint16_t jpgPix(const JpgMem& m, int y, int rr, int gg, int bb) {
  int r = y + rr, g = y - gg, b = y + bb;
  if ((uint32_t)(r | g | b) > 255) { r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; b = b < 0 ? 0 : b > 255 ? 255 : b; }
  return (uint16_t)(m.R[r] | m.G[g] | m.B[b]);
}
// Um MCU (8x8, 16x8 ou 16x16 pixels) pronto no buffer da faixa
static __attribute__((noinline)) void jpgPut(const JpgMem& m, uint16_t* o, int hx, int hy, bool gray) {
  const int16_t* cb0 = m.mcu + hx * hy * 64;
  for (int iy = 0; iy < hy * 8; iy++, o += SCR) {
    const int8_t* by = JPG_BAYER + (iy & 3) * 4;
    const int16_t* y = m.mcu + ((iy & 8) + iy) * 8;
    const int16_t* c = cb0 + (iy >> (hy - 1)) * 8;
    if (gray) {
      for (int bx = 0; bx < hx; bx++, y += 64) for (int x = 0; x < 8; x++) o[bx * 8 + x] = jpgPix(m, y[x] + by[x & 3], 0, 0, 0);
      continue;
    }
    uint16_t* p = o;
    if (hx == 1) {
      for (int x = 0; x < 8; x++) {
        int cb = c[x] - 128, cr = c[x + 64] - 128;
        *p++ = jpgPix(m, y[x] + by[x & 3], 358 * cr >> 8, (88 * cb + 182 * cr) >> 8, 453 * cb >> 8);
      }
    } else for (int bx = 0; bx < 2; bx++, y += 64) {                               // cada par de cor vale para dois pixels
      for (int x = 0; x < 8; x += 2, c++) {
        int cb = c[0] - 128, cr = c[64] - 128, rr = 358 * cr >> 8, gg = (88 * cb + 182 * cr) >> 8, bb = 453 * cb >> 8;
        p[0] = jpgPix(m, y[x] + by[x & 3], rr, gg, bb);
        p[1] = jpgPix(m, y[x + 1] + by[(x & 3) + 1], rr, gg, bb);
        p += 2;
      }
    }
  }
}
// Decodifica o quadro. "flush" é chamada a cada faixa de BAND linhas completa; "row" devolve onde fica o começo da faixa atual.
template <class Row, class Flush> static bool jpgDecode(JpgIn& b, JpgMem& m, Row row, Flush flush) {
  auto u8 = [&]() { return jpgByte(b); };
  auto u16 = [&]() { int h = jpgByte(b), l = jpgByte(b); return (h < 0 || l < 0) ? -1 : (h << 8 | l); };
  int comps = 0, hx = 1, hy = 1, rst = 0, qid[3] = {}, haveQ = 0, haveH = 0;
  uint8_t qslot[4] = {255, 255, 255, 255};
  if (u16() != 0xFFD8) return false;
  for (bool sos = false; !sos;) {
    if (u8() != 0xFF) return false;
    int k = u8();
    while (k == 0xFF) k = u8();
    int len = u16() - 2;
    if (k < 0 || len < 0) return false;
    if (k == 0xC0) {
      int prec = u8(), h = u16(), w = u16();
      comps = u8();
      if (prec != 8 || h != SCR || w != SCR || (comps != 1 && comps != 3) || len != 6 + comps * 3) return false;
      for (int i = 0; i < comps; i++) {
        u8();
        int f = u8(), q = u8();
        if (i == 0) { if (f != 0x11 && f != 0x21 && f != 0x22) return false; hx = f >> 4; hy = f & 15; }
        else if (f != 0x11) return false;
        if (q < 0 || q > 3) return false;
        qid[i] = q;
      }
    } else if (k == 0xDB) {
      for (; len >= 65; len -= 65) {
        int id = u8();
        if (id < 0 || id > 3) return false;
        if (qslot[id] == 255) { if (haveQ == 2) return false; qslot[id] = (uint8_t)haveQ++; }
        int32_t* q = m.qt[qslot[id]];
        for (int i = 0; i < 64; i++) { int v = u8(); if (v < 0) return false; int z = JPG_ZIG[i]; q[z] = v * JPG_AAN[z]; }
      }
      if (len) return false;
    } else if (k == 0xC4) {
      while (len >= 17) {
        int id = u8(), total = 0;
        uint8_t cnt[16];
        uint8_t* sym = (uint8_t*)m.tmp;
        if (id < 0 || (id & 0xEE)) return false;
        for (int i = 0; i < 16; i++) { int v = u8(); if (v < 0) return false; cnt[i] = (uint8_t)v; total += v; }
        if (total > 256 || total > len - 17) return false;
        for (int i = 0; i < total; i++) { int v = u8(); if (v < 0) return false; sym[i] = (uint8_t)v; }
        if (!jpgHuffMake(m.h[id & 1][id >> 4], cnt, sym, total)) return false;
        haveH |= 1 << ((id & 1) * 2 + (id >> 4));
        len -= 17 + total;
      }
      if (len) return false;
    } else if (k == 0xDD) {
      rst = u16();
      if (len != 2 || rst < 0) return false;
    } else if (k == 0xDA) {
      if (!comps || u8() != comps || len != 4 + comps * 2) return false;
      for (int i = 0; i < comps; i++) {
        u8();
        if (u8() != (i ? 0x11 : 0x00) || qslot[qid[i]] == 255 || (haveH >> (i ? 2 : 0) & 3) != 3) return false;
      }
      u8(); u8(); u8();
      sos = true;
    } else if (k >= 0xC1 && k <= 0xCF) return false;                               // progressivo, aritmético...: não é baseline
    else while (len-- > 0) if (u8() < 0) return false;
  }
  for (int i = 0; i < 256; i++) {
    uint32_t v = briLut[i];
    m.R[i] = pack565(v, 0, 0); m.G[i] = pack565(0, v, 0); m.B[i] = pack565(0, 0, v);
  }
  int32_t dc[3] = {0, 0, 0};
  int left = rst, rk = 0;
  const int32_t* q[3] = {m.qt[qslot[qid[0]]], m.qt[qslot[qid[comps == 3 ? 1 : 0]]], m.qt[qslot[qid[comps == 3 ? 2 : 0]]]};
  for (int y = 0; y < SCR; y += hy * 8) {
    uint16_t* o = row() + (y & (BAND - 1)) * SCR;
    for (int x = 0; x < SCR; x += hx * 8) {
      if (rst && left-- == 0) {                                                    // ponto de reinício
        while (!b.mark) { b.n = 0; b.acc = 0; jpgFill(b); }
        if (b.mark != 0xD0 + (rk++ & 7)) return false;
        b.mark = 0; b.n = b.over = 0; b.acc = 0; dc[0] = dc[1] = dc[2] = 0; left = rst - 1;
      }
      int16_t* t = m.mcu;
      for (int k = 0; k < hx * hy; k++, t += 64) if (!jpgBlock(b, m, 0, q[0], dc[0], t)) return false;
      for (int k = 1; k < comps; k++, t += 64) if (!jpgBlock(b, m, 1, q[k], dc[k], t)) return false;
      if (b.over > b.n) return false;                                              // passou do fim dos dados
      jpgPut(m, o + x, hx, hy, comps == 1);
    }
    if (((y + hy * 8) & (BAND - 1)) == 0) flush();
  }
  return true;
}
}  // namespace jpg
using namespace jpg;
#pragma GCC pop_options
// ===== JPG_END =====
// ----- Quadros de animação -----
static void vidMemory(bool on) {                      // a memória das animações só fica ocupada enquanto há uma tocando
  if (on && !jpgMem) jpgMem = (JpgMem*)malloc(sizeof(JpgMem));
  if (!on && jpgMem) { free(jpgMem); jpgMem = nullptr; }
  bandDouble(on && !fetchBusy);
}
// O decodificador entrega a imagem em faixas, de cima para baixo. Quando uma faixa fica completa, os anéis, o ícone e os textos são desenhados
// por cima e ela já vai para o display: o quadro é decodificado uma vez só, sem precisar de memória para ele inteiro.
static uint32_t jpgUs = 0, jpgN = 0, jpgFail = 0;     // estatística (para o log)
static bool drawVideoFrame(LGFX_Disp* d, int idx, const Scene& s, VidPlay& v) {
  if (!jpgMem) return false;
  uint32_t t0 = micros();
  const int item = MED_VID(v.slot);
  JpgIn in = {};
  uint32_t n1 = medSpan(item, v.at, v.len, in.p);
  in.e = in.p + n1;
  uint32_t n2 = medSpan(item, v.at + n1, v.len - n1, in.p2);
  in.e2 = in.p2 + n2;
  int by = 0;
  bool ok = jpgDecode(in, *jpgMem, [&]() { return bandPx[bandNow]; }, [&]() { bandOver(s, idx, by, BAND); bandPush(d, by, BAND); by += BAND; });
  if (!ok && by == 0) { v.bad++; jpgFail++; return false; }
  for (; by < SCR; by += BAND) { bandBase(s, by, BAND); bandOver(s, idx, by, BAND); bandPush(d, by, BAND); }                        // quadro estragado: completa com o fundo normal
  v.bad = ok ? 0 : v.bad + 1;
  jpgUs += micros() - t0; jpgN++;
  if (!ok) jpgFail++;
  return true;
}

// ----- Envio só do que mudou -----
struct Front { bool ok; Scene s; int16_t y0[4], y1[4]; };                          // o que está à vista em cada display
static Front front[2];
static void frontInvalidate() { front[0].ok = front[1].ok = false; }
static uint32_t rowBits(int y0, int y1) {                                          // linhas [y0, y1) -> grupos de 8 linhas (30 bits)
  if (y0 < 0) y0 = 0;
  if (y1 > SCR) y1 = SCR;
  if (y1 <= y0) return 0;
  int a = y0 / 8, b = (y1 - 1) / 8;
  return ((2UL << b) - 1) & ~((1UL << a) - 1);
}
static uint32_t arcBits(const BarL& b, float a0, float a1) {                       // linhas por onde passa a ponta da barra entre dois ângulos
  int lo = SCR, hi = 0;
  for (float a = a0;; a += 2.0f) {
    if (a > a1) a = a1;
    float s = sinf(a * 0.01745329252f);
    int y = 120 + (int)(s * b.in), z = 120 + (int)(s * b.out);
    if (y > z) { int t = y; y = z; z = t; }
    if (y < lo) lo = y;
    if (z > hi) hi = z;
    if (a >= a1) break;
  }
  return rowBits(lo - 4, hi + 5);
}
#define ALL_ROWS 0x3FFFFFFFUL
static uint32_t dirtyRows(int idx, const Scene& s) {
  const Front& f = front[idx];
  if (!f.ok || memcmp(&f.s.base, &s.base, sizeof s.base) != 0) return ALL_ROWS;
  uint32_t m = 0;
  if (memcmp(&f.s.bar, &s.bar, sizeof s.bar) != 0) {
    const BarL &a = f.s.bar, &b = s.bar;
    if (a.on && b.on && !a.full && !b.full && a.in == b.in && a.out == b.out && a.col == b.col && a.bri == b.bri) m |= arcBits(b, a.a1 < b.a1 ? a.a1 : b.a1, a.a1 < b.a1 ? b.a1 : a.a1);
    else return ALL_ROWS;
  }
  if (memcmp(&f.s.icon, &s.icon, sizeof s.icon) != 0) {
    int y0, y1;
    iconSpan(f.s.icon, y0, y1);
    if (f.s.icon.kind == 1) return ALL_ROWS;                                        // a imagem antiga pode já não existir: não dá para saber a altura dela
    m |= rowBits(y0, y1);
    iconSpan(s.icon, y0, y1); m |= rowBits(y0, y1);
  }
  for (int i = 0; i < 4; i++) {
    if (memcmp(&f.s.t[i], &s.t[i], sizeof s.t[i]) == 0) continue;
    const Mask& k = mask[idx][i];
    if (!k.ok || f.y1[i] < 0) return ALL_ROWS;
    m |= rowBits(f.y0[i], f.y1[i]) | rowBits(k.y, k.h ? k.y + k.h + 2 : k.y);
  }
  return m;
}
// mirror: os dois displays recebem a mesma transmissão (os dois CS ativos ao mesmo tempo), então mostrar a mesma imagem nos dois custa o mesmo que em um só
static void drawScene(LGFX_Disp* d, int idx, bool mirror, const Scene& s, VidPlay* v) {
  for (int i = 0; i < 4; i++) maskMake(mask[idx][i], s.t[i]);
  const bool video = v && v->slot && v->len;
  uint32_t m = video ? ALL_ROWS : dirtyRows(idx, s);
  if (m) {
    if (mirror) lgfx::gpio_lo(csB);
    d->startWrite();
    if (!(video && drawVideoFrame(d, idx, s, *v))) {
      for (int y = 0; y < SCR;) {
        if (!(m >> (y / 8) & 1)) { y += 8; continue; }
        int n = 8;
        while (n < BAND && y + n < SCR && (m >> ((y + n) / 8) & 1)) n += 8;
        bandBase(s, y, n);
        bandOver(s, idx, y, n);
        bandPush(d, y, n);
        y += n;
      }
    }
    d->endWrite();                                                                  // espera o DMA terminar
    if (mirror) lgfx::gpio_hi(csB);
  }
  Front& f = front[idx];
  f.ok = !video;                                                                    // depois de um quadro de vídeo, a próxima tela parada é desenhada inteira
  f.s = s;
  for (int i = 0; i < 4; i++) { const Mask& k = mask[idx][i]; f.y0[i] = k.y; f.y1[i] = k.ok ? (int16_t)(k.h ? k.y + k.h + 2 : k.y) : (int16_t)-1; }
}

// ----- Da configuração para a cena -----
static bool dAnim = false;                            // a contagem de Diamantes está em andamento
static uint32_t dVal = 0;                             // número de Diamantes mostrado (conta de um valor ao outro, como os seguidores)
static void barRadii(const DispCfg& d, int& in, int& out) {
  int edge = 120;
  if (d.rg) edge -= d.rgw;
  if (d.rg2) edge -= 4;
  out = edge - 3; in = out - d.arw;
  if (in < 10) in = 10;
}
static void setRing(RingL& r, int in, int out, uint32_t col) { r.in = (int16_t)in; r.out = (int16_t)out; r.col = col; }
static void setText(TextL& o, const TxtCfg& t, const char* raw, float R, bool shadow, uint32_t shc) {
  if (!t.en || !raw[0]) return;
  o.f = t.f < NUM_FONTS ? t.f : 2;
  char plain[40];
  asciiFold(raw, plain, sizeof plain);
  if (NUMERIC_FONT(o.f)) {                         // essas fontes só têm dígitos e alguns símbolos
    size_t n = 0;
    for (size_t i = 0; plain[i] && n + 1 < sizeof o.s; i++) if ((plain[i] >= '0' && plain[i] <= '9') || plain[i] == '.' || plain[i] == ':' || plain[i] == '-') o.s[n++] = plain[i];
    o.s[n] = 0;
  } else strncpy(o.s, plain, sizeof o.s - 1);
  if (!o.s[0]) { o.f = 0; return; }
  o.on = 1; o.sz = t.s; o.x = t.x; o.y = t.y; o.R = R; o.col = t.c; o.bri = cfg.bri;
  if (shadow) { o.sh = 1; o.shc = shc; }
}
static void buildScene(Scene& s, const DispCfg& d, uint32_t value, bool have, bool showDia) {
  memset(&s, 0, sizeof s);
  if (showDia) { value = dAnim ? dVal : dia.v; have = true; }
  s.base.bgm = d.bgm; s.base.c1 = d.c1; s.base.c2 = d.bgm ? d.c2 : 0; s.base.bri = cfg.bri;
  if (d.bgi && imgHas(d.bgi)) { s.base.bgi = d.bgi; s.base.iv = imgVer; }
  int edge = 120;
  if (d.rg)  { setRing(s.base.r[0], edge - d.rgw, edge, d.rgc); edge -= d.rgw; }
  if (d.rg2) setRing(s.base.r[1], edge - 4, edge - 2, d.rg2c);
  int in = 120 - (d.rg ? d.rgw : 0) - (d.rg2 ? 4 : 0), out;
  if (d.ar) {
    barRadii(d, in, out);
    setRing(s.base.r[2], in, out, d.art);
    uint32_t goal = showDia ? dia.goal : d.arg;
    double p = have ? (double)value / (double)(goal ? goal : 1) : 0.0;
    if (p > 1.0) p = 1.0;
    if (p > 0.0) {
      s.bar.on = 1; s.bar.full = p >= 0.999; s.bar.in = (int16_t)in; s.bar.out = (int16_t)out; s.bar.col = d.arc; s.bar.bri = cfg.bri;
      s.bar.a1 = s.bar.full ? 0.0f : 270.0f + 360.0f * (float)p;
    }
  }
  if (d.ic == 1) { if (imgHas(d.ics)) { s.icon.kind = 1; s.icon.img = d.ics; s.icon.iv = imgVer; } }
  else if (d.ic >= 2) {
    bool gem = showDia && dia.ic;                                                   // no modo Diamantes o ícone vira o diamante
    s.icon.kind = gem ? 6 : d.ic; s.icon.s = d.icz; s.icon.col = gem && dia.uc ? dia.col : d.icc;
  }
  if (s.icon.kind) { s.icon.cx = 120 + d.icx; s.icon.cy = 120 + d.icy; s.icon.bri = cfg.bri; }

  char num[24], usr[32];
  if (have) fmtNumber(value, cfg.num, cfg.cmp, num, sizeof num); else strcpy(num, "---");
  snprintf(usr, sizeof usr, d.u.m == 0 ? "@%s" : "%s", cfg.user);
  if (!cfg.user[0]) usr[0] = 0;
  float R = (float)in - 3.0f;                                                       // raio livre para os textos: por dentro dos anéis e da barra
  if (R > 116.0f) R = 116.0f;
  if (R < 60.0f) R = 60.0f;
  TxtCfg nn = d.n;
  if (showDia && dia.uc) nn.c = dia.col;
  setText(s.t[0], nn, num, R, d.sh, d.shc);
  setText(s.t[1], d.l, showDia ? dia.lab : d.l.t, R, d.sh, d.shc);
  setText(s.t[2], d.u, usr, R, d.sh, d.shc);
  setText(s.t[3], d.t, d.t.t, R, d.sh, d.shc);
}

// ----- Aviso na tela (botões, atualização do firmware, modo seguro) -----
static char     noticeA[28] = "", noticeB[40] = "";
static uint32_t noticeUntil = 0;
static int      noticePct = -1;                       // 0 a 100: mostra um arco de progresso; -1: sem arco
static bool     noticeOn = false, scrOff = false;     // scrOff: telas apagadas pelo botão
static bool     needRender = true;
static void showNotice(const char* a, const char* b, uint32_t ms, int pct) {
  strncpy(noticeA, a, sizeof noticeA - 1); noticeA[sizeof noticeA - 1] = 0;
  strncpy(noticeB, b, sizeof noticeB - 1); noticeB[sizeof noticeB - 1] = 0;
  noticePct = pct; noticeUntil = millis() + ms; noticeOn = true; needRender = true;
}
static void buildNotice(Scene& s) {
  memset(&s, 0, sizeof s);
  s.base.bri = cfg.bri;
  if (!noticeOn) return;                              // telas apagadas: tudo preto
  s.base.c1 = 0x050508;
  setRing(s.base.r[0], 114, 120, 0x22222E);
  if (noticePct > 0) {
    s.bar.on = 1; s.bar.full = noticePct >= 100; s.bar.in = 114; s.bar.out = 120; s.bar.col = 0x25F4EE; s.bar.bri = cfg.bri;
    s.bar.a1 = s.bar.full ? 0.0f : 270.0f + 3.6f * noticePct;
  }
  TxtCfg t;
  txtSet(t, 1, 2, 7, 0xFFFFFF, 0, noticeB[0] ? -14 : 0, "");
  setText(s.t[0], t, noticeA, 110.0f, false, 0);
  txtSet(t, 1, 3, 5, 0x25F4EE, 0, 24, "");
  setText(s.t[1], t, noticeB, 110.0f, false, 0);
}
// a / b: redesenhar o display 1 / o display 2. No modo "iguais" o desenho do display 1 vai para os dois.
static void renderAll(bool a, bool b, uint32_t value, bool have) {
  static Scene s;                                     // só o loop() desenha
  if (!(a || b)) return;
  briUpdate();
  vidMemory(vp[0].slot || vp[1].slot);
  if (noticeOn || scrOff || cfg.mode == 0) {          // a mesma imagem nos dois
    if (noticeOn || scrOff) buildNotice(s); else buildScene(s, dcfg[0], value, have, diaShow(0));
    front[1].ok = false;
    drawScene(&lcdA, 0, lcdB != nullptr, s, (noticeOn || scrOff) ? nullptr : &vp[0]);
    return;
  }
  if (a) { buildScene(s, dcfg[0], value, have, diaShow(0)); drawScene(&lcdA, 0, false, s, &vp[0]); }
  if (b && lcdB) { buildScene(s, dcfg[1], value, have, diaShow(1)); drawScene(lcdB, 1, false, s, &vp[1]); }
}
// ===== DRAW_END =====

static uint32_t shownTarget = 0, lastFrame = 0;
static bool shownHave = false, animating = false;
static uint32_t dispVal = 0, animFrom = 0, animStart = 0;
// Contagem animada: de "a" até "b" com desaceleração no fim (t de 0 a 1). Em inteiros de 64 bits: o C3 não tem ponto flutuante.
static uint32_t countStep(uint32_t a, uint32_t b, uint32_t ms, uint32_t total) {
  if (ms >= total) return b;
  uint64_t r = ((uint64_t)(total - ms) << 16) / total, r3 = (r * r >> 16) * r >> 16;      // r = 1 - t, em 16.16
  int64_t e = 65536 - (int64_t)r3;
  return (uint32_t)((int64_t)a + (((int64_t)b - (int64_t)a) * e + 32768) / 65536);
}
static void applyRotation() {
  lcdA.setRotation(dcfg[0].rot);
  if (lcdB) lcdB->setRotation((cfg.mode == 0 ? dcfg[0] : dcfg[1]).rot);
  frontInvalidate();
}
static void displaysInit() {
  if (cfg.cs2 >= 0) { pinMode(cfg.cs2, OUTPUT); digitalWrite(cfg.cs2, HIGH); }       // o display 2 fica fora da conversa enquanto o 1 inicia
  lcdA.init();
  lcdA.fillScreen(0x000000u);
  if (cfg.cs2 >= 0 && cfg.cs2 != PIN_CS_A) {
    lcdB = new LGFX_Disp(cfg.cs2, -1);            // sem pino de reset próprio: o reset é compartilhado e já foi dado
    lcdB->init();
    lcdB->fillScreen(0x000000u);
    csB = cfg.cs2;
  }
  for (int i = 0; i < 2; i++) band[i].setColorDepth(16);
  band[0].setBuffer(bandBuf, SCR, BAND, 16);
  applyRotation();
}

// ---------------------------- Autenticação (login por desafio-resposta) ----------------------------
// Fluxo: a página pede um "nonce" (número aleatório de uso único) e a placa devolve também o "salt".
// A página calcula K = derivarChave(salt, usuário, senha) e responde HMAC-SHA256(K, "auth|" + nonce).
// A SENHA NUNCA TRAFEGA e a resposta não pode ser reaproveitada (o nonce vale uma vez só, 30 s).
// No Bluetooth não há token de sessão: a autorização vale só para AQUELA conexão e acaba quando ela cai.
#define NONCE_TTL_MS 30000UL
#define KDF_ROUNDS   2000
static void sha256(const uint8_t* d, size_t n, uint8_t out[32]) {
  mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), d, n, out);
}
// HMAC-SHA256 escrito à mão sobre o SHA-256 (RFC 2104). As funções mbedtls_md_hmac_* não estão disponíveis em
// todas as versões do pacote ESP32, e esta forma só depende de mbedtls_md(), que sempre existe.
static void hmacSha256(const uint8_t* key, size_t kl, const uint8_t* msg, size_t ml, uint8_t out[32]) {
  uint8_t k[64];
  memset(k, 0, sizeof k);
  if (kl > 64) sha256(key, kl, k); else memcpy(k, key, kl);
  uint8_t* buf = (uint8_t*)malloc(64 + (ml > 32 ? ml : 32));
  if (!buf) { memset(out, 0, 32); return; }
  uint8_t inner[32];
  for (int i = 0; i < 64; i++) buf[i] = k[i] ^ 0x36;
  memcpy(buf + 64, msg, ml);
  sha256(buf, 64 + ml, inner);                      // H((K ^ ipad) || msg)
  for (int i = 0; i < 64; i++) buf[i] = k[i] ^ 0x5c;
  memcpy(buf + 64, inner, 32);
  sha256(buf, 64 + 32, out);                        // H((K ^ opad) || inner)
  memset(buf, 0, 64);
  free(buf);
}
// Chave derivada: h = SHA256(salt ":" usuário ":" senha); depois (N-1) vezes h = SHA256(h || salt)
// (o "salt" entra como o texto hexadecimal)
static void deriveKey(const char* saltHex, const char* user, const char* pass, uint8_t out[32]) {
  String msg = String(saltHex) + ":" + user + ":" + pass;
  uint8_t h[32];
  sha256((const uint8_t*)msg.c_str(), msg.length(), h);
  size_t sl = strlen(saltHex);
  uint8_t tmp[32 + 64];
  for (int i = 1; i < KDF_ROUNDS; i++) {
    memcpy(tmp, h, 32);
    memcpy(tmp + 32, saltHex, sl);
    sha256(tmp, 32 + sl, h);
  }
  memcpy(out, h, 32);
}
static bool constEq(const char* a, const char* b) {      // comparação em tempo constante
  size_t la = strlen(a), lb = strlen(b);
  uint8_t diff = (la != lb) ? 1 : 0;
  for (size_t i = 0; i < lb; i++) diff |= (uint8_t)((i < la ? a[i] : 0) ^ b[i]);
  return diff == 0;
}

static Preferences authPrefs;
static String authUser;
static char   authSalt[33];
static char   authKeyHex[65];
static bool   authIsDefault = false;             // ainda é o login de fábrica? (a página pede para trocar)
static void authCheckDefault() {
  uint8_t k[32]; char hx[65];
  if (authUser != AUTH_DEFAULT_USER) { authIsDefault = false; return; }
  deriveKey(authSalt, AUTH_DEFAULT_USER, AUTH_DEFAULT_PASS, k);
  toHex(k, 32, hx);
  authIsDefault = constEq(hx, authKeyHex);
}

struct BleClient {
  bool          used;
  volatile bool authed;
  uint16_t      handle;
  uint32_t      since;
  char          nonce[33];
  uint32_t      nonceAt;
};
static BleClient clients[BLE_MAX_CLIENTS];
static uint8_t  authFails = 0;
static uint32_t lockUntil = 0;
static bool     lockActive = false;

static void randHexStr(char* out, size_t nBytes) {
  uint8_t b[32];
  esp_fill_random(b, nBytes);
  toHex(b, nBytes, out);
}
static void authSave() {
  authPrefs.begin("tkauth", false);
  authPrefs.putString("user", authUser);
  authPrefs.putString("salt", authSalt);
  authPrefs.putString("key", authKeyHex);
  authPrefs.end();
}
static void authFactoryReset() {
  authUser = AUTH_DEFAULT_USER;
  randHexStr(authSalt, 16);
  uint8_t k[32];
  deriveKey(authSalt, authUser.c_str(), AUTH_DEFAULT_PASS, k);
  toHex(k, 32, authKeyHex);
  authSave();
}
static void authLoad() {
  authPrefs.begin("tkauth", false);
#if RESET_AUTH_ON_BOOT
  authPrefs.clear();
#endif
  authUser = authPrefs.getString("user", "");
  String salt = authPrefs.getString("salt", "");
  String key  = authPrefs.getString("key", "");
  authPrefs.end();
  uint8_t tmp[32];
  if (authUser.length() == 0 || salt.length() != 32 || key.length() != 64 || !fromHex(key.c_str(), tmp, 32)) {
    authFactoryReset();
  } else {
    strcpy(authSalt, salt.c_str());
    strcpy(authKeyHex, key.c_str());
  }
  authCheckDefault();
}
// Proteção contra tentativas em massa: 5 erros seguidos bloqueiam por 15 s, 30 s, 60 s... (máx. 5 min)
static bool isLocked(uint32_t& waitSecs) {
  if (!lockActive) return false;
  int32_t left = (int32_t)(lockUntil - millis());
  if (left <= 0) { lockActive = false; return false; }
  waitSecs = (uint32_t)((left + 999) / 1000);
  return true;
}
static void registerFail() {
  if (authFails < 250) authFails++;
  if (authFails >= 5) {
    int sh = authFails - 5;
    if (sh > 5) sh = 5;
    uint32_t secs = 15UL << sh;
    if (secs > 300) secs = 300;
    lockUntil = millis() + secs * 1000UL;
    lockActive = true;
  }
}
static void nonceCreate(BleClient& c) { randHexStr(c.nonce, 16); c.nonceAt = millis(); }
static bool nonceTake(BleClient& c, char* out) {
  bool ok = c.nonce[0] && millis() - c.nonceAt <= NONCE_TTL_MS;
  strcpy(out, c.nonce);
  c.nonce[0] = 0;
  return ok;
}
static bool checkMac(const uint8_t key[32], const String& msg, const String& respHex) {
  uint8_t mac[32];
  hmacSha256(key, 32, (const uint8_t*)msg.c_str(), msg.length(), mac);
  char hex[65];
  toHex(mac, 32, hex);
  return constEq(hex, respHex.c_str());
}
static bool validUserName(const char* u) {
  size_t l = strlen(u);
  if (l < 1 || l > 24) return false;
  for (size_t i = 0; i < l; i++) {
    char c = u[i];
    bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '@' || c == '-';
    if (!ok) return false;
  }
  return true;
}
// Troca de usuário/senha: a página prova que sabe a senha ATUAL e manda a chave nova CIFRADA:
//   c = chaveNova XOR HMAC(K, "key-enc|" + nonce)
//   r = HMAC(K, "passwd|" + nonce + "|" + usuárioNovo + "|" + saltNovo + "|" + c)
static const char* authChangePassword(BleClient& cl, const String& nu, const String& ns, const String& c, const String& r, uint32_t& wait) {
  if (isLocked(wait)) return "locked";
  char n[33];
  if (!nonceTake(cl, n)) return "nonce";
  uint8_t key[32];
  if (!fromHex(authKeyHex, key, 32)) return "params";
  if (!checkMac(key, String("passwd|") + n + "|" + nu + "|" + ns + "|" + c, r)) { registerFail(); isLocked(wait); return "creds"; }
  uint8_t salt[16], enc[32], ks[32], nk[32];
  if (!validUserName(nu.c_str()) || !fromHex(ns.c_str(), salt, 16) || !fromHex(c.c_str(), enc, 32)) return "params";
  String m = String("key-enc|") + n;
  hmacSha256(key, 32, (const uint8_t*)m.c_str(), m.length(), ks);
  for (int i = 0; i < 32; i++) nk[i] = enc[i] ^ ks[i];
  authFails = 0;
  authUser = nu;
  strncpy(authSalt, ns.c_str(), 32); authSalt[32] = 0;
  toHex(nk, 32, authKeyHex);
  authSave();
  authCheckDefault();
  return nullptr;
}
// Senha do Wi-Fi: vem cifrada com um fluxo de chave derivado da chave do login e do nonce:
//   ks = HMAC(K, "wifi-enc|" + nonce + "|0") || HMAC(K, "wifi-enc|" + nonce + "|1")      (64 bytes)
//   c  = senha XOR ks      (até 63 bytes)
//   r  = HMAC(K, "wifi|" + nonce + "|" + ssidHex + "|" + c + "|" + tamanho)
static const char* wifiSetFromCommand(BleClient& cl, const String& args, uint32_t& wait) {
  if (isLocked(wait)) return "locked";
  char n[33];
  if (!nonceTake(cl, n)) return "nonce";
  uint8_t key[32];
  if (!fromHex(authKeyHex, key, 32)) return "params";
  String s = argGet(args, "s"), c = argGet(args, "c"), len = argGet(args, "n"), r = argGet(args, "r");
  if (!checkMac(key, String("wifi|") + n + "|" + s + "|" + c + "|" + len, r)) { registerFail(); isLocked(wait); return "creds"; }
  if (!intText(len)) return "params";
  int pl = (int)len.toInt();
  if (pl < 0 || pl > 63 || (int)c.length() != pl * 2) return "params";
  char ssid[33];
  if (!hexToText(s, ssid, sizeof ssid) || ssid[0] == 0) return "params";
  uint8_t enc[64], ks[64], t1[32], t2[32];
  if (pl > 0 && !fromHex(c.c_str(), enc, pl)) return "params";
  String m0 = String("wifi-enc|") + n + "|0", m1 = String("wifi-enc|") + n + "|1";
  hmacSha256(key, 32, (const uint8_t*)m0.c_str(), m0.length(), t1);
  hmacSha256(key, 32, (const uint8_t*)m1.c_str(), m1.length(), t2);
  memcpy(ks, t1, 32); memcpy(ks + 32, t2, 32);
  authFails = 0;
  xSemaphoreTake(cfgMux, portMAX_DELAY);
  memset(wifiPass, 0, sizeof wifiPass);
  for (int i = 0; i < pl; i++) wifiPass[i] = (char)(enc[i] ^ ks[i]);
  strcpy(wifiSsid, ssid);
  cfg.wen = 1;
  xSemaphoreGive(cfgMux);
  wifiSave();
  cfgSave();
  wifiApply = true; fetchNow = true;
  return nullptr;
}

// ---------------------------- Bluetooth LE (GATT) ----------------------------
// Um serviço com cinco características (os UUIDs precisam ser iguais aos da página):
//   CMD  página -> placa   texto "verbo chave=valor&chave=valor"  (escrita com resposta)
//   EVT  placa  -> página  JSON terminado em '\n', dividido em pedaços do tamanho do MTU (notificação)
//   IMG, OTA e VID  página -> placa   4 bytes de posição (little-endian) + dados (escrita com resposta)
#define UUID_SERVICE "7a3c0000-5e1d-4b8a-9c2f-6d4e8b1a30f5"
#define UUID_CMD     "7a3c0001-5e1d-4b8a-9c2f-6d4e8b1a30f5"
#define UUID_EVT     "7a3c0002-5e1d-4b8a-9c2f-6d4e8b1a30f5"
#define UUID_IMG     "7a3c0003-5e1d-4b8a-9c2f-6d4e8b1a30f5"
#define UUID_OTA     "7a3c0004-5e1d-4b8a-9c2f-6d4e8b1a30f5"
#define UUID_VID     "7a3c0005-5e1d-4b8a-9c2f-6d4e8b1a30f5"
#define CMD_MAX_LEN  512

static NimBLEServer*         bleServer = nullptr;
static NimBLECharacteristic* chEvt = nullptr;
static String                bleName = BLE_NAME;

enum { Q_CONNECT = 0, Q_DISCONNECT = 1, Q_COMMAND = 2 };
struct BleEvent { uint8_t type; uint16_t handle; char* data; int16_t arg; };
static QueueHandle_t bleQueue = nullptr;

static BleClient* clientByHandle(uint16_t h) {
  for (int i = 0; i < BLE_MAX_CLIENTS; i++) if (clients[i].used && clients[i].handle == h) return &clients[i];
  return nullptr;
}
// Os envios de imagem, animação e firmware têm um buffer que a tarefa do Bluetooth preenche e o loop() esvazia e libera. Esta trava impede que a
// tarefa escreva num buffer que o loop() acabou de liberar (conexão caindo no meio do envio).
static SemaphoreHandle_t xferMux;
struct XferLock {
  bool ok;
  XferLock() { ok = xSemaphoreTake(xferMux, pdMS_TO_TICKS(1000)) == pdTRUE; }
  ~XferLock() { if (ok) xSemaphoreGive(xferMux); }
};
static void bleSend(uint16_t handle, const String& json) {
  if (!chEvt) return;
  String msg = "\n" + json + "\n";                  // o '\n' do começo isola restos de uma mensagem perdida
  int mtu = bleServer->getPeerMTU(handle);
  size_t chunk = mtu > 23 ? (size_t)(mtu - 3) : 20;
  const uint8_t* p = (const uint8_t*)msg.c_str();
  size_t left = msg.length();
  while (left > 0) {
    size_t n = left < chunk ? left : chunk;
    int tries = 0;
    while (!chEvt->notify(p, n, handle)) {          // fila do rádio cheia: espera um pouco
      if (++tries > 40) return;
      delay(5);
    }
    p += n;
    left -= n;
  }
}
static void sendClient(BleClient& c, const String& json) { bleSend(c.handle, json); }
static void broadcast(const String& json, const BleClient* except = nullptr) {
  for (int i = 0; i < BLE_MAX_CLIENTS; i++)
    if (clients[i].used && clients[i].authed && &clients[i] != except) sendClient(clients[i], json);
}

// ----- Anúncio -----
static bool advActive() {
#if CONFIG_BT_NIMBLE_EXT_ADV
  return ble_gap_ext_adv_active(0);
#else
  return ble_gap_adv_active();
#endif
}
static void advStart() {
#if CONFIG_BT_NIMBLE_EXT_ADV
  NimBLEDevice::getAdvertising()->start(0);
#else
  NimBLEDevice::getAdvertising()->start();
#endif
}
// O UUID do serviço vai no pacote principal e o nome na resposta de varredura (cada um tem 31 bytes).
static void advSetup() {
#if CONFIG_BT_NIMBLE_EXT_ADV
  NimBLEExtAdvertisement adv, scan;
  adv.setLegacyAdvertising(true);
  adv.setConnectable(true);
  adv.setScannable(true);
  adv.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  adv.addServiceUUID(UUID_SERVICE);
  scan.setLegacyAdvertising(true);
  scan.setName(bleName.c_str());
  NimBLEExtAdvertising* a = NimBLEDevice::getAdvertising();
  a->stop();
  a->setInstanceData(0, adv);
  a->setScanResponseData(0, scan);
#else
  NimBLEAdvertisementData adv, scan;
  adv.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  adv.addServiceUUID(NimBLEUUID(UUID_SERVICE));
  scan.setName(bleName.c_str());
  NimBLEAdvertising* a = NimBLEDevice::getAdvertising();
  a->stop();
  a->enableScanResponse(true);
  a->setAdvertisementData(adv);
  a->setScanResponseData(scan);
#endif
  advStart();
}
static bool validDeviceName(const String& s) {
  if (s.length() < 1 || s.length() > 20) return false;
  for (size_t i = 0; i < s.length(); i++) { uint8_t c = (uint8_t)s[i]; if (c < 32 || c == 127) return false; }
  return true;
}
static void nameLoad() {
  prefs.begin("tkble", false);
  String n = prefs.getString("name", BLE_NAME);
  prefs.end();
  bleName = validDeviceName(n) ? n : String(BLE_NAME);
}
static bool nameSet(const String& hex) {
  if (hex.length() < 2 || hex.length() > 40 || (hex.length() & 1)) return false;
  char raw[24];
  if (!hexToText(hex, raw, sizeof raw)) return false;
  String n(raw);
  if (!validDeviceName(n)) return false;
  bleName = n;
  prefs.begin("tkble", false);
  prefs.putString("name", bleName);
  prefs.end();
  NimBLEDevice::setDeviceName(bleName.c_str());
  advSetup();
  return true;
}

// ----- Mensagens para a página -----
static String cfgJson() {
  String j = "{\"t\":\"cfg\",\"v\":" + String(PROTOCOL_VERSION) + ",\"fw\":\"" FW_VERSION "\",\"bd\":\"" BOARD_ID "\"," LIG_JSON;
  j += "\"u\":\"" + textToHex(cfg.user) + "\",\"src\":" + String(cfg.src) + ",";
  j += "\"url\":\"" + textToHex(cfg.url) + "\",\"key\":\"" + textToHex(cfg.key) + "\",";
  j += "\"iv\":" + String((unsigned long)cfg.iv) + ",\"miniv\":" + String(MIN_INTERVAL_S) + ",\"man\":" + String((unsigned long)cfg.man) + ",";
  j += "\"mode\":" + String(cfg.mode) + ",\"cs2\":" + String((int)cfg.cs2) + ",\"bri\":" + String(cfg.bri) + ",";
  j += "\"num\":" + String(cfg.num) + ",\"cmp\":" + String(cfg.cmp) + ",\"anim\":" + String(cfg.anim) + ",\"wen\":" + String(cfg.wen) + ",\"wpm\":" + String((int)wpm) + ",";
  j += "\"ws\":\"" + textToHex(wifiSsid) + "\",\"wp\":" + String(wifiPass[0] ? 1 : 0) + ",\"df\":" + String(authIsDefault ? 1 : 0) + ",\"csopt\":[";
  for (size_t i = 0; i < sizeof(FREE_PINS); i++) { if (i) j += ","; j += String((int)FREE_PINS[i]); }
  j += "],\"h\":\"" + textToHex(bleName.c_str()) + "\",\"fs\":" + String(fsOk ? 1 : 0) + ",\"nslots\":" + String(NUM_SLOTS) + ",\"vid\":1,\"nvids\":" + String(NUM_VIDS) + ",\"rsv\":" + String((unsigned long)MED_SECT) + ",\"ota\":1,\"otamax\":" + String((unsigned long)ESP.getFreeSketchSpace()) + "}";
  return j;
}
static String statJson() {
  uint32_t ago = follHave ? (millis() - lastOkAt) / 1000UL : 0;
  String j;
  j.reserve(1600);                                           // evita realocar a cada pedaço (fragmenta a memória interna)
  j += "{\"t\":\"stat\",\"w\":" + String(wifiSt) + ",\"ip\":\"";
  j += (wifiSt == 3) ? WiFi.localIP().toString() : String("");
  j += "\",\"rssi\":" + String(wifiSt == 3 ? WiFi.RSSI() : 0);
  j += ",\"val\":" + String((unsigned long)follVal) + ",\"have\":" + String(follHave ? 1 : 0) + ",\"ago\":" + String((unsigned long)ago);
  j += ",\"err\":" + String((int)lastErr) + ",\"http\":" + String((int)lastHttp) + ",\"lb\":" + String((unsigned long)lastBytes) + ",\"ls\":" + String((int)lastSrcIdx) + ",\"ca\":" + String(follCached ? 1 : 0);
  uint32_t fd = fetchDueAt;
  int32_t nx = fd ? (int32_t)(fd - millis()) / 1000 : -1;     // segundos até a próxima leitura (-1 = não sei)
  j += ",\"nx\":" + String((long)(nx < -1 ? 0 : nx)) + ",\"wr\":" + String((int)wifiWhy) + ",\"sm\":" + String(safeMode ? 1 : 0) + ",\"rb\":" + String(otaUndone ? 1 : 0);
  j += ",\"ok\":" + String((unsigned long)fetchOk) + ",\"fail\":" + String((unsigned long)fetchFail);
  j += ",\"heap\":" + String((unsigned long)ESP.getFreeHeap()) + ",\"psram\":" + String((unsigned long)ESP.getFreePsram());
  j += ",\"hl\":" + String((unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)) + ",\"hm\":" + String((unsigned long)ESP.getMinFreeHeap());
  j += ",\"pt\":" + String((unsigned long)ESP.getPsramSize()) + ",\"fm\":" + String((unsigned long)(ESP.getFlashChipSize() / 1048576UL));
  j += ",\"sk\":[" + String((unsigned long)uxTaskGetStackHighWaterMark(NULL)) + "," + String((unsigned long)stackLeft(hNet)) + "," + String((unsigned long)stackLeft(hLed)) + "]";
  j += ",\"nb\":" + String((unsigned long)rstLog.boots) + ",\"rs\":" + rstLogJson();
  j += ",\"up\":" + String((unsigned long)(millis() / 1000UL)) + ",\"im\":[";
  for (int s = 1; s <= NUM_SLOTS; s++) { if (s > 1) j += ","; j += "[" + String(imgW(s)) + "," + String(imgH(s)) + "]"; }
  j += "],\"vd\":[";
  for (int s = 1; s <= NUM_VIDS; s++) { if (s > 1) j += ","; const MedItem& t = med.it[MED_VID(s)]; j += "[" + String(t.a) + "," + String(t.b) + "," + String((unsigned long)t.len) + "]"; }
  j += "],\"fsf\":" + String((unsigned long)medFree()) + "}";
  return j;
}

// ---------------------------- Fita de LEDs endereçáveis (WS2812B / NeoPixel) ----------------------------
// Os efeitos ficam numa função "pura" (sem Arduino): a mesma conta existe na página (prévia) e foi comparada nos testes.
// ===== LED_FX_BEGIN =====
struct LedFxParams { uint8_t fx, speed, rev; uint32_t c1, c2, val, goal; };
static uint32_t fxScale(uint32_t c, uint32_t k) {                     // k: 0..255
  uint32_t r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
  return (((r * k + 127) / 255) << 16) | (((g * k + 127) / 255) << 8) | ((b * k + 127) / 255);
}
static uint32_t fxMix(uint32_t a, uint32_t b, uint32_t k) {           // k=0: a, k=255: b
  uint32_t ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255, br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
  uint32_t r = (ar * (255 - k) + br * k + 127) / 255, g = (ag * (255 - k) + bg * k + 127) / 255, bl = (ab * (255 - k) + bb * k + 127) / 255;
  return (r << 16) | (g << 8) | bl;
}
static uint32_t fxAdd(uint32_t a, uint32_t b) {
  uint32_t r = ((a >> 16) & 255) + ((b >> 16) & 255), g = ((a >> 8) & 255) + ((b >> 8) & 255), bl = (a & 255) + (b & 255);
  if (r > 255) r = 255; if (g > 255) g = 255; if (bl > 255) bl = 255;
  return (r << 16) | (g << 8) | bl;
}
static uint32_t fxWheel(uint32_t pos) {
  pos &= 255;
  if (pos < 85) return ((255 - pos * 3) << 16) | ((pos * 3) << 8);            // vermelho -> verde
  if (pos < 170) { pos -= 85; return ((255 - pos * 3) << 8) | (pos * 3); }      // verde -> azul
  pos -= 170; return ((pos * 3) << 16) | (255 - pos * 3);                        // azul -> vermelho
}
static uint32_t fxHash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dUL; x ^= x >> 15; x *= 0x846ca68bUL; x ^= x >> 16; return x; }
static uint32_t fxTri(uint32_t u) { u &= 255; return u < 128 ? u * 2 : (255 - u) * 2; }
static uint32_t fxPhase(uint32_t t, uint32_t sp) { return (uint32_t)(((uint64_t)(t % 3600000UL) * sp * 256ULL) / 6000ULL); }
#define FX_TIKTOK_CYAN 0x25F4EE
#define FX_TIKTOK_PINK 0xFE2C55
// Efeitos: 0 apagado, 1 cor fixa, 2 TikTok (ciano e rosa fluindo), 3 respiração, 4 arco-íris, 5 cometa, 6 barra de meta, 7 cintilar
static uint32_t ledFxPixel(const LedFxParams& p, int i, int n, uint32_t t) {
  int idx = p.rev ? (n - 1 - i) : i;
  uint32_t ph = fxPhase(t, p.speed);
  switch (p.fx) {
    case 1: return p.c1;
    case 2: return fxMix(FX_TIKTOK_CYAN, FX_TIKTOK_PINK, fxTri((uint32_t)idx * 16 + ph));
    case 3: { uint32_t k = fxTri(ph); k = k * k / 255; return fxMix(p.c2, p.c1, k); }
    case 4: return fxWheel((uint32_t)idx * 256 / (uint32_t)n + ph);
    case 5: {
      int L = n / 4; if (L < 3) L = 3;
      int h = (int)(((ph & 255) * (uint32_t)n) >> 8);
      int d = (h - idx + n) % n;
      if (d < L) return fxMix(p.c2, p.c1, 255 - (uint32_t)d * 255 / (uint32_t)L);
      return p.c2;
    }
    case 6: {
      uint32_t goal = p.goal ? p.goal : 1;
      if (p.val >= goal) return fxMix(p.c1, 0xFFFFFF, fxTri(ph + (uint32_t)idx * 6) / 3);
      uint64_t scaled = (uint64_t)p.val * (uint64_t)n * 256ULL / goal;
      uint32_t full = (uint32_t)(scaled >> 8), frac = (uint32_t)(scaled & 255);
      if ((uint32_t)idx < full) return fxScale(p.c1, 200 + fxTri((uint32_t)idx * 10 + 256 - (ph & 255)) / 5);
      if ((uint32_t)idx == full) return fxMix(p.c2, p.c1, frac);
      return p.c2;
    }
    case 7: {
      uint32_t k = fxTri(ph + (fxHash((uint32_t)idx * 2654435761UL) & 255));
      k = k * k / 255; k = k * k / 255;
      return fxMix(p.c2, p.c1, k);
    }
    default: return 0;
  }
}
// Comemoração quando entram seguidores: faíscas ciano, rosa e brancas que vão sumindo; na "grande" (marco) tem arco-íris por baixo.
static uint32_t ledCelDur(bool strong) { return strong ? 12000UL : 4000UL; }
static uint32_t ledCelPixel(int i, int n, uint32_t tc, bool strong) {
  uint32_t dur = ledCelDur(strong);
  if (tc >= dur) return 0;
  uint32_t fade = 255 - tc * 255 / dur;
  uint32_t out = 0;
  if (strong) out = fxScale(fxWheel((uint32_t)i * 256 / (uint32_t)n + tc * 256 / 1500), 90 * fade / 255);
  uint32_t h = fxHash((uint32_t)i * 7919UL + tc / 90);
  if ((h & 7) == 0) {
    uint32_t pick = (h >> 3) % 3;
    uint32_t col = pick == 0 ? FX_TIKTOK_CYAN : pick == 1 ? FX_TIKTOK_PINK : 0xFFFFFF;
    out = fxAdd(out, fxScale(col, fade));
  }
  return out;
}
static uint32_t ledCompose(const LedFxParams& p, int i, int n, uint32_t t, bool celOn, uint32_t tc, bool strong) {
  uint32_t c = ledFxPixel(p, i, n, t);
  if (celOn && tc < ledCelDur(strong)) c = fxAdd(fxScale(c, 110), ledCelPixel(i, n, tc, strong));
  return c;
}
// ===== LED_FX_END =====

#define LED_MAX 200
struct LedCfg {
  uint8_t ver, en, fx, speed, rev, order, cel, pin, bri;
  uint16_t n;
  uint32_t c1, c2, goal, mstep;
  uint16_t ma;                                // limite de corrente da fita, em mA (0 = sem limite)
  uint8_t  gm, pad;                           // correção de gama: 1 = transições de brilho mais suaves para o olho
};
#define LED_VER    2
#define LED_V1_LEN offsetof(LedCfg, ma)       // tamanho gravado pelas versões 1.x (sem os campos do fim)
static LedCfg ledCfg;
static bool dirtyLed = false;
static volatile uint8_t ledTestReq = 0;       // 1 comemoração pequena, 2 grande (pedido pela página ou por um botão)
static volatile int8_t  ledPinInUse = -1;     // pino que a tarefa da fita está usando agora
static void ledDefaults() {
  memset(&ledCfg, 0, sizeof ledCfg);
  ledCfg.ver = LED_VER; ledCfg.en = 0; ledCfg.fx = 2; ledCfg.speed = 5; ledCfg.rev = 0; ledCfg.order = 0; ledCfg.cel = 1;
  ledCfg.pin = PIN_STRIP; ledCfg.bri = 60; ledCfg.n = 30; ledCfg.c1 = 0xFE2C55; ledCfg.c2 = 0x000000; ledCfg.goal = 10000; ledCfg.mstep = 1000;
  ledCfg.ma = 2000; ledCfg.gm = 1;
}
static bool ledPinOk(int pin) { return isFreePin(pin) && pin != cfg.cs2; }   // o CS do display 2 é usado mesmo no modo "iguais"
static uint8_t ledSafePin = 0;                 // diferente de 0: na partida a fita foi desligada por causa deste pino (a página avisa)
static void ledLoad() {
  ledDefaults();
  Preferences pf;
  pf.begin("tkled", false);
  LedCfg tmp;
  size_t len = pf.getBytesLength("c");
  if ((len == sizeof(LedCfg) || len == LED_V1_LEN) && pf.getBytes("c", &tmp, len) == len && tmp.ver == (len == sizeof(LedCfg) ? LED_VER : 1) && tmp.n >= 1 && tmp.n <= LED_MAX) {
    if (len == LED_V1_LEN) { tmp.ver = LED_VER; tmp.ma = 0; tmp.gm = 0; tmp.pad = 0; }      // veio da versão 1.x: mantém a fita exatamente como estava
    ledCfg = tmp;
  }
  if (ligChanged) { ledCfg.pin = PIN_STRIP; ledCfg.en = 0; dirtyLed = true; }              // outra ligação dos displays: veja cfgLoad
  // Proteção 1: pino que hoje não é permitido (por exemplo, gravado por uma versão anterior): volta ao padrão e desliga a fita.
  if (!ledPinOk(ledCfg.pin)) { ledSafePin = 255; ledCfg.pin = PIN_STRIP; ledCfg.en = 0; dirtyLed = true; }
  // Proteção 2: a placa reiniciou nos primeiros segundos depois de começar a usar um pino novo (a tarefa dos LEDs deixa a marca "gp"
  // e só a apaga depois de 10 s sem problema). Então a fita é desligada, para a placa poder subir e a página permitir corrigir.
  if (pf.getUChar("gp", 0) == 1) { ledSafePin = ledCfg.pin; ledCfg.en = 0; dirtyLed = true; pf.putUChar("gp", 0); pf.putUChar("lg", 255); }
  pf.end();
}
static void ledSave() { Preferences pf; pf.begin("tkled", false); pf.putBytes("c", &ledCfg, sizeof(LedCfg)); pf.end(); }
static bool rgbText(const String& v, uint32_t& out) {
  if (v.length() != 6) return false;
  uint32_t c = 0;
  for (int i = 0; i < 6; i++) { int h = hexVal(v[i]); if (h < 0) return false; c = (c << 4) | (uint32_t)h; }
  out = c; return true;
}
static bool ledApply(const String& k, const String& v) {
  uint32_t c;
  if (k == "en")  { if (v != "0" && v != "1") return false; ledCfg.en = v.toInt(); return true; }
  if (k == "n")   { if (!intText(v)) return false; long x = v.toInt(); if (x < 1 || x > LED_MAX) return false; ledCfg.n = (uint16_t)x; return true; }
  if (k == "pin") { if (!intText(v)) return false; long x = v.toInt(); if (!ledPinOk((int)x)) return false; ledCfg.pin = (uint8_t)x; return true; }
  if (k == "ord") { if (!intText(v)) return false; long x = v.toInt(); if (x < 0 || x > 5) return false; ledCfg.order = (uint8_t)x; return true; }
  if (k == "bri") { if (!intText(v)) return false; long x = v.toInt(); if (x < 1 || x > 255) return false; ledCfg.bri = (uint8_t)x; return true; }
  if (k == "fx")  { if (!intText(v)) return false; long x = v.toInt(); if (x < 0 || x > 7) return false; ledCfg.fx = (uint8_t)x; return true; }
  if (k == "sp")  { if (!intText(v)) return false; long x = v.toInt(); if (x < 1 || x > 10) return false; ledCfg.speed = (uint8_t)x; return true; }
  if (k == "rev") { if (v != "0" && v != "1") return false; ledCfg.rev = v.toInt(); return true; }
  if (k == "cel") { if (v != "0" && v != "1") return false; ledCfg.cel = v.toInt(); return true; }
  if (k == "c1")  { if (!rgbText(v, c)) return false; ledCfg.c1 = c; return true; }
  if (k == "c2")  { if (!rgbText(v, c)) return false; ledCfg.c2 = c; return true; }
  if (k == "ma")  { if (!intText(v)) return false; long long x = toLL(v); if (x < 0 || x > 20000) return false; ledCfg.ma = (uint16_t)x; return true; }
  if (k == "gm")  { if (v != "0" && v != "1") return false; ledCfg.gm = v.toInt(); return true; }
  if (k == "gl")  { if (!intText(v)) return false; long long x = toLL(v); if (x < 1 || x > 2000000000LL) return false; ledCfg.goal = (uint32_t)x; return true; }
  if (k == "ms")  { if (!intText(v)) return false; long long x = toLL(v); if (x < 0 || x > 2000000000LL) return false; ledCfg.mstep = (uint32_t)x; return true; }
  return false;
}
static String ledJson() {
  char c1[8], c2[8];
  snprintf(c1, sizeof c1, "%06x", (unsigned)ledCfg.c1); snprintf(c2, sizeof c2, "%06x", (unsigned)ledCfg.c2);
  String j = "{\"t\":\"led\",\"en\":" + String(ledCfg.en) + ",\"n\":" + String(ledCfg.n) + ",\"max\":" + String(LED_MAX) + ",\"pin\":" + String(ledCfg.pin) + ",\"safe\":" + String(ledSafePin);
  j += ",\"ord\":" + String(ledCfg.order) + ",\"bri\":" + String(ledCfg.bri) + ",\"fx\":" + String(ledCfg.fx) + ",\"sp\":" + String(ledCfg.speed);
  j += ",\"rev\":" + String(ledCfg.rev) + ",\"cel\":" + String(ledCfg.cel) + ",\"c1\":\"" + c1 + "\",\"c2\":\"" + c2 + "\",\"gl\":" + String((unsigned long)ledCfg.goal);
  j += ",\"ms\":" + String((unsigned long)ledCfg.mstep) + ",\"ma\":" + String(ledCfg.ma) + ",\"gm\":" + String(ledCfg.gm) + ",\"pins\":[";
  for (size_t i = 0; i < sizeof(FREE_PINS); i++) { if (i) j += ","; j += String((int)FREE_PINS[i]); }
  j += "]}";
  return j;
}

// ---------------------------- Botões S1 e S2 e o LED1 da placa ----------------------------
// S1 é o botão BOOT da placa (IO9), S2 é um botão opcional ligado ao IO5 e LED1 é o LED da própria placa. Cada botão tem uma função no toque
// curto e outra no toque longo. Se o pino do S2 ou o do LED for escolhido para a fita ou para o CS do display 2, a função dele aqui fica desligada sozinha.
enum { ACT_NONE = 0, ACT_FETCH, ACT_VIEW, ACT_STRIP, ACT_FX, ACT_BRI, ACT_PARTY, ACT_SCREEN, ACT_REBOOT, ACT_COUNT };
#define L1_MODES 6                            // LED1: 0 desligado, 1 Wi-Fi, 2 Bluetooth, 3 novos seguidores, 4 sempre aceso, 5 pisca ao ler o TikTok
#define IO_VER 1
struct IoCfg { uint8_t ver, s1s, s1l, s2s, s2l, l1, li, pad; } ioCfg;      // sNs/sNl: função do toque curto/longo; li: inverte o LED1
static bool dirtyIo = false;
static void ioLoad() {
  memset(&ioCfg, 0, sizeof ioCfg);
  ioCfg.ver = IO_VER; ioCfg.s1s = ACT_VIEW; ioCfg.s1l = ACT_FETCH; ioCfg.s2s = ACT_FX; ioCfg.s2l = ACT_STRIP;
  Preferences pf;
  pf.begin("tkio", false);
  IoCfg t;
  if (pf.getBytesLength("c") == sizeof t && pf.getBytes("c", &t, sizeof t) == sizeof t && t.ver == IO_VER) ioCfg = t;
  pf.end();
}
static void ioSave() { Preferences pf; pf.begin("tkio", false); pf.putBytes("c", &ioCfg, sizeof ioCfg); pf.end(); }
static bool ioApply(const String& k, const String& v) {
  if (!intText(v)) return false;
  long x = v.toInt();
  uint8_t* f = k == "s1s" ? &ioCfg.s1s : k == "s1l" ? &ioCfg.s1l : k == "s2s" ? &ioCfg.s2s : k == "s2l" ? &ioCfg.s2l : nullptr;
  if (f) { if (x < 0 || x >= ACT_COUNT) return false; *f = (uint8_t)x; return true; }
  if (k == "l1") { if (x < 0 || x >= L1_MODES) return false; ioCfg.l1 = (uint8_t)x; return true; }
  if (k == "li") { if (x < 0 || x > 1) return false; ioCfg.li = (uint8_t)x; return true; }
  return false;
}
static bool pinFree(int p) { return p >= 0 && p != cfg.cs2 && p != ledPinInUse && !(ledCfg.en && !safeMode && ledCfg.pin == p); }
static String ioJson() {
  String j = "{\"t\":\"io\",\"s1s\":" + String(ioCfg.s1s) + ",\"s1l\":" + String(ioCfg.s1l) + ",\"s2s\":" + String(ioCfg.s2s) + ",\"s2l\":" + String(ioCfg.s2l);
  j += ",\"l1\":" + String(ioCfg.l1) + ",\"li\":" + String(ioCfg.li);
  j += String(",\"f1\":") + (pinFree(PIN_S1) ? "1" : "0") + ",\"f2\":" + (pinFree(PIN_S2) ? "1" : "0") + ",\"f3\":" + (pinFree(PIN_LED1) ? "1" : "0") + "}";   // pads livres?
  return j;
}

static void sendAll(BleClient& c) {
  sendClient(c, cfgJson());
  sendClient(c, dispJson(0));
  sendClient(c, dispJson(1));
  sendClient(c, ledJson());
  sendClient(c, diaJson());
  sendClient(c, ioJson());
  sendClient(c, crashJson);
  sendClient(c, statJson());
}

// ----- Envios da página: imagem, animação e firmware -----
// Os três usam o mesmo caminho: a tarefa do Bluetooth põe os bytes num buffer circular e o loop() grava na flash aos poucos. Nada fica inteiro na
// RAM, então o tamanho do arquivo só é limitado pela flash. A placa confirma a cada meio buffer ("ack") e a página nunca deixa mais que isso
// em trânsito. No envio de imagem a página não espera confirmações: quando o buffer enche, a resposta do Bluetooth atrasa e segura a página.
enum : uint8_t { X_NONE = 0, X_IMG, X_VID, X_OTA };
#define XFER_RING 16384                          // potência de 2 (cai para a metade se faltar memória)
struct Xfer {
  volatile uint8_t  kind, err;                   // err: 1 fora de ordem, 2 tamanho, 3 buffer cheio
  volatile uint32_t recv, written, lastAt;
  uint8_t* ring;
  uint32_t cap, size, ackAt, base, erased;       // base: onde começa na partição de mídia; erased: até onde já foi apagado
  uint16_t handle, a, b;
  uint8_t  slot;
};
static Xfer xf;
static const char* const X_NAME[] = {"", "img", "vid", "ota"};
static esp_ota_handle_t       otaH = 0;
static const esp_partition_t* otaPart = nullptr;
static mbedtls_md_context_t   otaMd;
static bool                   otaMdOn = false;
static char                   otaWantHash[65];
static bool     restartReq = false;
static uint32_t restartAt = 0;
static bool     otaConfirmed = false;            // esta versão já foi confirmada como boa (veja verifyRollbackLater)
static void otaConfirm() { if (!otaConfirmed) { otaConfirmed = true; esp_ota_mark_app_valid_cancel_rollback(); } }
static bool     dirtyCfg = false, dirtyDisp[2] = {false, false};
static uint32_t lastChange = 0;
static void markChange() { lastChange = millis(); needRender = true; }
static void requestRestart() { restartReq = true; restartAt = millis() + 800; }

static void xferMsg(uint8_t kind, uint16_t handle, const char* st, const String& extra) {
  BleClient* c = clientByHandle(handle);
  if (c) sendClient(*c, String("{\"t\":\"") + X_NAME[kind] + "\",\"st\":\"" + st + "\"" + extra + "}");
}
static void xferErr(uint8_t kind, uint16_t handle, const char* err) { xferMsg(kind, handle, "err", String(",\"err\":\"") + err + "\""); }
// Termina o envio atual. err: avisa a página do que deu errado (nullptr = cancelado pela página, ou terminou bem)
static void xferEnd(const char* err) {
  const uint8_t kind = xf.kind;
  if (!kind) return;
  { XferLock lk; xf.kind = X_NONE; otaBusy = false; xferBusy = false; free(xf.ring); xf.ring = nullptr; }
  if (kind == X_OTA) {
    if (otaMdOn) { mbedtls_md_free(&otaMd); otaMdOn = false; }
    if (otaH) { esp_ota_abort(otaH); otaH = 0; }
    if (err) showNotice("Atualização", "falhou", 4000, -1); else { noticeOn = false; needRender = true; }
  }
  if (err) xferErr(kind, xf.handle, err);
  statDirty = true;
}
static bool xferStart(BleClient& c, uint8_t kind, uint32_t size) {
  uint8_t* ring = nullptr;
  uint32_t cap = XFER_RING;
  while (!(ring = (uint8_t*)malloc(cap)) && cap > XFER_RING / 2) cap /= 2;
  if (!ring) { xferErr(kind, c.handle, "mem"); return false; }
  xf.ring = ring; xf.cap = cap; xf.size = size; xf.recv = 0; xf.written = 0; xf.ackAt = 0; xf.err = 0; xf.lastAt = millis(); xf.handle = c.handle;
  otaBusy = kind == X_OTA; xferBusy = true;
  xf.kind = kind;                                 // por último: a partir daqui a tarefa do Bluetooth já aceita os dados
  int mtu = bleServer->getPeerMTU(c.handle);
  int chunk = (mtu > 23 ? mtu - 3 : 20) - 4;       // 4 bytes são a posição
  if (chunk > 500) chunk = 500;
  xferMsg(kind, c.handle, "ready", ",\"chunk\":" + String(chunk) + ",\"win\":" + String((unsigned long)(cap / 2)));
  return true;
}
// Roda na tarefa do Bluetooth: só copia os bytes para o buffer circular
static void xferPacket(uint8_t kind, uint16_t handle, const uint8_t* d, size_t len) {
  if (len < 5) return;
  const uint32_t off = (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24), n = (uint32_t)len - 4;
  for (int tries = 0;; tries++) {
    {
      XferLock lk;
      if (!lk.ok || xf.kind != kind || handle != xf.handle || xf.err) return;
      if (off != xf.recv) { xf.err = 1; return; }
      if (n > xf.size - off) { xf.err = 2; return; }
      if (xf.recv - xf.written + n <= xf.cap) {
        const uint32_t p = off & (xf.cap - 1), k = n < xf.cap - p ? n : xf.cap - p;
        memcpy(xf.ring + p, d + 4, k);
        if (n > k) memcpy(xf.ring, d + 4 + k, n - k);
        xf.recv = off + n;
        xf.lastAt = millis();
        return;
      }
      if (tries >= 400) { xf.err = 3; return; }                 // 4 s com o buffer cheio: algo parou
    }
    vTaskDelay(pdMS_TO_TICKS(10));                               // buffer cheio: espera o loop() gravar um pouco
  }
}
static bool xferWrite(const uint8_t* p, uint32_t n) {             // grava n bytes na posição xf.written
  if (xf.kind == X_OTA) {
    if (xf.written == 0 && n >= 16 && (p[0] != 0xE9 || (p[12] | (p[13] << 8)) != ESP_CHIP_ID_ESP32C3)) { xferEnd("chip"); return false; }      // programa de outra placa
    if (esp_ota_write(otaH, p, n) != ESP_OK) { xferEnd("write"); return false; }
    mbedtls_md_update(&otaMd, p, n);
    return true;
  }
  while (xf.erased < xf.written + n) {
    if (!medErase(xf.base + xf.erased)) { xferEnd("write"); return false; }
    xf.erased += MED_SECT;
  }
  if (!medWrite(xf.base + xf.written, p, n)) { xferEnd("write"); return false; }
  return true;
}
static void xferTick() {
  if (!xf.kind) return;
  if (xf.err) { xferEnd(xf.err == 1 ? "order" : xf.err == 2 ? "size" : "overrun"); return; }
  if (millis() - xf.lastAt > 20000UL) { xferEnd("timeout"); return; }
  const uint32_t have = xf.recv - xf.written;
  if (have >= 4096 || (have && xf.recv == xf.size)) {             // um setor por vez: não prende o loop() (a tela continua atualizando)
    const uint32_t p = xf.written & (xf.cap - 1);
    uint32_t n = have > 4096 ? 4096 : have;
    if (n > xf.cap - p) n = xf.cap - p;
    if (!xferWrite(xf.ring + p, n)) return;
    xf.written = xf.written + n;
  }
  const bool all = xf.written == xf.size;
  if (xf.kind != X_IMG && (xf.written - xf.ackAt >= xf.cap / 2 || (all && xf.ackAt != xf.written))) {
    xf.ackAt = xf.written;
    if (xf.kind == X_OTA) { int pct = (int)((uint64_t)xf.written * 100 / xf.size); showNotice("Atualizando", (String(pct) + "%").c_str(), 20000, pct); }
    xferMsg(xf.kind, xf.handle, "ack", ",\"off\":" + String((unsigned long)xf.written));
  }
  if (!all) return;
  const uint16_t h = xf.handle;
  if (xf.kind == X_OTA) {
    uint8_t dg[32]; char hx[65];
    mbedtls_md_finish(&otaMd, dg);
    toHex(dg, 32, hx);
    if (!constEq(hx, otaWantHash)) { xferEnd("hash"); return; }
    esp_ota_handle_t oh = otaH;
    otaH = 0;
    if (esp_ota_end(oh) != ESP_OK || esp_ota_set_boot_partition(otaPart) != ESP_OK) { xferEnd("end"); return; }       // confere o arquivo inteiro e ativa a nova versão no próximo boot
    xferEnd(nullptr);
    showNotice("Pronto!", "reiniciando", 20000, 100);
    xferMsg(X_OTA, h, "done", "");
    requestRestart();
    return;
  }
  // imagem ou animação: os dados já estão na flash; falta só trocar o índice
  const uint8_t kind = xf.kind;
  const int s = xf.slot, it = kind == X_IMG ? MED_IMG(s) : MED_VID(s);
  if (kind == X_VID) {
    uint8_t q[8];
    memcpy(q, medMap + xf.base, 8);
    if (memcmp(q, "TKV1", 4) != 0 || (q[4] | (q[5] << 8)) != xf.a || q[6] != xf.b) { xferEnd("format"); return; }
  }
  med.it[it].off = xf.base; med.it[it].len = xf.size; med.it[it].a = xf.a; med.it[it].b = xf.b;
  medSaveDir();
  if (kind == X_IMG) imgVer++; else vidReset();
  xferEnd(nullptr);
  xferMsg(kind, h, "done", ",\"s\":" + String(s));
  needRender = true;
}
// Reserva espaço na partição de mídia. A imagem ou animação antiga do mesmo lugar só é apagada antes se não houver espaço para as duas.
static int32_t medReserve(int it, uint32_t size) {
  const uint32_t need = medRound(size);
  if (need > medFree() + medRound(med.it[it].len)) return -1;
  if (need > medFree()) { if (it >= NUM_SLOTS) vidDropSlot(it - NUM_SLOTS + 1); medDrop(it); imgVer++; needRender = true; }
  while (med.mv || medGap(need) < 0) {                            // há espaço, mas picado: arruma até caber
    if (!medStep((uint8_t*)bandPx[0])) break;
    feedLoopWDT();
  }
  return medGap(need);
}
// img s=<espaço>&w=<largura>&h=<altura>
static void upBegin(BleClient& c, const String& args) {
  if (xf.kind) { xferErr(X_IMG, c.handle, "busy"); return; }
  if (!fsOk) { xferErr(X_IMG, c.handle, "fs"); return; }
  String s = argGet(args, "s"), w = argGet(args, "w"), h = argGet(args, "h");
  if (!intText(s) || !intText(w) || !intText(h)) { xferErr(X_IMG, c.handle, "params"); return; }
  int si = s.toInt(), wi = w.toInt(), hi = h.toInt();
  if (si < 1 || si > NUM_SLOTS || wi < 1 || wi > 240 || hi < 1 || hi > 240) { xferErr(X_IMG, c.handle, "params"); return; }
  const uint32_t size = (uint32_t)wi * hi * 2;
  int32_t at = medReserve(MED_IMG(si), size);
  if (at < 0) { xferErr(X_IMG, c.handle, "space"); return; }
  xf.slot = (uint8_t)si; xf.a = (uint16_t)wi; xf.b = (uint16_t)hi; xf.base = (uint32_t)at; xf.erased = 0;
  xferStart(c, X_IMG, size);
}
// vid s=<espaço>&n=<bytes do arquivo>&f=<quadros>&r=<fps>
static void vidUpBegin(BleClient& c, const String& args) {
  if (xf.kind) { xferErr(X_VID, c.handle, "busy"); return; }
  if (!fsOk) { xferErr(X_VID, c.handle, "fs"); return; }
  String s = argGet(args, "s"), n = argGet(args, "n"), f = argGet(args, "f"), r = argGet(args, "r");
  if (!intText(s) || !intText(n) || !intText(f) || !intText(r)) { xferErr(X_VID, c.handle, "params"); return; }
  long si = s.toInt(), fr = f.toInt(), fp = r.toInt();
  long long sz = toLL(n);
  if (si < 1 || si > NUM_VIDS || fr < 1 || fr > 65535 || fp < 1 || fp > VID_MAX_FPS || sz < 16 || sz > 0x7FFFFFFFLL) { xferErr(X_VID, c.handle, "params"); return; }
  int32_t at = medReserve(MED_VID(si), (uint32_t)sz);
  if (at < 0) { xferErr(X_VID, c.handle, "space"); return; }
  xf.slot = (uint8_t)si; xf.a = (uint16_t)fr; xf.b = (uint16_t)fp; xf.base = (uint32_t)at; xf.erased = 0;
  xferStart(c, X_VID, (uint32_t)sz);
}
// ota s=<tamanho>&h=<sha256 em hex>&r=HMAC(K,"ota|"+nonce+"|"+s+"|"+h)
// A nova versão vai para o outro espaço de aplicativo; a atual continua intacta. No fim a placa confere o SHA-256 informado e o próprio
// ESP-IDF confere o arquivo, ANTES de ativar a nova versão.
static void otaBegin(BleClient& c, const String& args) {
  auto fail = [&](const char* e) { xferErr(X_OTA, c.handle, e); };
  uint32_t wait = 0;
  if (xf.kind) { fail("busy"); return; }
  if (isLocked(wait)) { fail("locked"); return; }
  char n[33];
  if (!nonceTake(c, n)) { fail("nonce"); return; }
  String s = argGet(args, "s"), h = argGet(args, "h"), r = argGet(args, "r");
  uint8_t key[32], hb[32];
  if (!fromHex(authKeyHex, key, 32) || !checkMac(key, String("ota|") + n + "|" + s + "|" + h, r)) { registerFail(); fail("creds"); return; }
  if (!intText(s) || h.length() != 64 || !fromHex(h.c_str(), hb, 32)) { fail("params"); return; }
  long long sz = toLL(s);
  otaPart = esp_ota_get_next_update_partition(nullptr);
  if (!otaPart || sz < 65536 || sz > (long long)otaPart->size) { fail("size"); return; }
  authFails = 0;
  otaConfirm();                                    // se esta versão ainda estava em prova, ela já provou que serve (chegou até aqui)
  if (esp_ota_begin(otaPart, OTA_WITH_SEQUENTIAL_WRITES, &otaH) != ESP_OK) { otaH = 0; fail("begin"); return; }       // apaga a flash aos poucos, conforme grava
  mbedtls_md_init(&otaMd);
  mbedtls_md_setup(&otaMd, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0);
  mbedtls_md_starts(&otaMd);
  otaMdOn = true;
  toHex(hb, 32, otaWantHash);                                // minúsculas
  if (!xferStart(c, X_OTA, (uint32_t)sz)) { mbedtls_md_free(&otaMd); otaMdOn = false; esp_ota_abort(otaH); otaH = 0; }
}

// Aplica "chave=valor" da configuração geral. Devolve false se a chave ou o valor são inválidos.
static void sourceChanged() {                                 // perfil, fonte ou endereço mudou: o número antigo não vale mais
  valEpoch = valEpoch + 1;
  follHave = false; follCached = false;
  lastLoad(cfg.user, cfg.src);
  fetchNow = true;
}
static bool cfgApply(const String& k, const String& v) {
  char tmp[130];
  xSemaphoreTake(cfgMux, portMAX_DELAY);
  bool ok = true;
  if (k == "u") {
    if (hexToText(v, tmp, 26) || v.length() == 0) {
      if (v.length() == 0) tmp[0] = 0;
      const char* p = tmp[0] == '@' ? tmp + 1 : tmp;
      bool good = strlen(p) <= 24;
      for (const char* q = p; *q && good; q++) good = isalnum((unsigned char)*q) || *q == '_' || *q == '.';
      if (good) { if (strcmp(cfg.user, p) != 0) { strcpy(cfg.user, p); sourceChanged(); } } else ok = false;
    } else ok = false;
  } else if (k == "src") {
    long x = intText(v) ? v.toInt() : -1;
    if (x >= 0 && x <= 2) { if (cfg.src != x) { cfg.src = (uint8_t)x; sourceChanged(); } } else ok = false;
  } else if (k == "url") {
    if (v.length() == 0) cfg.url[0] = 0;
    else if (hexToText(v, tmp, sizeof cfg.url) && (!strncmp(tmp, "https://", 8) || !strncmp(tmp, "http://", 7))) { if (strcmp(cfg.url, tmp) != 0) { strcpy(cfg.url, tmp); if (cfg.src == 1) sourceChanged(); } }
    else ok = false;
  } else if (k == "key") {
    if (v.length() == 0) cfg.key[0] = 0;
    else if (hexToText(v, tmp, sizeof cfg.key)) {
      bool good = true;
      for (const char* q = tmp; *q && good; q++) good = isalnum((unsigned char)*q) || *q == '_' || *q == '-' || *q == '.';
      if (good) { if (strcmp(cfg.key, tmp) != 0) { strcpy(cfg.key, tmp); if (cfg.src == 1) sourceChanged(); } } else ok = false;
    } else ok = false;
  } else if (k == "iv") {
    long x = intText(v) ? v.toInt() : -1;
    if (x >= MIN_INTERVAL_S && x <= 86400) cfg.iv = (uint32_t)x; else ok = false;      // a tarefa de rede refaz a conta sozinha, sem ler na hora
  } else if (k == "man") {
    long long x = intText(v) ? toLL(v) : -1;
    if (x >= 0 && x <= 2000000000LL) cfg.man = (uint32_t)x; else ok = false;
  } else if (k == "mode") {
    long x = intText(v) ? v.toInt() : -1;
    if (x == 0 || x == 1) { if (cfg.mode != x) { cfg.mode = (uint8_t)x; applyRotation(); } } else ok = false;
  } else if (k == "cs2") {
    long x = intText(v) ? v.toInt() : -2;
    if (x >= -1 && cs2Allowed((int)x) && !(ledCfg.en && ledCfg.pin == x)) { if (x != cfg.cs2) { cfg.cs2 = (int8_t)x; requestRestart(); } } else ok = false;
  } else if (k == "bri") {
    long x = intText(v) ? v.toInt() : -1;
    if (x >= 10 && x <= 100) cfg.bri = (uint8_t)x; else ok = false;
  } else if (k == "num") {
    long x = intText(v) ? v.toInt() : -1;
    if (x >= 0 && x <= 3) cfg.num = (uint8_t)x; else ok = false;
  } else if (k == "cmp") {
    long x = intText(v) ? v.toInt() : -1;
    if (x >= 0 && x <= 2) cfg.cmp = (uint8_t)x; else ok = false;
  } else if (k == "anim") {
    long x = intText(v) ? v.toInt() : -1;
    if (x == 0 || x == 1) cfg.anim = (uint8_t)x; else ok = false;
  } else if (k == "wpm") {
    long x = intText(v) ? v.toInt() : -1;
    if (x == 0 || x == 2) { if (wpm != x) { wpm = (uint8_t)x; wpmSave(); } } else ok = false;
  } else if (k == "wen") {
    long x = intText(v) ? v.toInt() : -1;
    if (x == 0 || x == 1) { cfg.wen = (uint8_t)x; wifiApply = true; fetchNow = true; } else ok = false;
  } else ok = false;
  xSemaphoreGive(cfgMux);
  return ok;
}
// Percorre "k=v&k=v" e chama fn(chave, valor) para cada par
static void forEachPair(const String& s, std::function<void(const String&, const String&)> fn) {
  int start = 0;
  while (start < (int)s.length()) {
    int amp = s.indexOf('&', start);
    if (amp < 0) amp = s.length();
    String kv = s.substring(start, amp);
    int eq = kv.indexOf('=');
    if (eq > 0) fn(kv.substring(0, eq), kv.substring(eq + 1));
    start = amp + 1;
  }
}

static bool noSaveOnRestart = false;                          // depois do "apagar tudo", não regrava o que ainda está na memória
// Apaga TUDO o que o usuário configurou (rede, login, perfil, aparência, imagens, animações). A placa reinicia como nova.
static void factoryWipe() {
  static const char* const NS[] = {"tkcfg", "tkd0", "tkd1", "tkwifi", "tkble", "tkled", "tkdia", "tkopt", "tklast", "tkauth", "tkio", "tkmed"};
  for (size_t i = 0; i < sizeof(NS) / sizeof(NS[0]); i++) { Preferences pf; if (pf.begin(NS[i], false)) { pf.clear(); pf.end(); } }
  for (int i = 0; i < 2; i++) vidClose(vp[i]);
  memset(&med, 0, sizeof med);                                // o índice das imagens e animações saiu da NVS junto ("tkmed")
  med.ver = MED_VER;
  if (medSize) medErase(0);
  noSaveOnRestart = true;
}
static void dropOtherLogins(const BleClient* keep) {           // os outros aparelhos conectados precisam entrar de novo
  for (int i = 0; i < BLE_MAX_CLIENTS; i++) {
    BleClient& o = clients[i];
    if (!o.used || &o == keep || !o.authed) continue;
    o.authed = false;
    o.since = millis();
    sendClient(o, "{\"t\":\"err\",\"err\":\"auth\"}");
  }
}

static void handleCommand(BleClient& c, const String& line) {
  int sp = line.indexOf(' ');
  String verb = sp < 0 ? line : line.substring(0, sp);
  String args = sp < 0 ? String() : line.substring(sp + 1);
  uint32_t wait = 0;

  // ----- Antes do login: só o desafio e a resposta -----
  if (verb == "nonce") {
    if (isLocked(wait)) { sendClient(c, "{\"t\":\"locked\",\"wait\":" + String(wait) + "}"); return; }
    nonceCreate(c);
    sendClient(c, String("{\"t\":\"nonce\",\"v\":") + PROTOCOL_VERSION + ",\"salt\":\"" + authSalt + "\",\"nonce\":\"" + c.nonce + "\"}");
    return;
  }
  if (verb == "auth") {
    if (isLocked(wait)) { sendClient(c, "{\"t\":\"auth\",\"ok\":0,\"wait\":" + String(wait) + "}"); return; }
    char n[33];
    if (!nonceTake(c, n)) { sendClient(c, "{\"t\":\"auth\",\"ok\":0,\"err\":\"nonce\"}"); return; }
    uint8_t key[32];
    bool userOk  = constEq(argGet(args, "u").c_str(), authUser.c_str());
    bool proofOk = fromHex(authKeyHex, key, 32) && checkMac(key, String("auth|") + n, argGet(args, "r"));
    if (userOk && proofOk) {
      authFails = 0; lockActive = false;
      c.authed = true;
      sendClient(c, "{\"t\":\"auth\",\"ok\":1}");
      sendAll(c);
    } else {
      registerFail();
      isLocked(wait);
      sendClient(c, "{\"t\":\"auth\",\"ok\":0,\"wait\":" + String(wait) + "}");
    }
    return;
  }
  if (!c.authed) { sendClient(c, "{\"t\":\"err\",\"err\":\"auth\"}"); return; }

  // ----- Depois do login -----
  if (xf.kind && (verb == "img" || verb == "imgdel" || verb == "passwd" || verb == "wifi" || verb == "viddel")) {
    sendClient(c, "{\"t\":\"" + verb + "\",\"ok\":0,\"err\":\"busy\"}");
    return;
  }
  if (verb == "all") {
    sendAll(c);
  } else if (verb == "status") {
    sendClient(c, statJson());
  } else if (verb == "cfg") {
    forEachPair(args, [&](const String& k, const String& v) { if (cfgApply(k, v)) dirtyCfg = true; });
    markChange();
    String j = cfgJson();
    broadcast(j, &c);
    sendClient(c, j);
  } else if (verb == "disp") {
    String ds = argGet(args, "d");
    int d = (ds == "1") ? 1 : 0;
    bool changed = false;
    forEachPair(args, [&](const String& k, const String& v) { if (k != "d" && dispApply(d, k, v)) changed = true; });
    if (changed) { dirtyDisp[d] = true; applyRotation(); markChange(); }
    broadcast(dispJson(d), &c);
  } else if (verb == "led") {
    bool changed = false;
    forEachPair(args, [&](const String& k, const String& v) { if (ledApply(k, v)) changed = true; });
    if (ledCfg.en && !ledPinOk(ledCfg.pin)) ledCfg.en = 0;      // pino já usado pelo display 2: a fita não liga
    if (changed) { if (ledCfg.en) ledSafePin = 0; dirtyLed = true; lastChange = millis(); }
    String j = ledJson();
    broadcast(j, &c);
    sendClient(c, j);
    broadcast(ioJson());                                          // a fita pode ter tomado (ou devolvido) o pad de um botão
  } else if (verb == "dia") {
    bool changed = false;
    forEachPair(args, [&](const String& k, const String& v) { if (diaApply(k, v)) changed = true; });
    if (changed) { dirtyDia = true; markChange(); }
    String j = diaJson();
    broadcast(j, &c);
    sendClient(c, j);
  } else if (verb == "io") {
    forEachPair(args, [&](const String& k, const String& v) { if (ioApply(k, v)) dirtyIo = true; });
    lastChange = millis();
    broadcast(ioJson());
  } else if (verb == "dclr") {                                    // apaga o registro de reinícios e do último travamento
    crashClear();
    broadcast(crashJson);
    broadcast(statJson());
  } else if (verb == "factory") {                                 // apaga tudo; exige uma prova com a senha: r = HMAC(K, "factory|" + nonce)
    char n[33]; uint8_t key[32];
    if (isLocked(wait)) { sendClient(c, "{\"t\":\"factory\",\"ok\":0,\"err\":\"locked\"}"); return; }
    if (!nonceTake(c, n)) { sendClient(c, "{\"t\":\"factory\",\"ok\":0,\"err\":\"nonce\"}"); return; }
    if (!fromHex(authKeyHex, key, 32) || !checkMac(key, String("factory|") + n, argGet(args, "r"))) { registerFail(); sendClient(c, "{\"t\":\"factory\",\"ok\":0,\"err\":\"creds\"}"); return; }
    xferEnd(nullptr);
    factoryWipe();
    sendClient(c, "{\"t\":\"factory\",\"ok\":1}");
    showNotice("Tudo apagado", "reiniciando", 20000, -1);
    requestRestart();
  } else if (verb == "ledtest") {
    ledTestReq = (argGet(args, "m") == "1") ? 2 : 1;
    sendClient(c, "{\"t\":\"ledtest\",\"ok\":1}");
  } else if (verb == "resetd") {
    int d = argGet(args, "d") == "1" ? 1 : 0;
    dispDefaults(dcfg[d]);
    dirtyDisp[d] = true;
    applyRotation();
    markChange();
    String j = dispJson(d);
    broadcast(j, &c);
    sendClient(c, j);
  } else if (verb == "fetch") {
    fetchNow = true;
    sendClient(c, "{\"t\":\"fetch\",\"ok\":1}");
  } else if (verb == "scan") {
    scanHandle = c.handle;
    scanCount = -1;
    scanReq = true;
  } else if (verb == "wifi") {
    const char* err = wifiSetFromCommand(c, args, wait);
    if (err) { sendClient(c, String("{\"t\":\"wifi\",\"ok\":0,\"err\":\"") + err + "\",\"wait\":" + String(wait) + "}"); return; }
    sendClient(c, "{\"t\":\"wifi\",\"ok\":1}");
    broadcast(cfgJson());
  } else if (verb == "wifi_clear") {
    xSemaphoreTake(cfgMux, portMAX_DELAY);
    wifiSsid[0] = 0; wifiPass[0] = 0;
    xSemaphoreGive(cfgMux);
    wifiSave();
    wifiApply = true;                                             // o último número conhecido continua na tela
    markChange();
    String j = cfgJson();
    broadcast(j, &c);
    sendClient(c, j);
  } else if (verb == "passwd") {
    const char* err = authChangePassword(c, argGet(args, "nu"), argGet(args, "ns"), argGet(args, "c"), argGet(args, "r"), wait);
    if (err) { sendClient(c, String("{\"t\":\"passwd\",\"ok\":0,\"err\":\"") + err + "\",\"wait\":" + String(wait) + "}"); return; }
    sendClient(c, "{\"t\":\"passwd\",\"ok\":1}");
    dropOtherLogins(&c);
    broadcast(cfgJson());
  } else if (verb == "name") {
    bool ok = nameSet(argGet(args, "h"));
    sendClient(c, String("{\"t\":\"name\",\"ok\":") + (ok ? "1" : "0") + "}");
    if (ok) broadcast(cfgJson());
  } else if (verb == "vid") {
    vidUpBegin(c, args);
  } else if (verb == "vid_abort") {
    if (xf.kind == X_VID && c.handle == xf.handle) xferEnd(nullptr);
  } else if (verb == "viddel") {
    String sv = argGet(args, "s");
    int si = intText(sv) ? (int)sv.toInt() : 0;
    if (si >= 1 && si <= NUM_VIDS && fsOk) {
      vidDropSlot(si);
      medDrop(MED_VID(si));
      statDirty = true;
      markChange();
    }
  } else if (verb == "ota") {
    otaBegin(c, args);
  } else if (verb == "ota_abort") {
    if (xf.kind == X_OTA && c.handle == xf.handle) xferEnd(nullptr);
  } else if (verb == "img") {
    upBegin(c, args);
  } else if (verb == "img_abort") {
    if (xf.kind == X_IMG && c.handle == xf.handle) xferEnd(nullptr);
  } else if (verb == "imgdel") {
    String s = argGet(args, "s");
    int si = intText(s) ? (int)s.toInt() : 0;
    if (si >= 1 && si <= NUM_SLOTS && fsOk) {
      medDrop(MED_IMG(si));
      imgVer++;
      statDirty = true;
      markChange();
    }
  } else if (verb == "reboot") {
    requestRestart();
  } else if (verb == "logout") {
    c.authed = false;
    c.since = millis();
    sendClient(c, "{\"t\":\"logout\",\"ok\":1}");
  }
}

// ----- Avisos do NimBLE (rodam na tarefa do Bluetooth): vão para uma fila e são tratados no loop() -----
static void queueEvent(uint8_t type, uint16_t handle, char* data, int16_t arg = 0) {
  BleEvent e = {type, handle, data, arg};
  if (xQueueSend(bleQueue, &e, pdMS_TO_TICKS(50)) != pdTRUE && data) free(data);
}
class ServerCb : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* s, NimBLEConnInfo& info) override {
    s->updateConnParams(info.getConnHandle(), BLE_CONN_MIN_INTERVAL, BLE_CONN_MAX_INTERVAL, 0, BLE_SUP_TIMEOUT);
    queueEvent(Q_CONNECT, info.getConnHandle(), nullptr);
  }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo& info, int reason) override {
    BleClient* c = clientByHandle(info.getConnHandle());
    if (c) c->authed = false;                                     // já aqui: o número da conexão pode ser reaproveitado antes de o loop() ver o aviso
    queueEvent(Q_DISCONNECT, info.getConnHandle(), nullptr, (int16_t)reason);   // o texto do log sai no loop(): a tarefa do Bluetooth tem pilha pequena
  }
};
class CmdCb : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& info) override {
    NimBLEAttValue v = ch->getValue();
    if (v.length() == 0 || v.length() > CMD_MAX_LEN) return;
    char* copy = (char*)malloc(v.length() + 1);
    if (!copy) return;
    memcpy(copy, v.data(), v.length());
    copy[v.length()] = 0;
    queueEvent(Q_COMMAND, info.getConnHandle(), copy);
  }
};
class ImgCb : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& info) override {
    BleClient* c = clientByHandle(info.getConnHandle());
    if (!c || !c->authed) return;
    NimBLEAttValue v = ch->getValue();
    xferPacket(X_IMG, info.getConnHandle(), v.data(), v.length());
  }
};
static ServerCb serverCb;
static CmdCb    cmdCb;
class OtaCb : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& info) override {
    BleClient* c = clientByHandle(info.getConnHandle());
    if (!c || !c->authed) return;
    NimBLEAttValue v = ch->getValue();
    xferPacket(X_OTA, info.getConnHandle(), v.data(), v.length());
  }
};
class VidCb : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& info) override {
    BleClient* c = clientByHandle(info.getConnHandle());
    if (!c || !c->authed) return;
    NimBLEAttValue v = ch->getValue();
    xferPacket(X_VID, info.getConnHandle(), v.data(), v.length());
  }
};
static ImgCb    imgCb;
static OtaCb    otaCb;
static VidCb    vidCb;

static void bleSetup() {
  if (!bleQueue) bleQueue = xQueueCreate(24, sizeof(BleEvent));
  NimBLEDevice::init(bleName.c_str());
  NimBLEDevice::setMTU(517);
  NimBLEDevice::setPower((int8_t)BLE_TX_DBM);
  bleServer = NimBLEDevice::createServer();
  bleServer->setCallbacks(&serverCb, false);
  NimBLEService* svc = bleServer->createService(UUID_SERVICE);
  svc->createCharacteristic(UUID_CMD, NIMBLE_PROPERTY::WRITE, CMD_MAX_LEN)->setCallbacks(&cmdCb);
  chEvt = svc->createCharacteristic(UUID_EVT, NIMBLE_PROPERTY::NOTIFY);
  svc->createCharacteristic(UUID_IMG, NIMBLE_PROPERTY::WRITE, 512)->setCallbacks(&imgCb);
  svc->createCharacteristic(UUID_OTA, NIMBLE_PROPERTY::WRITE, 512)->setCallbacks(&otaCb);
  svc->createCharacteristic(UUID_VID, NIMBLE_PROPERTY::WRITE, 512)->setCallbacks(&vidCb);
  bleServer->start();
  advSetup();
}
static void bleParkTick() {                                  // no loop(): atende o pedido da tarefa de rede (veja doFetch)
  if (blePark == PARK_ASK) {
    bool any = xf.kind != X_NONE || restartReq;
    for (int i = 0; i < BLE_MAX_CLIENTS; i++) if (clients[i].used) any = true;
    if (any || bleServer->getConnectedCount() > 0) { blePark = PARK_NO; return; }
    chEvt = nullptr; bleServer = nullptr;
    bool ok = NimBLEDevice::deinit(true);
    DLOG("BLE: desligado para a leitura (%d), heap=%u maior=%u\n", (int)ok, (unsigned)ESP.getFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    if (!ok) { blePark = PARK_NO; restartReq = true; restartAt = millis(); return; }      // não desligou direito: reiniciar é o caminho seguro
    blePark = PARK_OFF;
  } else if (blePark == PARK_BACK) {
    bleSetup();
    DLOG("BLE: ligado de novo, heap=%u\n", (unsigned)ESP.getFreeHeap());
    blePark = PARK_NO;
  }
}
static void dropClient(BleClient& c) {
  if (xf.kind && c.handle == xf.handle) xferEnd(nullptr);   // caiu no meio do envio: descarta (o que já estava gravado fica intacto)
  c.used = false;
  c.authed = false;
}
static void bleTick() {
  bleParkTick();
  if (!bleServer) return;                                    // desligado por alguns segundos, para a leitura do TikTok
  BleEvent e;
  int budget = 8;                                            // não deixa uma rajada parar a tela
  while (budget-- > 0 && xQueueReceive(bleQueue, &e, 0) == pdTRUE) {
    BleClient* c = clientByHandle(e.handle);
    if (e.type == Q_CONNECT) {
      DLOG("BLE: conectou (handle %u)\n", (unsigned)e.handle);
      if (!c) for (int i = 0; i < BLE_MAX_CLIENTS; i++) if (!clients[i].used) { c = &clients[i]; break; }
      if (!c) { bleServer->disconnect(e.handle); continue; }
      c->authed = false; c->nonce[0] = 0; c->handle = e.handle; c->since = millis(); c->used = true;
    } else if (e.type == Q_DISCONNECT) {
      DLOG("BLE: desconectou (handle %u, motivo %d) wifi=%d heap=%u\n", (unsigned)e.handle, (int)e.arg, (int)wifiSt, (unsigned)ESP.getFreeHeap());
      if (c) dropClient(*c);
    } else {
      if (c) handleCommand(*c, String(e.data));
      free(e.data);
    }
  }
  // resultado da busca de redes
  if (scanCount >= 0) {
    BleClient* c = clientByHandle(scanHandle);
    int n = scanCount;
    scanCount = -1;
    if (c && c->authed) {
      String j = "{\"t\":\"scan\",\"l\":[";
      for (int i = 0; i < n; i++) {
        if (i) j += ",";
        j += "[\"" + textToHex(scanList[i].ssid) + "\"," + String((int)scanList[i].rssi) + "," + String((int)scanList[i].enc) + "]";
      }
      j += "]}";
      sendClient(*c, j);
    }
  }
  static uint32_t lastCheck = 0, lastStat = 0;
  uint32_t now = millis();
  if (statDirty || now - lastStat > 4000UL) {
    statDirty = false;
    lastStat = now;
    bool any = false;
    for (int i = 0; i < BLE_MAX_CLIENTS; i++) if (clients[i].used && clients[i].authed) any = true;
    if (any && !memTight()) broadcast(statJson());
  }
  if (now - lastCheck < 1000) return;
  lastCheck = now;
  int used = 0;
  for (int i = 0; i < BLE_MAX_CLIENTS; i++) {
    BleClient& c = clients[i];
    if (!c.used) continue;
    ble_gap_conn_desc d;
    if (ble_gap_conn_find(c.handle, &d) != 0) { dropClient(c); continue; }
    if (!c.authed && now - c.since > BLE_AUTH_TIMEOUT_MS) bleServer->disconnect(c.handle);
    used++;
  }
  static uint8_t advMiss = 0;
  if (used < BLE_MAX_CLIENTS) {                              // o anúncio para quando alguém conecta: volta enquanto houver vaga
    if (!advActive()) {
      advStart();
      if (++advMiss >= 5) { advMiss = 0; advSetup(); DLOG("BLE: anuncio parado por 5 s, refeito\n"); }
    } else advMiss = 0;
  }
}

// ---------------------------- Setup / Loop ----------------------------
static void currentTarget(uint32_t& v, bool& have) {
  if (cfg.src == 2) { v = cfg.man; have = true; }
  else { v = follVal; have = follHave; }
}

// ----- Tarefa que acende a fita -----
static const uint8_t LED_ORDERS[6][3] = {{1, 0, 2}, {0, 1, 2}, {2, 0, 1}, {1, 2, 0}, {0, 2, 1}, {2, 1, 0}};   // GRB, RGB, BRG, GBR, RBG, BGR (0=R 1=G 2=B)

// ----- Saída do sinal da fita -----
// O único SPI livre do C3 já é das telas. O sinal da fita sai pelo I2S com DMA: cada bit do LED vira 3 bits do I2S a 2,4 MHz (0 = 100, 1 = 110, ou
// seja, 0,4 µs/0,8 µs de nível alto). O quadro inteiro fica pronto na memória do DMA (2,5 KB) ANTES de começar a sair, então nenhuma interrupção do
// Wi-Fi ou do Bluetooth consegue atrasar um bit, mesmo com um núcleo só.
// Alternativa (LED_USE_I2S 0): RMT, que no C3 não tem DMA e pode falhar quando o rádio está ocupado.
#define LED_IDLE_BYTES   90                              // 300 µs em nível baixo antes e depois dos dados: os LEDs "travam" o que receberam e ficam prontos para o próximo quadro
#define LED_BUFS         5                               // 4 pedaços levam o quadro; o último é só silêncio
#define LED_BUF_FRAMES   (((LED_IDLE_BYTES * 2 + LED_MAX * 9) / (LED_BUFS - 1) + 3) / 4)       // 1 "frame" do I2S = 2 canais de 16 bits = 4 bytes
#define LED_TURN_MS      (LED_BUFS * LED_BUF_FRAMES * 32 / 2400 + 2)  // tempo de uma volta completa do DMA: depois dela, todos os pedaços já foram enviados e zerados
static uint8_t ledKind = 0;                              // 0 fechada, 1 I2S, 2 RMT
static i2s_chan_handle_t ledI2s = nullptr;
static bool ledRunning = false;
static uint32_t ledSentAt = 0;
#if !LED_USE_I2S
static rmt_data_t* ledRmtBuf = nullptr;
static int ledRmtCap = 0;
#endif
static uint8_t ledWire[LED_MAX * 3];                     // bytes na ordem em que vão para a fita (já com a ordem das cores)

// ===== LED_ENC_BEGIN =====
// Cada bit vira 3 bits (1 -> 110, 0 -> 100). O I2S manda palavras de 16 bits, do bit mais alto para o mais baixo: por isso a saída é montada em
// uint16_t, e não em bytes. Devolve quantas palavras usou.
static size_t ledEncode16(uint16_t* out, const uint8_t* wire, size_t nbytes) {
  size_t o = 0;
  uint32_t acc = 0;
  int nb = 0;
  for (size_t i = 0; i < nbytes; i++) {
    uint8_t v = wire[i];
    for (int b = 7; b >= 0; b--) {
      acc = (acc << 3) | (((v >> b) & 1) ? 6u : 4u);
      nb += 3;
      if (nb >= 16) { out[o++] = (uint16_t)(acc >> (nb - 16)); nb -= 16; }
    }
  }
  if (nb) out[o++] = (uint16_t)(acc << (16 - nb));
  return o;
}
// ===== LED_ENC_END =====
#if LED_USE_I2S
static bool ledI2sOpen(int pin) {
  i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  cc.dma_desc_num = LED_BUFS;
  cc.dma_frame_num = LED_BUF_FRAMES;
  cc.auto_clear = true;                                  // cada pedaço é zerado depois de enviado: entre um quadro e outro a linha fica em nível baixo
  if (i2s_new_channel(&cc, &ledI2s, nullptr) != ESP_OK) { ledI2s = nullptr; return false; }
  i2s_std_config_t sc = {};
  i2s_std_clk_config_t clk = I2S_STD_CLK_DEFAULT_CONFIG(75000);                                  // 75.000 x 32 bits = 2,4 MHz
  i2s_std_slot_config_t slot = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  sc.clk_cfg = clk; sc.slot_cfg = slot;
  sc.gpio_cfg.mclk = I2S_GPIO_UNUSED; sc.gpio_cfg.bclk = I2S_GPIO_UNUSED; sc.gpio_cfg.ws = I2S_GPIO_UNUSED; sc.gpio_cfg.din = I2S_GPIO_UNUSED;
  sc.gpio_cfg.dout = (gpio_num_t)pin;                    // só a linha de dados sai da placa
  if (i2s_channel_init_std_mode(ledI2s, &sc) != ESP_OK) { i2s_del_channel(ledI2s); ledI2s = nullptr; return false; }
  ledRunning = false;
  ledKind = 1;
  return true;
}
#endif
static bool ledOutOpen(int pin) {
  memset(ledWire, 0, sizeof ledWire);
#if LED_USE_I2S
  if (!ledI2sOpen(pin)) return false;
#else
  if (!rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, 10 * 1000 * 1000)) return false;
  ledKind = 2;
#endif
  DLOG("LED: saida por %s no GPIO%d\n", ledKind == 1 ? "I2S+DMA" : "RMT", pin);
  return true;
}
static void ledI2sStop() {                               // espera o quadro anterior sair e para o canal
  if (!ledRunning) return;
  uint32_t gone = millis() - ledSentAt;
  if (gone < LED_TURN_MS) vTaskDelay(pdMS_TO_TICKS(LED_TURN_MS - gone));
  i2s_channel_disable(ledI2s);
  ledRunning = false;
}
static void ledOutSend(int pin, int npx) {               // envia npx LEDs de ledWire
  if (ledKind == 1) {
    ledI2sStop();
    uint16_t w[60] = {};                                 // 40 bytes da fita de cada vez viram 120 bytes do I2S
    size_t done = 0;
    bool ok = i2s_channel_preload_data(ledI2s, w, LED_IDLE_BYTES, &done) == ESP_OK;
    for (int i = 0; ok && i < npx * 3; i += 40) {
      int n = npx * 3 - i < 40 ? npx * 3 - i : 40;
      size_t len = ledEncode16(w, ledWire + i, (size_t)n) * 2;
      ok = i2s_channel_preload_data(ledI2s, w, len, &done) == ESP_OK && done == len;
    }
    if (i2s_channel_enable(ledI2s) == ESP_OK) { ledRunning = true; ledSentAt = millis(); }
  }
#if !LED_USE_I2S
  if (ledKind == 2) {
    int items = npx * 24;
    if (items > ledRmtCap) {
      free(ledRmtBuf);
      ledRmtBuf = (rmt_data_t*)malloc(sizeof(rmt_data_t) * items);
      ledRmtCap = ledRmtBuf ? items : 0;
      if (!ledRmtBuf) return;
    }
    for (int i = 0; i < npx * 3; i++)
      for (int bit = 0; bit < 8; bit++) {
        rmt_data_t& d = ledRmtBuf[i * 8 + bit];
        bool one = ledWire[i] & (0x80 >> bit);
        d.level0 = 1; d.duration0 = one ? 8 : 4;         // 10 MHz: 0,8 µs / 0,4 µs
        d.level1 = 0; d.duration1 = one ? 5 : 9;
      }
    rmtWrite(pin, ledRmtBuf, items, 100);
  }
#else
  (void)pin;
#endif
}
static void ledOutBlank(int pin) {                       // apaga todos os LEDs que a fita possa ter (até LED_MAX)
  memset(ledWire, 0, sizeof ledWire);
  for (int k = 0; k < 2; k++) ledOutSend(pin, LED_MAX);
}
static void ledOutClose(int pin) {
  if (ledKind == 1) {
    ledI2sStop();
    i2s_del_channel(ledI2s); ledI2s = nullptr;
  }
#if !LED_USE_I2S
  if (ledKind == 2) {
    rmtDeinit(pin);
    free(ledRmtBuf); ledRmtBuf = nullptr; ledRmtCap = 0;
  }
#endif
  if (ledKind) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }        // mantém a linha em nível baixo (um fio solto poderia acender LEDs ao acaso)
  ledKind = 0;
}
// ===== LED_LIMIT_BEGIN =====
// Limite de corrente: estima o consumo do quadro (20 mA por cor no máximo, mais 1 mA por LED ligado à toa) e, se passar do limite, escurece o
// quadro inteiro na mesma proporção. Evita que a fonte caia (e a placa reinicie) quando a fita fica toda branca.
static uint32_t ledFrameMa(const uint8_t* w, int npx) {
  uint32_t sum = 0;
  for (int i = 0; i < npx * 3; i++) sum += w[i];
  return sum * 20 / 255 + (uint32_t)npx;
}
static void ledLimit(uint8_t* w, int npx, uint32_t maxMa) {
  if (!maxMa) return;
  uint32_t idle = (uint32_t)npx, ma = ledFrameMa(w, npx);
  if (ma <= maxMa) return;
  uint32_t room = maxMa > idle ? maxMa - idle : 0, k = room * 256 / (ma - idle);       // ma > maxMa garante ma > idle quando há folga
  for (int i = 0; i < npx * 3; i++) w[i] = (uint8_t)(w[i] * k / 256);
}
// ===== LED_LIMIT_END =====
static uint8_t gammaLut[256];
static void ledTask(void*) {
  for (int i = 0; i < 256; i++) gammaLut[i] = (uint8_t)(powf(i / 255.0f, 2.2f) * 255.0f + 0.5f);
  TickType_t wake = xTaskGetTickCount();
  uint32_t epoch = valEpoch;
  int curPin = -1;
  uint16_t lastN = 0, blankTo = 0;                       // quantidade enviada antes; até onde ainda precisa apagar
  uint8_t blankFrames = 0;                               // quantos quadros ainda levam os LEDs "além do fim" apagados
  bool guardOn = false;                                  // um pino novo está "em prova" (marca "gp" gravada)
  uint32_t guardAt = 0;
  auto guardClear = [&](bool good) {                     // good = o pino aguentou 10 s: vira o último pino bom
    Preferences g; g.begin("tkled", false);
    g.putUChar("gp", 0);
    if (good && curPin >= 0) g.putUChar("lg", (uint8_t)curPin);
    g.end(); guardOn = false;
  };
  bool haveLast = false;
  uint32_t lastVal = 0, celStart = 0, lastDia = 0;
  bool celOn = false, celStrong = false, haveDia = false;
  for (;;) {
    LedCfg lc = ledCfg;
    if (safeMode) lc.en = 0;
    uint32_t now = millis();
    if (epoch != valEpoch) { epoch = valEpoch; haveLast = false; }      // outro perfil: a diferença entre os números não é "seguidor novo"
    // detecta seguidores novos (e marcos) para a comemoração
    uint32_t tv; bool th;
    currentTarget(tv, th);
    if (th) {
      if (haveLast && tv > lastVal && lc.cel) {
        bool strong = lc.mstep > 0 && (tv / lc.mstep) > (lastVal / lc.mstep);   // passou de um marco (1000, 2000...)
        if (!celOn) { celOn = true; celStart = now; celStrong = strong; }
        else if (strong && !celStrong) { celStart = now; celStrong = true; }
        else if (strong == celStrong) celStart = now;                           // mais seguidores no meio da festa: recomeça
      }
      lastVal = tv; haveLast = true;
    }
    uint32_t dv = diaNow;                                   // Diamantes digitados: se subiram, também comemora
    if (haveDia && dv > lastDia && lc.cel && dia.cel) {
      bool strong = dia.ms > 0 && (dv / dia.ms) > (lastDia / dia.ms);
      if (!celOn) { celOn = true; celStart = now; celStrong = strong; }
      else if (strong && !celStrong) { celStart = now; celStrong = true; }
      else if (strong == celStrong) celStart = now;
    }
    lastDia = dv; haveDia = true;
    uint8_t req = ledTestReq;
    if (req) { ledTestReq = 0; celOn = true; celStart = now; celStrong = (req == 2); }
    if (celOn && now - celStart >= ledCelDur(celStrong)) celOn = false;

    if (!lc.en) {
      if (guardOn) guardClear(false);                    // desligada antes de provar o pino: não é pino bom nem ruim
      if (curPin >= 0) {                                 // desligou: apaga a fita inteira (até LED_MAX) e solta o pino
        ledOutBlank(curPin);
        ledOutClose(curPin); curPin = -1; lastN = 0;
        ledPinInUse = -1;
      }
      vTaskDelay(pdMS_TO_TICKS(100));
      wake = xTaskGetTickCount();
      continue;
    }
    if (curPin != lc.pin) {
      if (curPin >= 0) { ledOutBlank(curPin); ledOutClose(curPin); }
      curPin = -1; ledPinInUse = -1;
      if (guardOn) guardClear(false);
      {                                                  // pino diferente do último que funcionou: deixa a marca ANTES de mexer nele
        Preferences g; g.begin("tkled", false);
        if (g.getUChar("lg", 255) != lc.pin) { g.putUChar("gp", 1); guardOn = true; guardAt = millis(); }
        g.end();
      }
      if (!ledOutOpen(lc.pin)) { DLOG("LED: nao foi possivel abrir a saida no pino %d\n", lc.pin); if (guardOn) guardClear(false); vTaskDelay(pdMS_TO_TICKS(1000)); wake = xTaskGetTickCount(); continue; }
      curPin = lc.pin; ledPinInUse = (int8_t)curPin; lastN = 0;                        // fita/pino novo: o 1º quadro apaga tudo o que houver além da quantidade
    }
    if (guardOn && millis() - guardAt > 10000) guardClear(true);
    // LEDs além da quantidade configurada precisam receber "preto", senão ficam com a última cor (a fita só muda o que recebe).
    // No início, ou quando a quantidade diminui, os próximos quadros levam também esses LEDs, apagados.
    if (lastN == 0) { blankTo = LED_MAX; blankFrames = 4; }
    else if (lc.n < lastN) { blankTo = (blankFrames > 0 && blankTo > lastN) ? blankTo : lastN; blankFrames = 4; }
    lastN = lc.n;
    int sendN = lc.n;
    if (blankFrames > 0) { if ((int)blankTo > sendN) sendN = blankTo; if (sendN > LED_MAX) sendN = LED_MAX; blankFrames--; }
    LedFxParams fp;
    fp.fx = lc.fx; fp.speed = lc.speed; fp.rev = lc.rev; fp.c1 = lc.c1; fp.c2 = lc.c2; fp.val = tv; fp.goal = lc.goal;
    if (!th) fp.val = 0;
    uint32_t tc = celOn ? now - celStart : 0;
    const uint8_t* ord = LED_ORDERS[lc.order > 5 ? 0 : lc.order];
    for (int i = 0; i < lc.n; i++) {
      uint32_t c = ledCompose(fp, i, lc.n, now, celOn, tc, celStrong);
      uint32_t rr = (c >> 16) & 255, gg = (c >> 8) & 255, bb = c & 255;
      if (lc.gm) { rr = gammaLut[rr]; gg = gammaLut[gg]; bb = gammaLut[bb]; }
      uint8_t ch[3] = {(uint8_t)(rr * lc.bri / 255), (uint8_t)(gg * lc.bri / 255), (uint8_t)(bb * lc.bri / 255)};
      for (int b = 0; b < 3; b++) ledWire[i * 3 + b] = ch[ord[b]];
    }
    ledLimit(ledWire, lc.n, lc.ma);
    if (sendN > lc.n) memset(ledWire + lc.n * 3, 0, (size_t)(sendN - lc.n) * 3);
    ledOutSend(curPin, sendN);
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(25));       // 40 quadros por segundo em ritmo constante, qualquer que seja o tempo gasto na conta
  }
}

// ----- Botões S1 e S2 -----
static const char* const FX_NAMES[] = {"apagado", "cor fixa", "TikTok", "respiração", "arco-íris", "cometa", "meta", "estrelas"};
static void doAction(uint8_t a) {
  switch (a) {
    case ACT_FETCH: fetchNow = true; showNotice("Atualizando", "seguidores", 1500, -1); break;
    case ACT_VIEW: viewFlip = !viewFlip; needRender = true; break;
    case ACT_STRIP:
      if (!ledCfg.en && !ledPinOk(ledCfg.pin)) { showNotice("Fita de LEDs", "pino em uso", 2000, -1); break; }
      ledCfg.en = !ledCfg.en; dirtyLed = true; lastChange = millis();
      showNotice("Fita de LEDs", ledCfg.en ? "ligada" : "desligada", 1200, -1);
      broadcast(ledJson()); broadcast(ioJson());
      break;
    case ACT_FX:
      ledCfg.fx = ledCfg.fx >= 7 ? 1 : ledCfg.fx + 1; dirtyLed = true; lastChange = millis();
      showNotice("Efeito da fita", FX_NAMES[ledCfg.fx], 1200, -1);
      broadcast(ledJson());
      break;
    case ACT_BRI: {
      uint8_t nb = cfg.bri > 70 ? 70 : cfg.bri > 40 ? 40 : cfg.bri > 10 ? 10 : 100;
      xSemaphoreTake(cfgMux, portMAX_DELAY); cfg.bri = nb; xSemaphoreGive(cfgMux);
      dirtyCfg = true; markChange();
      showNotice("Brilho", (String(nb) + "%").c_str(), 1000, nb);
      broadcast(cfgJson());
      break;
    }
    case ACT_PARTY: ledTestReq = 2; break;
    case ACT_SCREEN: scrOff = !scrOff; needRender = true; break;
    case ACT_REBOOT: showNotice("Reiniciando", "", 5000, -1); requestRestart(); break;
    default: break;
  }
}
struct Btn { int8_t pin; uint8_t n; bool on, armed, raw, down, used; uint32_t tRaw, tDown; };
static Btn btn[2] = {{PIN_S1, 1, false, false, false, false, false, 0, 0}, {PIN_S2, 2, false, false, false, false, false, 0, 0}};
#define BTN_LONG_MS   800
#define BTN_RESET_MS  10000                              // S1 (BOOT) sozinho, ou S1 + S2 juntos, por este tempo: volta ao login de fábrica
static void btnTick(uint32_t now) {
  static bool both = false, done = false;
  static uint32_t bothAt = 0;
  static int shown = -1;
  for (int i = 0; i < 2; i++) {
    Btn& b = btn[i];
    if (!pinFree(b.pin)) { b.on = false; b.down = false; continue; }                 // pino emprestado à fita ou ao display 2, ou botão que não existe
    if (!b.on) { pinMode(b.pin, INPUT_PULLUP); b.on = true; b.armed = b.raw = b.down = false; b.tRaw = now; continue; }
    bool r = digitalRead(b.pin) == BTN_ACTIVE;
    if (r != b.raw) { b.raw = r; b.tRaw = now; }
    if (now - b.tRaw < 30) continue;                                                 // filtro de repique
    if (!b.armed) { if (!r) b.armed = true; continue; }                              // só vale depois de ser visto solto uma vez
    if (r && !b.down) { b.down = true; b.used = false; b.tDown = now; broadcast("{\"t\":\"btn\",\"n\":" + String(b.n) + ",\"d\":1}"); }
    else if (!r && b.down) {
      b.down = false;
      broadcast("{\"t\":\"btn\",\"n\":" + String(b.n) + ",\"d\":0}");
      if (!b.used) { bool lg = now - b.tDown >= BTN_LONG_MS; doAction(i == 0 ? (lg ? ioCfg.s1l : ioCfg.s1s) : (lg ? ioCfg.s2l : ioCfg.s2s)); }      // a função "reiniciar" só age ao soltar: senão não daria para segurar os 10 s do login de fábrica
    } else if (b.down && !b.used && !btn[1 - i].down && now - b.tDown >= BTN_LONG_MS && (i == 0 ? ioCfg.s1l : ioCfg.s2l) != ACT_REBOOT) { b.used = true; doAction(i == 0 ? ioCfg.s1l : ioCfg.s2l); }
  }
  if (btn[0].down && (btn[1].down || now - btn[0].tDown >= 3000)) {
    if (!both) { both = true; done = false; bothAt = now; shown = -1; }
    btn[0].used = btn[1].used = true;
    if (!btn[1].down) bothAt = btn[0].tDown;               // só o BOOT: os 10 s contam desde o começo
    uint32_t held = now - bothAt;
    int left = (int)((BTN_RESET_MS + 999 - (held < BTN_RESET_MS ? held : BTN_RESET_MS)) / 1000);
    if (!done && held >= BTN_RESET_MS) {
      done = true;
      authFactoryReset(); authCheckDefault();
      authFails = 0; lockActive = false;
      dropOtherLogins(nullptr);
      showNotice("Senha padrão", "admin / mudar123", 6000, 100);
    } else if (!done && held >= 2000 && left != shown) { shown = left; showNotice("Zerar a senha", ("em " + String(left) + " s").c_str(), 1500, (int)(held * 100 / BTN_RESET_MS)); }
  } else if (both) { both = false; if (!done) { noticeOn = false; needRender = true; } }
}
// ----- LED da placa -----
static void led1Tick(uint32_t now) {
  static bool on = false;
  static uint32_t lastV = 0, epoch = 0, partyAt = 0;
  static bool haveV = false, party = false;
  if (epoch != valEpoch) { epoch = valEpoch; haveV = false; }
  if (follHave) { if (haveV && follVal > lastV) { party = true; partyAt = now; } lastV = follVal; haveV = true; }
  if (party && now - partyAt > 10000) party = false;
  if (ioCfg.l1 == 0 || !pinFree(PIN_LED1)) { if (on) { on = false; if (pinFree(PIN_LED1)) pinMode(PIN_LED1, INPUT); } return; }
  if (!on) { pinMode(PIN_LED1, OUTPUT); on = true; }
  bool v = false;
  switch (ioCfg.l1) {
    case 1: v = wifiSt == 3 ? true : wifiSt == 2 ? (now / 250) % 2 == 0 : now % 2000 < 80; break;     // aceso: conectado; pisca rápido: conectando; piscadinha: sem Wi-Fi
    case 2: for (int i = 0; i < BLE_MAX_CLIENTS; i++) if (clients[i].used && clients[i].authed) v = true; break;
    case 3: v = party && (now / 120) % 2 == 0; break;
    case 4: v = true; break;
    case 5: v = fetchBusy && (now / 80) % 2 == 0; break;
  }
  digitalWrite(PIN_LED1, v != (ioCfg.li != 0) ? LED1_ON : !LED1_ON);
}

static const char* resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "ligou a energia";
    case ESP_RST_SW: return "reinicio por software";
    case ESP_RST_PANIC: return "ERRO DE PROGRAMA (panic)";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "WATCHDOG (programa travou)";
    case ESP_RST_BROWNOUT: return "QUEDA DE TENSAO (brownout)";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    case ESP_RST_USB: return "pela USB (gravacao ou monitor serial)";
    default: return "outro";
  }
}
void setup() {
#if DEBUG_SERIAL
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxBufferSize(512);
#endif
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(1);              // sem um Monitor Serial aberto, as mensagens são descartadas em vez de segurar o programa
#endif
  delay(50);
  DLOG("\n=== TikTok Followers Display %s (" BOARD_NAME ") ===\nUltimo reinicio: %s\n", FW_VERSION, resetReasonText());
#endif
  xferMux = xSemaphoreCreateMutex();
  rstLogBoot();
  safeMode = rstCrashLoop();
  otaUndone = esp_ota_get_last_invalid_partition() != nullptr;
  crashLoad();
#if BROWNOUT_DETECTOR == 0
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
#endif
#if CPU_MHZ != 160
  setCpuFrequencyMhz(CPU_MHZ);
#endif
  DLOG("Pacote ESP32: %s | Flash: %u MB | Heap livre: %u | Maior bloco: %u | Nucleo %d MHz\n", ESP.getSdkVersion(), (unsigned)(ESP.getFlashChipSize() / 1048576UL),
       (unsigned)ESP.getFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (int)getCpuFrequencyMhz());
  cfgMux = xSemaphoreCreateMutex();
  cfgLoad();
  dispLoad(0);
  dispLoad(1);
  wifiLoad();
  wpmLoad();
  diaLoad();
  dVal = dia.v;
  ledLoad();
  ioLoad();
  nameLoad();
  medInit();
  if (!fsOk) DLOG("ATENCAO: particao de imagens nao encontrada. Na IDE: Partition Scheme > Custom, com o partitions.csv na pasta do .ino.\n");
  displaysInit();
  lastLoad(cfg.user, cfg.src);             // mostra já o último número conhecido deste perfil
  currentTarget(shownTarget, shownHave);
  dispVal = shownTarget;
  if (safeMode) { DLOG("MODO SEGURO: 3 reinicios por defeito seguidos. Fita e animacoes desligadas.\n"); showNotice("Modo seguro", "veja a página", 8000, -1); }
  renderAll(true, true, shownTarget, shownHave);
  authLoad();
  bleSetup();                              // antes do Wi-Fi: o Bluetooth precisa de blocos maiores, e agora a memória ainda está inteira
  xTaskCreate(ledTask, "led", LED_STACK_BYTES, nullptr, 2, &hLed);
  xTaskCreate(netTask, "net", NET_STACK_BYTES, nullptr, 1, &hNet);
  // Vigia: se o programa principal parar, o ESP32 reinicia em vez de ficar congelado, e registra onde parou.
  esp_task_wdt_config_t wc = {};
  wc.timeout_ms = WDT_TIMEOUT_MS; wc.idle_core_mask = 0; wc.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&wc) == ESP_OK) enableLoopWDT();
}

void loop() {
  {                                                  // uma vez por segundo: guarda na RTC há quanto tempo está ligada e o menor valor de memória livre
    static uint32_t lr = 0;
    uint32_t t = millis();
    if (t - lr >= 1000) { lr = t; rstLog.curUp = t / 1000UL; rstLog.curMin = ESP.getMinFreeHeap(); }
  }
  bleTick();
  xferTick();
  if (restartReq && (int32_t)(millis() - restartAt) >= 0) {
    restartReq = false;
    otaConfirm();                                    // reinício pedido por nós não é defeito: não desfaz a atualização
    if (!noSaveOnRestart) {
      if (dirtyCfg) cfgSave();
      if (dirtyLed) ledSave();
      if (dirtyDia) diaSave();
      if (dirtyIo) ioSave();
      for (int i = 0; i < 2; i++) if (dirtyDisp[i]) dispSave(i);
    }
    for (int i = 0; i < BLE_MAX_CLIENTS; i++) if (clients[i].used) bleServer->disconnect(clients[i].handle);
    delay(300);
    ESP.restart();
  }

  // número a mostrar: com animação, ele "conta" do valor anterior até o novo
  uint32_t tv; bool th;
  currentTarget(tv, th);
  uint32_t now = millis();
  if (tv != shownTarget || th != shownHave) {
    if (cfg.anim && th && shownHave && tv != shownTarget) { animFrom = dispVal; animStart = now; animating = true; }
    else { dispVal = tv; animating = false; needRender = true; }
    shownTarget = tv; shownHave = th;
  }
  if (animating) {
    if (now - animStart >= 1200) animating = false;
    dispVal = countStep(animFrom, shownTarget, now - animStart, 1200);
    needRender = true;
  }
  {                                                  // Diamantes: conta até o valor novo e, se algum display alterna, troca de tela
    static uint32_t dShown = 0, dFrom = 0, dStart = 0, altAt = 0;
    static bool dInit = false;
    if (!dInit) { dShown = dia.v; dInit = true; altAt = now; }
    if (dia.v != dShown) {
      if (cfg.anim) { dFrom = dVal; dStart = now; dAnim = true; }
      else { dVal = dia.v; dAnim = false; needRender = true; }
      dShown = dia.v;
    }
    if (dAnim) {
      if (now - dStart >= 1200) dAnim = false;
      dVal = countStep(dFrom, dShown, now - dStart, 1200);
      needRender = true;
    }
    bool alt = dia.s0 == 2 || (cfg.mode != 0 && dia.s1 == 2);
    if (alt && now - altAt >= (uint32_t)dia.alt * 1000UL) { altAt = now; altPhase = !altPhase; needRender = true; }
    if (!alt && altPhase) { altPhase = false; needRender = true; }
  }
  btnTick(now);
  led1Tick(now);
  if (noticeOn && (int32_t)(now - noticeUntil) >= 0) { noticeOn = false; needRender = true; }
  if (!otaConfirmed && now > OTA_CONFIRM_MS) otaConfirm();
  if (!otaBusy) vidTick(now);
  {                                                  // arrumação da flash, um setor de cada vez, quando não há nada mais urgente
    static uint32_t lm = 0;
    static bool more = true;
    static uint32_t lastFree = 0;
    if (medFree() != lastFree) { lastFree = medFree(); more = true; }
    if (fsOk && more && !xf.kind && !fetchBusy && !animating && now - lm >= 250) { lm = now; more = medStep((uint8_t*)bandPx[0]); }
  }
#if DEBUG_SERIAL
  {                                                  // a cada 30 s: memória e pilhas (ajuda a achar vazamento ou falta de pilha)
    static uint32_t l30 = 0;
    if (now - l30 >= 30000UL) {
      l30 = now;
      DLOG("MEM t=%lus heap=%u min=%u maior=%u pilha_livre(loop/net/led)=%u/%u/%u wifi=%d rssi=%d\n", (unsigned long)(now / 1000), (unsigned)ESP.getFreeHeap(),
           (unsigned)ESP.getMinFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
           (unsigned)uxTaskGetStackHighWaterMark(NULL), (unsigned)stackLeft(hNet), (unsigned)stackLeft(hLed), (int)wifiSt, (int)(wifiSt == 3 ? WiFi.RSSI() : 0));
      if (jpgN) { DLOG("VID quadros=%u falhas=%u media=%uus\n", (unsigned)jpgN, (unsigned)jpgFail, (unsigned)(jpgUs / jpgN)); jpgUs = 0; jpgN = 0; jpgFail = 0; }
    }
  }
#endif
  if ((noticeOn || scrOff) && !needRender) needVid[0] = needVid[1] = false;      // aviso à vista ou telas apagadas: os quadros da animação esperam
  bool full = needRender && now - lastFrame >= ((animating || dAnim) ? 33UL : 60UL);
  bool va = needVid[0], vb = needVid[1];
  if (full || va || vb) {
    if (full) { needRender = false; lastFrame = now; }
    needVid[0] = needVid[1] = false;
    renderAll(full || va, full || vb, animating ? dispVal : shownTarget, shownHave);
  }

  // salva na memória flash 0,8 s depois da última alteração (sem desgastar: só grava quando você solta o controle)
  if (!noSaveOnRestart && (dirtyCfg || dirtyLed || dirtyDia || dirtyIo || dirtyDisp[0] || dirtyDisp[1]) && millis() - lastChange > 800) {
    if (dirtyCfg) { cfgSave(); dirtyCfg = false; }
    if (dirtyLed) { ledSave(); dirtyLed = false; }
    if (dirtyDia) { diaSave(); dirtyDia = false; }
    if (dirtyIo) { ioSave(); dirtyIo = false; }
    for (int i = 0; i < 2; i++) if (dirtyDisp[i]) { dispSave(i); dirtyDisp[i] = false; }
  }
  delay(2);
}
