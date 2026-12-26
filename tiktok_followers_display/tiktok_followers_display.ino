/*
  TikTok Followers Display
  Contador de seguidores do TikTok em até dois displays redondos GC9A01 (240x240), controlado por
  Bluetooth LE a partir de uma página Web (Web Bluetooth) hospedada, por exemplo, no GitHub Pages.
  O ESP32 usa o Wi-Fi só para buscar o número de seguidores; toda a configuração é feita por Bluetooth.

  O que o programa faz (versão 2.0.0):
    - mostra seguidores (lidos do TikTok), Diamantes (digitados na página) ou os dois alternando, em cada display;
    - personalização completa de cada tela (fontes, cores, fundo, imagens, animações GIF/vídeo, ícones, anéis, meta);
    - fita de LEDs endereçável (WS2812B, WS2811, NeoPixel) com efeitos e comemoração quando os números sobem;
    - botões S1 e S2 e o LED1 da própria placa, com função escolhida na página;
    - login e senha por desafio-resposta, Wi-Fi configurado pela página e atualização do firmware pelo ar (OTA), que
      volta sozinha para a versão anterior se a nova não funcionar;
    - diagnóstico na página: motivo de cada reinício, memória e o registro do último travamento.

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

  Hardware alvo: placa "LL-CARDIS-M V1.1" (ESP32-D0WD-V3, 16 MB de flash, 8 MB de PSRAM) com dois
  displays redondos "LL-CARDIS-D V1.1" (GC9A01, 240x240). Mapa de pinos (extraído do firmware original):
      SCK = GPIO14   MOSI = GPIO15   DC = GPIO26   RST = GPIO2   CS do display 1 = GPIO27
  Pads livres da placa (identificados na placa real; não há outros):
      P20 = GPIO13   P24 = GPIO4   S1 (KEY2) = GPIO22   S2 (KEY1) = GPIO19   LED1 = GPIO18
  Uso padrão: P20 = CS do display 2, P24 = dados da fita de LEDs, S1 e S2 = botões, LED1 = LED de aviso.
  CS do display 2: de fábrica os dois displays estão em paralelo (mesmo CS) e mostram a MESMA imagem. Para controlá-los
  de forma independente é preciso separar o CS de um deles (veja o README) e ligá-lo ao pad P20.
  NUNCA use o GPIO16 e o GPIO17: são o CS e o clock da PSRAM, e usá-los trava a placa.

  Pacote da placa (Gerenciador de Placas): "esp32" da Espressif, versão 4.0.0 (a usada no desenvolvimento).
  Bibliotecas necessárias (Gerenciador de Bibliotecas):
    - "LovyanGFX"        (lovyan03)
    - "NimBLE-Arduino"   (h2zero), versão 2.6.0 ou mais nova (a primeira que compila com o pacote 4.x)
  (WiFi, HTTPClient, WiFiClientSecure, Preferences e LittleFS já vêm com o suporte ao ESP32.)

  Configuração da placa na Arduino IDE:
    Placa: "ESP32 Dev Module"
    Flash Size: "16MB (128Mb)"
    PSRAM: "Enabled"   (necessário na prática: imagens, animações e a conexão segura com o TikTok usam a PSRAM)
    Partition Scheme: "Custom"  (usa o "partitions.csv" que acompanha o projeto e precisa estar na MESMA pasta deste .ino:
                      dois espaços de aplicativo de 3 MB, para a atualização pelo ar, e ~9,9 MB para imagens e animações).
                      Sem esse arquivo, use "8M with spiffs (3MB APP/1.5MB SPIFFS)". NÃO servem os esquemas "No OTA" nem "FATFS".
                      A tabela de partições só muda na gravação por cabo.
    Upload Speed: 230400 (ou 512000, se funcionar)

  Atualização do firmware pelo ar (OTA, por Bluetooth): na Arduino IDE use "Sketch > Exportar Binário Compilado"
  e, na página (aba Dispositivo), envie o arquivo  tiktok_followers_display.ino.bin  (NÃO o "merged", nem o
  "bootloader", nem o "partitions"). A primeira gravação ainda precisa ser por cabo. Não desligue a placa nos 30 s
  seguintes ao reinício: é o tempo que a versão nova tem para provar que funciona.

  Como usar:
    1) Grave o código (veja no README como colocar a placa em modo de gravação).
    2) Abra a página do projeto (pasta "docs", publicada no GitHub Pages) no Chrome ou no Edge (no iPhone, use o
       app Bluefy), toque em "Conectar por Bluetooth" e escolha "TikTok-Display".
    3) Login de fábrica: usuário "admin" / senha "mudar123" (troque na própria página, aba "Dispositivo").
       Esqueceu a senha? Segure S1 e S2 juntos por 10 segundos: a placa volta ao login de fábrica. (Sem os botões:
       coloque RESET_AUTH_ON_BOOT em 1, grave, entre, troque a senha e volte para 0.)

  SOBRE A FONTE DOS DADOS: o TikTok não oferece uma API gratuita e aberta para o número de seguidores. Por
  padrão o programa lê a página "embed" do perfil (tiktok.com/embed/@usuario), que traz o número embutido.
  Isso depende do TikTok servir essa página ao ESP32 e pode parar de funcionar a qualquer momento. Por isso
  existe também a fonte "URL personalizada" (qualquer endereço que devolva um JSON com o número) e o modo
  manual. Já o total de Diamantes NÃO é público: ele é digitado na aba "Diamantes" da página.
*/

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Update.h>
#include <LittleFS.h>
#include <esp_random.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <esp_app_desc.h>
#include <esp_ota_ops.h>            // confirma (ou desfaz) uma atualização pelo ar
#include <esp_task_wdt.h>
#include <driver/spi_master.h>      // saída da fita de LEDs por SPI + DMA (o SPI3 já é dos displays; a fita usa o SPI2)
#include <soc/soc.h>
#include <soc/rtc_cntl_reg.h>
#include <mbedtls/md.h>
#include <mbedtls/platform.h>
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
struct BgKey;
struct Btn;
class LGFX_Disp;
// O pacote ESP32 confirma toda atualização pelo ar assim que ela liga. Devolver true aqui adia isso: o loop() só confirma
// depois de OTA_CONFIRM_MS funcionando. Se a versão nova travar antes, o ESP32 volta sozinho para a anterior.
extern "C" bool verifyRollbackLater();
extern "C" bool verifyRollbackLater() { return true; }

// ====================== CONFIGURAÇÕES ======================
#define CPU_MHZ           240         // 240, 160 ou 80. Reduzir a velocidade do processador reduz o consumo (teste se o ESP32 reinicia ao rodar animações)
#define BROWNOUT_DETECTOR 1           // 0 = DESLIGA o detector de queda de tensão (SÓ PARA TESTE: se as reinicializações pararem, a causa é a alimentação)
#define LOOP_STACK_BYTES  16384       // pilha da tarefa principal (o padrão do Arduino é 8192)
#define CRASH_INFO        1           // 1 = mostra na página onde o programa travou da última vez (0 = desliga, se der erro ao compilar)
#define DEBUG_SERIAL      1           // 1 = escreve diagnósticos na serial (UART0, 115200). Ajuda a achar quedas e reinícios
#if DEBUG_SERIAL
#define DLOG(...) Serial.printf(__VA_ARGS__)
#else
#define DLOG(...) ((void)0)
#endif
#define FW_VERSION        "2.0.0"
#define PROTOCOL_VERSION  1

// ----- Pinos dos displays (placa LL-CARDIS-M V1.1) -----
#define PIN_SCK      14
#define PIN_MOSI     15
#define PIN_DC       26
#define PIN_RST       2
#define PIN_CS_A     27        // display 1

// ----- Pads livres da placa (não há outros) -----
#define PIN_P20      13
#define PIN_P24       4
#define PIN_S1       22        // botão S1 (KEY2)
#define PIN_S2       19        // botão S2 (KEY1)
#define PIN_LED1     18
#define BTN_ACTIVE   LOW       // nível lido com o botão apertado (os botões ligam o pino ao GND; o resistor é o interno do ESP32)
// Únicos pinos que a página oferece para o CS do display 2 e para a fita. GPIO16 e GPIO17 ficam de fora DE PROPÓSITO: são a PSRAM.
static const int8_t FREE_PINS[] = {PIN_P20, PIN_P24, PIN_S1, PIN_S2, PIN_LED1};
#ifndef DEFAULT_CS_B
#define DEFAULT_CS_B PIN_P20   // display 2 (padrão da 1ª vez; depois vale o que for escolhido na página). -1 = em paralelo com o 1
#endif
#define SPI_FREQ_HZ  30000000  // o firmware original usava 30 MHz. Se a imagem falhar, tente 20000000
#define PANEL_INVERT     true  // o GC9A01 normalmente precisa de inversão de cores
#define PANEL_RGB_ORDER  false // se vermelho e azul aparecerem trocados, mude para true

// ----- Bluetooth -----
#ifndef BLE_NAME
#define BLE_NAME "TikTok-Display"       // nome de fábrica (a página permite trocar; 1 a 20 bytes)
#endif
#define BLE_TX_DBM            9         // em dBm: de -12 a 9, de 3 em 3 (9 é o máximo deste ESP32)
#define BLE_CONN_MIN_INTERVAL 12        // em unidades de 1,25 ms (12 = 15 ms)
#define BLE_CONN_MAX_INTERVAL 24
#define BLE_MAX_CLIENTS       3         // 1 a 3
#define BLE_SUP_TIMEOUT       1000      // timeout de supervisão da conexão, em 10 ms (1000 = 10 s): aguenta as pausas do Wi-Fi
#define BLE_AUTH_TIMEOUT_MS   120000UL  // quem conecta e não faz login é desconectado depois disto

// ----- Login (desafio-resposta, a senha nunca trafega) -----
#define AUTH_DEFAULT_USER  "admin"      // login de FÁBRICA (a página permite trocar)
#define AUTH_DEFAULT_PASS  "mudar123"
#define RESET_AUTH_ON_BOOT 0            // 1 = volta ao login de fábrica no próximo boot

// ----- Dados -----
#define MIN_INTERVAL_S      15          // menor intervalo de atualização aceito (segundos). Não abuse: o TikTok pode bloquear
#define DEFAULT_INTERVAL_S  300
#define NUM_SLOTS           4           // imagens guardadas na memória flash (cada uma de até 240x240)
#define NUM_VIDS            4           // animações (GIF/vídeo) guardadas na flash
#define VID_MAX_FRAME       61440       // maior quadro JPEG aceito (bytes)
#define VID_MAX_FPS         30
#define HTTP_TIMEOUT_MS     12000
#define TLS_TIMEOUT_S       20          // o padrão da biblioteca é 120 s: uma conexão ruim deixava a placa 2 minutos parada
#define OTA_CONFIRM_MS      30000UL     // a versão nova precisa funcionar este tempo para ser confirmada
#define WDT_TIMEOUT_MS      20000       // se o programa principal parar por este tempo, o ESP32 reinicia e registra onde travou
#define WIFI_TX_POWER       WIFI_POWER_11dBm   // potência do Wi-Fi: menos picos de corrente e menos briga com o Bluetooth (WIFI_POWER_19_5dBm = máximo)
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
static void* psAlloc(size_t n) {
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  if (!p) p = malloc(n);
  return p;
}
// A memória interna é pouca (~100 KB livres com Wi-Fi e Bluetooth ligados) e é a única que o rádio pode usar. A conexão segura (TLS) com o
// TikTok reserva dois blocos de 16 KB mais ~30 KB durante a negociação, e as bibliotecas do pacote ESP32 pegam tudo isso da memória INTERNA.
// Era o que esgotava a memória e reiniciava a placa. Aqui o TLS passa a usar a PSRAM (8 MB), e os malloc() comuns acima de 1 KB também.
static bool tlsInPsram = false;
static void* tlsCalloc(size_t n, size_t sz) {
  void* p = heap_caps_calloc(n, sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : heap_caps_calloc(n, sz, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
#define MALLOC_INTERNAL_MAX 1024        // malloc() até este tamanho continua na memória interna, que é mais rápida
static void memSetup() {                // chamada no começo do setup(), antes de qualquer criptografia
  if (!psramFound()) return;
  heap_caps_malloc_extmem_enable(MALLOC_INTERNAL_MAX);
#if defined(MBEDTLS_PLATFORM_MEMORY) && !defined(MBEDTLS_PLATFORM_CALLOC_MACRO)
  tlsInPsram = mbedtls_platform_set_calloc_free(tlsCalloc, heap_caps_free) == 0;
#endif
}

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

// ---------------------------- Imagens (guardadas em arquivos na flash) ----------------------------
// Formato: 4 bytes (largura e altura, 16 bits cada, little-endian) + pixels RGB565 little-endian.
// A cor 0xF81F (magenta) é transparente. A página converte e envia as imagens por Bluetooth.
#define IMG_KEY 0xF81F
struct Img { uint16_t w, h; uint16_t* px; };
static Img imgs[NUM_SLOTS + 1];
static bool fsOk = false;

static void imgFree(int s) { if (imgs[s].px) { free(imgs[s].px); imgs[s].px = nullptr; } imgs[s].w = imgs[s].h = 0; }
static void imgLoad(int s) {
  imgFree(s);
  if (!fsOk) return;
  char path[16];
  snprintf(path, sizeof path, "/img%d.bin", s);
  File f = LittleFS.open(path, "r");
  if (!f) return;
  uint8_t hdr[4];
  if (f.read(hdr, 4) != 4) { f.close(); return; }
  uint16_t w = hdr[0] | (hdr[1] << 8), h = hdr[2] | (hdr[3] << 8);
  size_t bytes = (size_t)w * h * 2;
  if (w < 1 || h < 1 || w > 240 || h > 240 || (size_t)f.size() != bytes + 4) { f.close(); return; }
  uint16_t* px = (uint16_t*)psAlloc(bytes);
  if (px && f.read((uint8_t*)px, bytes) == bytes) { imgs[s].w = w; imgs[s].h = h; imgs[s].px = px; }
  else if (px) free(px);
  f.close();
}

// Espaço livre na memória de arquivos. O LittleFS percorre a partição inteira para calcular isso; antes era feito a cada 4 s, no meio da
// animação. Agora só é refeito quando um arquivo muda.
static uint32_t fsFree = 0;
static void fsRefresh() { fsFree = fsOk ? (uint32_t)(LittleFS.totalBytes() - LittleFS.usedBytes()) : 0; }

// ---------------------------- Animações (GIF / vídeo) ----------------------------
// Arquivo /vidN.tkv:  "TKV1", frames (u16 LE), fps (u8), 0  e depois, para cada quadro: tamanho (u32 LE) + JPEG
// (baseline, 240x240). A página converte o GIF/vídeo. O player lê um quadro por vez e o decodifica direto no sprite.
// ===== VID_BEGIN =====
struct VidInfo { uint16_t frames; uint8_t fps; uint32_t size; };
static VidInfo vidInfo[NUM_VIDS + 1];
static void vidPath(int s, char* out, size_t n) { snprintf(out, n, "/vid%d.tkv", s); }
static bool vidReadHeader(File& f, uint16_t& frames, uint8_t& fps) {
  uint8_t h[8];
  if (f.read(h, 8) != 8) return false;
  if (h[0] != 'T' || h[1] != 'K' || h[2] != 'V' || h[3] != '1') return false;
  frames = (uint16_t)(h[4] | (h[5] << 8)); fps = h[6];
  return frames >= 1 && fps >= 1 && fps <= VID_MAX_FPS;
}
static void vidInfoLoad(int s) {
  vidInfo[s].frames = 0; vidInfo[s].fps = 0; vidInfo[s].size = 0;
  if (!fsOk) return;
  char p[20];
  vidPath(s, p, sizeof p);
  File f = LittleFS.open(p, "r");
  if (!f) return;
  uint16_t fr = 0; uint8_t fp = 0;
  if (vidReadHeader(f, fr, fp)) { vidInfo[s].frames = fr; vidInfo[s].fps = fp; vidInfo[s].size = (uint32_t)f.size(); }
  f.close();
}
struct VidPlay { File f; uint8_t slot; uint8_t tried; uint16_t frames, idx; uint8_t fps; uint32_t nextAt; uint8_t* buf; uint32_t len; uint32_t retryAt; };
static VidPlay vp[2];                 // um player por display
static bool needVid[2] = {false, false};
static bool safeMode = false;         // a placa reiniciou por defeito 3 vezes seguidas logo depois de ligar: sem fita e sem animações
static void vidClose(VidPlay& p) { if (p.f) p.f.close(); p.slot = 0; p.len = 0; }
static bool vidOpen(VidPlay& p, int slot) {
  vidClose(p);
  if (!fsOk || slot < 1 || slot > NUM_VIDS || !vidInfo[slot].frames) return false;
  char path[20];
  vidPath(slot, path, sizeof path);
  p.f = LittleFS.open(path, "r");
  if (!p.f) return false;
  uint16_t fr = 0; uint8_t fp = 0;
  if (!vidReadHeader(p.f, fr, fp)) { p.f.close(); return false; }
  if (!p.buf) p.buf = (uint8_t*)psAlloc(VID_MAX_FRAME);
  if (!p.buf) { p.f.close(); return false; }
  p.slot = (uint8_t)slot; p.frames = fr; p.fps = fp; p.idx = 0; p.nextAt = millis(); p.len = 0;
  return true;
}
static bool vidNext(VidPlay& p) {
  for (int tries = 0; tries < 2; tries++) {
    if (p.idx >= p.frames) { p.f.seek(8); p.idx = 0; }          // fim: volta ao começo (repetição)
    uint8_t lb[4];
    if (p.f.read(lb, 4) != 4) { p.f.seek(8); p.idx = 0; continue; }
    uint32_t n = (uint32_t)lb[0] | ((uint32_t)lb[1] << 8) | ((uint32_t)lb[2] << 16) | ((uint32_t)lb[3] << 24);
    if (n == 0 || n > VID_MAX_FRAME) return false;
    if (p.f.read(p.buf, n) != n) return false;
    p.len = n; p.idx++;
    return true;
  }
  return false;
}
static void vidReset() { for (int i = 0; i < 2; i++) vp[i].tried = 255; }       // força reabrir os arquivos
static void vidDropSlot(int s) { for (int i = 0; i < 2; i++) if (vp[i].slot == s) vidClose(vp[i]); vidReset(); }
// Chamada a cada volta do loop(): abre/fecha o arquivo conforme a configuração e avança os quadros no ritmo do fps
static void vidTick(uint32_t now) {
  for (int i = 0; i < 2; i++) {
    VidPlay& p = vp[i];
    int want = (safeMode || (cfg.mode == 0 && i == 1)) ? 0 : dcfg[i].vid;      // no modo "iguais" só o player 0 trabalha
    bool again = want && !p.slot && p.retryAt && (int32_t)(now - p.retryAt) >= 0;   // a leitura falhou há 3 s: tenta reabrir
    if (want != p.tried || again) {
      p.tried = (uint8_t)want; p.retryAt = 0;
      if (want) vidOpen(p, want); else vidClose(p);
      needVid[i] = true;
    }
    if (!p.slot || (int32_t)(now - p.nextAt) < 0) continue;
    if (!vidNext(p)) { vidClose(p); p.retryAt = (now + 3000) | 1; needVid[i] = true; continue; }
    uint32_t step = 1000UL / p.fps;
    p.nextAt += step;
    if ((int32_t)(now - p.nextAt) > 200) p.nextAt = now + step;   // atrasou muito: não tenta "recuperar" quadros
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
// Quando o programa trava, o próprio ESP32 grava um "core dump" na partição "coredump". Aqui ele é resumido (tarefa, motivo e a lista de
// endereços do "backtrace") para a página mostrar, sem precisar de cabo nem do Monitor Serial.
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
    memcpy(task, cd->exc_task, 16); task[16] = 0;
    esp_app_get_elf_sha256(cur, sizeof cur);
    String j = "{\"t\":\"crash\",\"have\":1,\"task\":\"" + textToHex(task) + "\",\"why\":\"" + textToHex(why) + "\",\"cause\":" + String((unsigned long)cd->ex_info.exc_cause);
    snprintf(hx, sizeof hx, "%08lx", (unsigned long)cd->exc_pc);
    j += String(",\"pc\":\"") + hx + "\",\"bt\":[";
    for (uint32_t i = 0; i < cd->exc_bt_info.depth && i < 16; i++) {
      snprintf(hx, sizeof hx, "%08lx", (unsigned long)cd->exc_bt_info.bt[i]);
      j += String(i ? ",\"" : "\"") + hx + "\"";
    }
    char sha[9]; memcpy(sha, cd->app_elf_sha256, 8); sha[8] = 0;
    cur[8] = 0;
    j += String("],\"same\":") + (strncmp(sha, cur, 8) == 0 ? "1" : "0") + ",\"id\":\"" + textToHex(sha) + "\"}";      // same: o travamento foi nesta mesma versão?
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
static volatile bool     vidUp = false;           // envio de animação em andamento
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
  // Com o TLS na PSRAM, a memória interna só precisa de folga para o rádio e a rede. Sem PSRAM, o TLS precisa de blocos GRANDES e seguidos
  // (2 de ~16 KB): olhar só o total engana, porque com a memória fragmentada o total passa e a conexão falha.
  const uint32_t needFree = tlsInPsram ? 18000 : 48000, needBig = tlsInPsram ? 6000 : 20000;
  uint32_t freeNow = ESP.getFreeHeap(), bigNow = (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  if (freeNow < needFree || bigNow < needBig) { DLOG("FETCH adiado: memoria interna livre=%u maior_bloco=%u (precisa de %u e %u)\n", (unsigned)freeNow, (unsigned)bigNow, (unsigned)needFree, (unsigned)needBig); return 6; }
  WiFiClientSecure sec;
  WiFiClient plain;
  HTTPClient http;
  bool https = full.startsWith("https://");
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
static bool memTight() { return fetchBusy && ESP.getFreeHeap() < 24000; }   // aperto de memória: o resto do programa evita alocar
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
static int doFetch() { fetchBusy = true; int r = doFetchInner(); fetchBusy = false; return r; }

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

    if (wifiSt == 3 && src != 2 && !otaBusy && !vidUp && (fetchNow || due)) {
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
      c.spi_host = SPI3_HOST;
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
static LGFX_Disp* lcdB = nullptr;                // só existe se o CS do display 2 foi separado
static lgfx::LGFX_Sprite canvas(&lcdA);
static bool canvasOk = false;

// ===== DRAW_BEGIN =====
#define SCR       240
#define FB_BYTES  (SCR * SCR * 2)
static uint16_t* fb = nullptr;                   // pixels do sprite: RGB565 com os dois bytes trocados (a ordem em que vão para o display)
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
static inline uint32_t lerpRgb(uint32_t a, uint32_t b, int t /*0..256*/) {
  int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255;
  int br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
  return (uint32_t)(((ar + ((br - ar) * t >> 8)) << 16) | ((ag + ((bg - ag) * t >> 8)) << 8) | (ab + ((bb - ab) * t >> 8)));
}
// Cor -> pixel do sprite, com brilho e pontilhado ordenado 4x4. O display só mostra 32 a 64 tons por cor: sem o pontilhado, os degradês
// escuros aparecem em faixas.
static inline uint16_t ditherPix(uint32_t rgb, int x, int y) {
  static const uint8_t B[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  int t = B[y & 3][x & 3];
  int r = briLut[(rgb >> 16) & 255] + (t >> 1), g = briLut[(rgb >> 8) & 255] + (t >> 2), b = briLut[rgb & 255] + (t >> 1);
  if (r > 255) r = 255;
  if (g > 255) g = 255;
  if (b > 255) b = 255;
  uint16_t v = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
  return (uint16_t)((v << 8) | (v >> 8));
}
static void drawBackground(const DispCfg& d) {
  if (d.bgm == 0 || !fb) { canvas.fillScreen(C(d.c1)); return; }
  static uint32_t lut[257];                      // degradê pronto: 0 = cor 1, 256 = cor 2
  for (int i = 0; i <= 256; i++) lut[i] = lerpRgb(d.c1, d.c2, i);
  uint16_t* p = fb;
  for (int y = 0; y < SCR; y++) {
    float dy = y - 119.5f;
    for (int x = 0; x < SCR; x++) {
      int t;
      switch (d.bgm) {
        case 1: t = y * 256 / 239; break;                          // vertical
        case 2: t = x * 256 / 239; break;                          // horizontal
        case 3: t = (x + y) * 256 / 478; break;                    // diagonal
        default: {                                                 // radial: cor 1 no centro, cor 2 nas bordas
          float dx = x - 119.5f;
          t = (int)(sqrtf(dx * dx + dy * dy) * (256.0f / 120.0f));
          if (t > 256) t = 256;
        }
      }
      *p++ = ditherPix(lut[t], x, y);
    }
  }
}
static void blitImage(int slot, int x0, int y0) {
  if (slot < 1 || slot > NUM_SLOTS || !imgs[slot].px || !fb) return;
  const Img& im = imgs[slot];
  int xa = x0 < 0 ? -x0 : 0, xb = (x0 + im.w > SCR) ? SCR - x0 : im.w;       // parte visível
  for (int y = 0; y < im.h; y++) {
    int yy = y0 + y;
    if (yy < 0 || yy >= SCR) continue;
    const uint16_t* row = im.px + (size_t)y * im.w;
    uint16_t* out = fb + yy * SCR + x0;
    for (int x = xa; x < xb; x++) {
      uint16_t p = row[x];
      if (p == IMG_KEY) continue;
      if (cfg.bri < 100) {
        int r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
        p = (uint16_t)(((briLut[(r << 3) | (r >> 2)] & 0xF8) << 8) | ((briLut[(g << 2) | (g >> 4)] & 0xFC) << 3) | (briLut[(b << 3) | (b >> 2)] >> 3));
      }
      out[x] = (uint16_t)((p << 8) | (p >> 8));
    }
  }
}
// Brilho dos quadros de animação (o decodificador JPEG escreve direto no sprite, sem passar pelo brilho)
static void dimFrame() {
  if (cfg.bri >= 100 || !fb) return;
  uint8_t l5[32], l6[64];
  for (int i = 0; i < 32; i++) l5[i] = (uint8_t)(i * cfg.bri / 100);
  for (int i = 0; i < 64; i++) l6[i] = (uint8_t)(i * cfg.bri / 100);
  for (uint32_t i = 0; i < (uint32_t)SCR * SCR; i++) {
    uint16_t v = (uint16_t)((fb[i] << 8) | (fb[i] >> 8));
    v = (uint16_t)((l5[v >> 11] << 11) | (l6[(v >> 5) & 63] << 5) | l5[v & 31]);
    fb[i] = (uint16_t)((v << 8) | (v >> 8));
  }
}
static void fillRing(int r0, int r1, uint32_t col) {   // anel completo entre os raios r0 e r1
  if (r1 <= r0) return;
  canvas.fillArc(120, 120, r0, r1, 0, 180, C(col));
  canvas.fillArc(120, 120, r0, r1, 180, 360, C(col));
}
static void drawIconVector(int kind, int cx, int cy, int s, uint32_t col) {
  auto c = C(col);
  switch (kind) {
    case 2: {   // nota musical genérica
      int hr = s * 17 / 100; if (hr < 2) hr = 2;
      int hx = cx - s * 12 / 100, hy = cy + s * 30 / 100;
      int sx = hx + hr - 1, top = cy - s * 40 / 100;
      int sw = s * 8 / 100; if (sw < 2) sw = 2;
      canvas.fillCircle(hx, hy, hr, c);
      canvas.fillRect(sx - sw + 1, top, sw, hy - top, c);
      canvas.fillTriangle(sx, top, sx + s * 36 / 100, top + s * 18 / 100, sx, top + s * 30 / 100, c);
      break;
    }
    case 3: {   // coração
      int r = s * 25 / 100; if (r < 2) r = 2;
      canvas.fillCircle(cx - r * 95 / 100, cy - r * 35 / 100, r, c);
      canvas.fillCircle(cx + r * 95 / 100, cy - r * 35 / 100, r, c);
      canvas.fillTriangle(cx - r * 188 / 100, cy + r * 5 / 100, cx + r * 188 / 100, cy + r * 5 / 100, cx, cy + r * 190 / 100, c);
      break;
    }
    case 4: {   // estrela
      float R = s * 0.5f, r = R * 0.42f;
      float px[10], py[10];
      for (int i = 0; i < 10; i++) {
        float a = -M_PI / 2 + i * M_PI / 5, rr = (i & 1) ? r : R;
        px[i] = cx + cosf(a) * rr; py[i] = cy + sinf(a) * rr;
      }
      for (int i = 0; i < 10; i++) { int j = (i + 1) % 10; canvas.fillTriangle(cx, cy, (int)px[i], (int)py[i], (int)px[j], (int)py[j], c); }
      break;
    }
    case 5: {   // pessoa
      canvas.fillCircle(cx, cy - s * 22 / 100, s * 18 / 100, c);
      canvas.fillArc(cx, cy + s * 48 / 100, 0, s * 38 / 100, 180, 360, c);
      break;
    }
    case 6: {   // diamante (gema lapidada)
      int tw = s * 30 / 100, hw = s * 50 / 100, ty = cy - s * 28 / 100, gy = cy - s * 6 / 100, by = cy + s * 46 / 100;
      canvas.fillTriangle(cx - tw, ty, cx + tw, ty, cx - hw, gy, c);                 // coroa (trapézio)
      canvas.fillTriangle(cx + tw, ty, cx + hw, gy, cx - hw, gy, c);
      canvas.fillTriangle(cx - hw, gy, cx + hw, gy, cx, by, c);                      // pavilhão
      uint32_t dk = ((((col >> 16) & 0xFF) * 6 / 10) << 16) | ((((col >> 8) & 0xFF) * 6 / 10) << 8) | ((col & 0xFF) * 6 / 10);
      auto d = C(dk);                                                                // facetas mais escuras
      canvas.drawLine(cx - hw, gy, cx + hw, gy, d);
      canvas.drawLine(cx - tw, ty, cx - tw / 2, gy, d);
      canvas.drawLine(cx + tw, ty, cx + tw / 2, gy, d);
      canvas.drawLine(cx - tw / 2, gy, cx, by, d);
      canvas.drawLine(cx + tw / 2, gy, cx, by, d);
      break;
    }
  }
}
static float textR = 116.0f;                          // raio livre para os textos: por dentro dos anéis e da barra de meta
static void drawText(const TxtCfg& t, const char* raw, bool shadow, uint32_t shc) {
  if (!t.en || !raw[0]) return;
  uint8_t f = t.f < NUM_FONTS ? t.f : 2;
  char buf[40], plain[40];
  asciiFold(raw, plain, sizeof plain);
  const char* s = plain;
  if (!s[0]) return;
  if (NUMERIC_FONT(f)) {                         // essas fontes só têm dígitos e alguns símbolos
    size_t o = 0;
    for (size_t i = 0; s[i] && o + 1 < sizeof buf; i++) if ((s[i] >= '0' && s[i] <= '9') || s[i] == '.' || s[i] == ':' || s[i] == '-') buf[o++] = s[i];
    buf[o] = 0;
    s = buf;
    if (!s[0]) return;
  }
  canvas.setFont(FONTS[f]);
  float sc = t.s / 10.0f;
  canvas.setTextSize(sc);
  canvas.setTextDatum(lgfx::middle_center);
  float ay = fabsf((float)t.y) + canvas.fontHeight() / 2.0f;     // o texto precisa caber na corda do círculo
  float chord = (ay < textR - 4.0f) ? 2.0f * sqrtf(textR * textR - ay * ay) : 40.0f;
  int w = canvas.textWidth(s);
  if (w > chord && w > 0) { sc *= chord / w; canvas.setTextSize(sc); }
  int px = 120 + t.x, py = 120 + t.y;
  if (shadow) { canvas.setTextColor(C(shc)); canvas.drawString(s, px + 2, py + 2); }
  canvas.setTextColor(C(t.c));
  canvas.drawString(s, px, py);
}
static uint32_t jpgUs = 0, jpgN = 0, jpgFail = 0;     // estatística da decodificação dos quadros (para o log)
static bool dAnim = false;                            // a contagem de Diamantes está em andamento
static uint32_t dVal = 0;                             // número de Diamantes mostrado (conta de um valor ao outro, como os seguidores)

// Tudo que não muda de um desenho para o outro (fundo, imagem de fundo, anéis e trilho da barra) fica pronto numa cópia na PSRAM. Assim, a
// contagem animada só redesenha o ícone e os textos.
struct BgKey { uint8_t bgm, bgi, rg, rgw, rg2, ar, arw, bri; uint32_t c1, c2, rgc, rg2c, art, iv; };
static uint16_t* bgPx[2] = {nullptr, nullptr};
static bool      bgOk[2] = {false, false};
static BgKey     bgKey[2];
static uint32_t  imgVer = 0;                          // muda quando uma imagem é enviada ou apagada
static void barRadii(const DispCfg& d, int& in, int& out) {
  int edge = 120;
  if (d.rg) edge -= d.rgw;
  if (d.rg2) edge -= 4;
  out = edge - 3; in = out - d.arw;
  if (in < 10) in = 10;
}
static void drawRings(const DispCfg& d) {
  int edge = 120;
  if (d.rg)  { fillRing(edge - d.rgw, edge, d.rgc); edge -= d.rgw; }
  if (d.rg2) fillRing(edge - 4, edge - 2, d.rg2c);
  if (d.ar)  { int in, out; barRadii(d, in, out); fillRing(in, out, d.art); }
}
static void renderBase(const DispCfg& d, int idx) {
  BgKey k;
  memset(&k, 0, sizeof k);
  k.bgm = d.bgm; k.bgi = d.bgi; k.rg = d.rg; k.rgw = d.rgw; k.rg2 = d.rg2; k.ar = d.ar; k.arw = d.arw; k.bri = cfg.bri;
  k.c1 = d.c1; k.c2 = d.c2; k.rgc = d.rgc; k.rg2c = d.rg2c; k.art = d.art; k.iv = d.bgi ? imgVer : 0;
  if (fb && bgPx[idx] && bgOk[idx] && memcmp(&k, &bgKey[idx], sizeof k) == 0) { memcpy(fb, bgPx[idx], FB_BYTES); return; }
  drawBackground(d);
  if (d.bgi) blitImage(d.bgi, (SCR - imgs[d.bgi].w) / 2, (SCR - imgs[d.bgi].h) / 2);
  drawRings(d);
  if (fb && bgPx[idx]) { memcpy(bgPx[idx], fb, FB_BYTES); bgKey[idx] = k; bgOk[idx] = true; }
}
static bool drawFrameJpg(const VidPlay* pl) {
  uint32_t t0 = micros();
  // a área de trabalho do decodificador (3,9 KB) fica na memória interna quando couber: na PSRAM ele é bem mais lento
  if (tlsInPsram) heap_caps_malloc_extmem_enable(4096);
  bool ok = canvas.drawJpg(pl->buf, pl->len, 0, 0);
  if (tlsInPsram) heap_caps_malloc_extmem_enable(MALLOC_INTERNAL_MAX);
  jpgUs += micros() - t0; jpgN++;
  if (!ok) jpgFail++;
  return ok;
}
static void renderScene(const DispCfg& d, int idx, uint32_t value, bool have, const VidPlay* pl, bool showDia) {
  if (showDia) { value = dAnim ? dVal : dia.v; have = true; }
  briUpdate();
  if (pl && pl->slot && pl->len && drawFrameJpg(pl)) { dimFrame(); drawRings(d); }   // quadro da animação como fundo
  else renderBase(d, idx);
  if (d.ar) {
    int in, out;
    barRadii(d, in, out);
    uint32_t goal = showDia ? dia.goal : d.arg;
    double p = have ? (double)value / (double)(goal ? goal : 1) : 0.0;
    if (p > 1.0) p = 1.0;
    float a1 = 270.0f + 360.0f * (float)p;
    if (p >= 0.999) fillRing(in, out, d.arc);
    else if (p > 0.0) {
      if (a1 <= 360.0f) canvas.fillArc(120, 120, in, out, 270, a1, C(d.arc));
      else { canvas.fillArc(120, 120, in, out, 270, 360, C(d.arc)); canvas.fillArc(120, 120, in, out, 0, a1 - 360.0f, C(d.arc)); }
    }
  }
  if (d.ic == 1) { if (d.ics >= 1 && d.ics <= NUM_SLOTS && imgs[d.ics].px) blitImage(d.ics, 120 + d.icx - imgs[d.ics].w / 2, 120 + d.icy - imgs[d.ics].h / 2); }
  else if (d.ic >= 2) {
    if (showDia && dia.ic) drawIconVector(6, 120 + d.icx, 120 + d.icy, d.icz, dia.uc ? dia.col : d.icc);   // no modo Diamantes o ícone vira o diamante
    else drawIconVector(d.ic, 120 + d.icx, 120 + d.icy, d.icz, d.icc);
  }

  char num[24];
  if (have) fmtNumber(value, cfg.num, cfg.cmp, num, sizeof num); else strcpy(num, "---");
  char usr[32];
  snprintf(usr, sizeof usr, d.u.m == 0 ? "@%s" : "%s", cfg.user);
  if (!cfg.user[0]) usr[0] = 0;
  {
    int in = 120 - (d.rg ? d.rgw : 0) - (d.rg2 ? 4 : 0), out;
    if (d.ar) barRadii(d, in, out);
    textR = (float)in - 3.0f;
    if (textR > 116.0f) textR = 116.0f;
    if (textR < 60.0f) textR = 60.0f;
  }
  TxtCfg nn = d.n;
  if (showDia && dia.uc) nn.c = dia.col;
  drawText(nn, num, d.sh, d.shc);
  drawText(d.l, showDia ? dia.lab : d.l.t, d.sh, d.shc);
  drawText(d.u, usr, d.sh, d.shc);
  drawText(d.t, d.t.t, d.sh, d.shc);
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
static void renderNotice() {
  briUpdate();
  canvas.fillScreen(C(0x050508));
  fillRing(114, 120, 0x22222E);
  if (noticePct >= 100) fillRing(114, 120, 0x25F4EE);
  else if (noticePct > 0) {
    float a1 = 270.0f + 3.6f * noticePct;
    if (a1 <= 360.0f) canvas.fillArc(120, 120, 114, 120, 270, a1, C(0x25F4EE));
    else { canvas.fillArc(120, 120, 114, 120, 270, 360, C(0x25F4EE)); canvas.fillArc(120, 120, 114, 120, 0, a1 - 360.0f, C(0x25F4EE)); }
  }
  TxtCfg t;
  textR = 110.0f;
  txtSet(t, 1, 2, 7, 0xFFFFFF, 0, noticeB[0] ? -14 : 0, "");
  drawText(t, noticeA, false, 0);
  txtSet(t, 1, 3, 5, 0x25F4EE, 0, 24, "");
  drawText(t, noticeB, false, 0);
}
// ===== DRAW_END =====

// Envia o sprite para o display, mas só as linhas que mudaram desde o último envio (a tela inteira leva ~31 ms no SPI; um número, ~8 ms).
static uint16_t* frontPx[2] = {nullptr, nullptr};     // o que está à vista em cada display
static bool      frontOk[2] = {false, false};
static void frontInvalidate() { frontOk[0] = frontOk[1] = false; }
static void pushBand(LGFX_Disp* a, LGFX_Disp* b, int y0, int y1) {
  a->setClipRect(0, y0, SCR, y1 - y0); canvas.pushSprite(a, 0, 0); a->clearClipRect();
  if (b) { b->setClipRect(0, y0, SCR, y1 - y0); canvas.pushSprite(b, 0, 0); b->clearClipRect(); }
}
static void pushFrame(LGFX_Disp* a, LGFX_Disp* b, int f, bool video) {
  if (video || !fb || !frontPx[f] || !frontOk[f]) {
    canvas.pushSprite(a, 0, 0);
    if (b) canvas.pushSprite(b, 0, 0);
    if (video || !fb || !frontPx[f]) { frontOk[f] = false; return; }          // quadro de vídeo muda inteiro: nem vale guardar
    memcpy(frontPx[f], fb, FB_BYTES);
    frontOk[f] = true;
    return;
  }
  int from = -1, lastDiff = -1;
  for (int y = 0; y <= SCR; y++) {
    bool diff = y < SCR && memcmp(fb + y * SCR, frontPx[f] + y * SCR, SCR * 2) != 0;
    if (diff) { if (from < 0) from = y; lastDiff = y; }
    else if (from >= 0 && (y == SCR || y - lastDiff > 8)) {                    // junta trechos separados por até 8 linhas iguais
      pushBand(a, b, from, lastDiff + 1);
      memcpy(frontPx[f] + from * SCR, fb + from * SCR, (size_t)(lastDiff + 1 - from) * SCR * 2);
      from = -1;
    }
  }
}
static uint32_t shownTarget = 0, lastFrame = 0;
static bool shownHave = false, animating = false;
static uint32_t dispVal = 0, animFrom = 0, animStart = 0;
// Contagem animada: de "a" até "b" com desaceleração no fim (t de 0 a 1). Em double: float erra acima de 16 milhões.
static uint32_t countStep(uint32_t a, uint32_t b, float t) {
  if (t >= 1.0f) return b;
  double e = 1.0 - pow(1.0 - (double)t, 3.0);
  return (uint32_t)((double)a + ((double)b - (double)a) * e + 0.5);
}

// a / b: redesenhar o display 1 / o display 2. No modo "iguais" o desenho do display 1 vai para os dois.
static void renderAll(bool a, bool b, uint32_t value, bool have) {
  if (!canvasOk || !(a || b)) return;
  if (noticeOn || scrOff) {                            // aviso ou telas apagadas: a mesma imagem nos dois
    if (noticeOn) renderNotice(); else canvas.fillScreen(0x000000u);
    pushFrame(&lcdA, nullptr, 0, false);
    if (lcdB) pushFrame(lcdB, nullptr, 1, false);
    return;
  }
  bool va = vp[0].slot && vp[0].len, vb = vp[1].slot && vp[1].len;
  if (cfg.mode == 0) {
    renderScene(dcfg[0], 0, value, have, &vp[0], diaShow(0));
    if (lcdB) frontOk[1] = false;                      // o display 2 está sendo atualizado junto com o 1
    pushFrame(&lcdA, lcdB, 0, va);
    return;
  }
  if (a) { renderScene(dcfg[0], 0, value, have, &vp[0], diaShow(0)); pushFrame(&lcdA, nullptr, 0, va); }
  if (b && lcdB) { renderScene(dcfg[1], 1, value, have, &vp[1], diaShow(1)); pushFrame(lcdB, nullptr, 1, vb); }
}
static void applyRotation() {
  lcdA.setRotation(dcfg[0].rot);
  if (lcdB) lcdB->setRotation((cfg.mode == 0 ? dcfg[0] : dcfg[1]).rot);
  frontInvalidate();
}
static void displaysInit() {
  lcdA.init();
  lcdA.fillScreen(0x000000u);
  if (cfg.cs2 >= 0 && cfg.cs2 != PIN_CS_A) {
    lcdB = new LGFX_Disp(cfg.cs2, -1);            // sem pino de reset próprio: o reset é compartilhado e já foi dado
    lcdB->init();
    lcdB->fillScreen(0x000000u);
  }
  canvas.setColorDepth(16);
  canvas.setPsram(psramFound());
  canvasOk = canvas.createSprite(SCR, SCR) != nullptr;
  if (canvasOk && canvas.bufferLength() == FB_BYTES) fb = (uint16_t*)canvas.getBuffer();
  if (psramFound()) for (int i = 0; i < 2; i++) {      // cópias de trabalho: só com PSRAM (460 KB no total)
    bgPx[i] = (uint16_t*)heap_caps_malloc(FB_BYTES, MALLOC_CAP_SPIRAM);
    frontPx[i] = (uint16_t*)heap_caps_malloc(FB_BYTES, MALLOC_CAP_SPIRAM);
  }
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
// Os envios de imagem, animação e firmware têm um buffer que a tarefa do Bluetooth preenche e o loop() esvazia e libera. Sem esta trava, a
// tarefa podia escrever num buffer que o loop() tinha acabado de liberar (conexão caindo no meio do envio): memória corrompida e reinício.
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
  String j = "{\"t\":\"cfg\",\"v\":" + String(PROTOCOL_VERSION) + ",\"fw\":\"" FW_VERSION "\",";
  j += "\"u\":\"" + textToHex(cfg.user) + "\",\"src\":" + String(cfg.src) + ",";
  j += "\"url\":\"" + textToHex(cfg.url) + "\",\"key\":\"" + textToHex(cfg.key) + "\",";
  j += "\"iv\":" + String((unsigned long)cfg.iv) + ",\"miniv\":" + String(MIN_INTERVAL_S) + ",\"man\":" + String((unsigned long)cfg.man) + ",";
  j += "\"mode\":" + String(cfg.mode) + ",\"cs2\":" + String((int)cfg.cs2) + ",\"bri\":" + String(cfg.bri) + ",";
  j += "\"num\":" + String(cfg.num) + ",\"cmp\":" + String(cfg.cmp) + ",\"anim\":" + String(cfg.anim) + ",\"wen\":" + String(cfg.wen) + ",\"wpm\":" + String((int)wpm) + ",";
  j += "\"ws\":\"" + textToHex(wifiSsid) + "\",\"wp\":" + String(wifiPass[0] ? 1 : 0) + ",\"df\":" + String(authIsDefault ? 1 : 0) + ",\"csopt\":[";
  for (size_t i = 0; i < sizeof(FREE_PINS); i++) { if (i) j += ","; j += String((int)FREE_PINS[i]); }
  j += "],\"h\":\"" + textToHex(bleName.c_str()) + "\",\"fs\":" + String(fsOk ? 1 : 0) + ",\"nslots\":" + String(NUM_SLOTS) + ",\"vid\":1,\"nvids\":" + String(NUM_VIDS) + ",\"ota\":1,\"otamax\":" + String((unsigned long)ESP.getFreeSketchSpace()) + "}";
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
  for (int s = 1; s <= NUM_SLOTS; s++) { if (s > 1) j += ","; j += "[" + String(imgs[s].w) + "," + String(imgs[s].h) + "]"; }
  j += "],\"vd\":[";
  for (int s = 1; s <= NUM_VIDS; s++) { if (s > 1) j += ","; j += "[" + String(vidInfo[s].frames) + "," + String(vidInfo[s].fps) + "," + String((unsigned long)vidInfo[s].size) + "]"; }
  j += "],\"fsf\":" + String((unsigned long)fsFree) + "}";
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
  ledCfg.pin = PIN_P24; ledCfg.bri = 60; ledCfg.n = 30; ledCfg.c1 = 0xFE2C55; ledCfg.c2 = 0x000000; ledCfg.goal = 10000; ledCfg.mstep = 1000;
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
  // Proteção 1: pino que hoje não é permitido (por exemplo, gravado por uma versão anterior): volta ao padrão e desliga a fita.
  if (!ledPinOk(ledCfg.pin)) { ledSafePin = 255; ledCfg.pin = PIN_P24; ledCfg.en = 0; dirtyLed = true; }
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
// S1 (KEY2) = GPIO22, S2 (KEY1) = GPIO19, LED1 = GPIO18. Cada botão tem uma função no toque curto e outra no toque longo. Se um desses pads for
// escolhido para a fita ou para o CS do display 2, a função dele aqui fica desligada sozinha.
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
static bool pinFree(int p) { return p != cfg.cs2 && p != ledPinInUse && !(ledCfg.en && !safeMode && ledCfg.pin == p); }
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

// ----- Envio de imagens -----
static bool     upActive = false;
static uint8_t  upSlot = 0;
static uint16_t upW = 0, upH = 0;
static uint8_t* upBuf = nullptr;
static uint32_t upSize = 0, upLast = 0;
static volatile uint32_t upRecv = 0;
static volatile uint8_t  upErr = 0;
static uint16_t upHandle = 0;

static void upEnd(const char* err) {
  bool was = upActive;
  { XferLock lk; upActive = false; if (upBuf) { free(upBuf); upBuf = nullptr; } }
  if (was && err) {
    BleClient* c = clientByHandle(upHandle);
    if (c) sendClient(*c, String("{\"t\":\"img\",\"st\":\"err\",\"err\":\"") + err + "\"}");
  }
}
static void upBegin(BleClient& c, const String& args) {
  auto fail = [&](const char* e) { sendClient(c, String("{\"t\":\"img\",\"st\":\"err\",\"err\":\"") + e + "\"}"); };
  if (upActive || otaBusy || vidUp) { fail("busy"); return; }
  if (!fsOk) { fail("fs"); return; }
  String s = argGet(args, "s"), w = argGet(args, "w"), h = argGet(args, "h");
  if (!intText(s) || !intText(w) || !intText(h)) { fail("params"); return; }
  int si = s.toInt(), wi = w.toInt(), hi = h.toInt();
  if (si < 1 || si > NUM_SLOTS || wi < 1 || wi > 240 || hi < 1 || hi > 240) { fail("params"); return; }
  upSize = (uint32_t)wi * hi * 2;
  upBuf = (uint8_t*)psAlloc(upSize);
  if (!upBuf) { fail("mem"); return; }
  upSlot = si; upW = wi; upH = hi; upRecv = 0; upErr = 0; upLast = millis(); upHandle = c.handle; upActive = true;
  int mtu = bleServer->getPeerMTU(c.handle);
  int chunk = (mtu > 23 ? mtu - 3 : 20) - 4;       // 4 bytes são a posição
  if (chunk > 500) chunk = 500;
  sendClient(c, "{\"t\":\"img\",\"st\":\"ready\",\"chunk\":" + String(chunk) + "}");
}
// Chamada na tarefa do Bluetooth: só copia os bytes; quem grava na flash é o loop()
static void upPacket(uint16_t handle, const uint8_t* d, size_t len) {
  XferLock lk;
  if (!lk.ok || !upActive || !upBuf || handle != upHandle || len < 5) return;
  uint32_t off = (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
  size_t n = len - 4;
  if (off != upRecv) { upErr = 1; return; }
  if (off + n > upSize) { upErr = 2; return; }
  memcpy(upBuf + off, d + 4, n);
  upRecv = off + (uint32_t)n;
  upLast = millis();
}
static void upTick() {
  if (!upActive) return;
  if (upErr) { upEnd(upErr == 1 ? "order" : "size"); return; }
  if (millis() - upLast > 20000UL) { upEnd("timeout"); return; }
  if (upRecv < upSize) return;
  char path[16];
  snprintf(path, sizeof path, "/img%d.bin", upSlot);
  File f = LittleFS.open("/img.tmp", "w");           // grava ao lado e só depois troca: se faltar energia no meio, a imagem antiga continua valendo
  bool ok = false;
  if (f) {
    uint8_t hdr[4] = {(uint8_t)(upW & 255), (uint8_t)(upW >> 8), (uint8_t)(upH & 255), (uint8_t)(upH >> 8)};
    ok = f.write(hdr, 4) == 4 && f.write(upBuf, upSize) == upSize;
    f.close();
  }
  if (ok) ok = LittleFS.rename("/img.tmp", path);
  if (!ok) { LittleFS.remove("/img.tmp"); fsRefresh(); upEnd("write"); return; }
  {
    XferLock lk;
    imgFree(upSlot);
    imgs[upSlot].px = (uint16_t*)upBuf;             // o buffer vira a imagem em uso
    imgs[upSlot].w = upW; imgs[upSlot].h = upH;
    upBuf = nullptr;
    upActive = false;
  }
  imgVer++;
  fsRefresh();
  BleClient* c = clientByHandle(upHandle);
  if (c) sendClient(*c, "{\"t\":\"img\",\"st\":\"done\",\"s\":" + String(upSlot) + "}");
  statDirty = true;
  needRender = true;
}

// ----- Comandos -----
static bool     restartReq = false;
static uint32_t restartAt = 0;
static bool     otaConfirmed = false;            // esta versão já foi confirmada como boa (veja verifyRollbackLater)
static void otaConfirm() { if (!otaConfirmed) { otaConfirmed = true; esp_ota_mark_app_valid_cancel_rollback(); } }
static bool     dirtyCfg = false, dirtyDisp[2] = {false, false};
static uint32_t lastChange = 0;
static void markChange() { lastChange = millis(); needRender = true; }
static void requestRestart() { restartReq = true; restartAt = millis() + 800; }

// ----- Atualização do firmware pelo ar (OTA) -----
// A página envia o arquivo .bin do aplicativo em pedaços (característica OTA: posição LE32 + dados). Os bytes entram
// num buffer circular e quem grava na flash é o loop(). A placa confirma a cada 16 KB ("ack"), e a página nunca
// deixa mais que isso em trânsito. No fim, confere o SHA-256 informado ANTES de ativar a nova versão. Se algo
// falhar, o firmware atual continua intacto (a gravação vai para o outro espaço de aplicativo).
#define OTA_RING      32768          // potência de 2
#define OTA_ACK_STEP  16384
static uint8_t*  otaRing = nullptr;
static uint32_t  otaSize = 0, otaLastAck = 0, otaLast = 0;
static volatile uint32_t otaRecv = 0, otaWritten = 0;
static volatile uint8_t  otaErr = 0;
static uint16_t  otaHandle = 0;
static mbedtls_md_context_t otaMd;
static bool      otaMdOn = false;
static char      otaWantHash[65];

static void otaEnd(const char* err) {
  bool was = otaBusy;
  if (otaMdOn) { mbedtls_md_free(&otaMd); otaMdOn = false; }
  if (was && Update.isRunning()) Update.abort();
  { XferLock lk; otaBusy = false; if (otaRing) { free(otaRing); otaRing = nullptr; } }
  if (was && err) {
    showNotice("Atualização", "falhou", 4000, -1);
    BleClient* c = clientByHandle(otaHandle);
    if (c) sendClient(*c, String("{\"t\":\"ota\",\"st\":\"err\",\"err\":\"") + err + "\"}");
  }
}
// ota s=<tamanho>&h=<sha256 em hex>&r=HMAC(K,"ota|"+nonce+"|"+s+"|"+h)
static void otaBegin(BleClient& c, const String& args) {
  auto fail = [&](const char* e) { sendClient(c, String("{\"t\":\"ota\",\"st\":\"err\",\"err\":\"") + e + "\"}"); };
  uint32_t wait = 0;
  if (otaBusy || upActive || vidUp) { fail("busy"); return; }
  if (isLocked(wait)) { fail("locked"); return; }
  char n[33];
  if (!nonceTake(c, n)) { fail("nonce"); return; }
  String s = argGet(args, "s"), h = argGet(args, "h"), r = argGet(args, "r");
  uint8_t key[32], hb[32];
  if (!fromHex(authKeyHex, key, 32) || !checkMac(key, String("ota|") + n + "|" + s + "|" + h, r)) { registerFail(); fail("creds"); return; }
  if (!intText(s) || h.length() != 64 || !fromHex(h.c_str(), hb, 32)) { fail("params"); return; }
  long long sz = toLL(s);
  if (sz < 65536 || sz > (long long)ESP.getFreeSketchSpace()) { fail("size"); return; }
  authFails = 0;
  otaConfirm();                                    // se esta versão ainda estava em prova, ela já provou que serve (chegou até aqui)
  otaRing = (uint8_t*)psAlloc(OTA_RING);           // buffer circular na PSRAM: 32 KB a menos na memória interna (que o Wi-Fi/Bluetooth/TLS disputam)
  if (!otaRing) { fail("mem"); return; }
  if (!Update.begin((size_t)sz, U_FLASH)) { free(otaRing); otaRing = nullptr; fail("begin"); return; }
  mbedtls_md_init(&otaMd);
  mbedtls_md_setup(&otaMd, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0);
  mbedtls_md_starts(&otaMd);
  otaMdOn = true;
  toHex(hb, 32, otaWantHash);                                // minúsculas
  otaSize = (uint32_t)sz; otaRecv = 0; otaWritten = 0; otaLastAck = 0; otaErr = 0;
  otaLast = millis(); otaHandle = c.handle; otaBusy = true;
  int mtu = bleServer->getPeerMTU(c.handle);
  int chunk = (mtu > 23 ? mtu - 3 : 20) - 4;
  if (chunk > 500) chunk = 500;
  sendClient(c, "{\"t\":\"ota\",\"st\":\"ready\",\"chunk\":" + String(chunk) + ",\"win\":" + String(OTA_ACK_STEP) + "}");
}
// Roda na tarefa do Bluetooth: só copia os bytes para o buffer
static void otaPacket(uint16_t handle, const uint8_t* d, size_t len) {
  XferLock lk;
  if (!lk.ok || !otaBusy || !otaRing || handle != otaHandle || len < 5 || otaErr) return;
  uint32_t off = (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
  size_t n = len - 4;
  if (off != otaRecv) { otaErr = 1; return; }
  if (off + n > otaSize) { otaErr = 2; return; }
  if ((otaRecv - otaWritten) + n > OTA_RING) { otaErr = 3; return; }
  for (size_t i = 0; i < n; i++) otaRing[(off + i) & (OTA_RING - 1)] = d[4 + i];
  otaRecv = off + (uint32_t)n;
  otaLast = millis();
}
static void otaTick() {
  if (!otaBusy) return;
  if (otaErr) { otaEnd(otaErr == 1 ? "order" : (otaErr == 2 ? "size" : "overrun")); return; }
  if (millis() - otaLast > 20000UL) { otaEnd("timeout"); return; }
  uint32_t budget = 8192;                                    // não prende o loop() (a tela continua atualizando)
  while (otaWritten < otaRecv && budget) {
    size_t pos = otaWritten & (OTA_RING - 1);
    size_t n = otaRecv - otaWritten;
    if (n > budget) n = budget;
    if (n > OTA_RING - pos) n = OTA_RING - pos;
    if (Update.write(otaRing + pos, n) != n) { otaEnd("write"); return; }
    mbedtls_md_update(&otaMd, otaRing + pos, n);
    otaWritten += (uint32_t)n; budget -= (uint32_t)n;
  }
  BleClient* c = clientByHandle(otaHandle);
  if (otaWritten - otaLastAck >= OTA_ACK_STEP || (otaWritten == otaSize && otaLastAck != otaWritten)) {
    otaLastAck = otaWritten;
    int pct = (int)((uint64_t)otaWritten * 100 / otaSize);
    showNotice("Atualizando", (String(pct) + "%").c_str(), 20000, pct);
    if (c) sendClient(*c, "{\"t\":\"ota\",\"st\":\"ack\",\"off\":" + String((unsigned long)otaWritten) + "}");
  }
  if (otaWritten == otaSize) {
    uint8_t dg[32]; char hx[65];
    mbedtls_md_finish(&otaMd, dg);
    toHex(dg, 32, hx);
    if (!constEq(hx, otaWantHash)) { otaEnd("hash"); return; }
    if (!Update.end(true)) { otaEnd("end"); return; }      // true = ativa a nova versão no próximo boot
    uint16_t h = otaHandle;
    otaEnd(nullptr);
    showNotice("Pronto!", "reiniciando", 20000, 100);
    BleClient* cc = clientByHandle(h);
    if (cc) sendClient(*cc, "{\"t\":\"ota\",\"st\":\"done\"}");
    requestRestart();
  }
}

// ----- Envio de animações (arquivo gravado direto na flash, em fluxo) -----
// Mesmo esquema do OTA: os bytes entram num buffer circular, o loop() grava no arquivo e a placa confirma a cada 16 KB.
#define VID_RING      32768          // potência de 2
#define VID_ACK_STEP  16384
static uint8_t*  vidRing = nullptr;
static File      vidFile;
static uint8_t   vidUpSlot = 0, vidUpFps = 0;
static uint16_t  vidUpFrames = 0, vidHandle = 0;
static uint32_t  vidSize = 0, vidLastAck = 0, vidLastT = 0;
static volatile uint32_t vidRecv = 0, vidWritten = 0;
static volatile uint8_t  vidErr = 0;

static void vidUpEnd(const char* err) {                       // falha ou cancelamento: apaga o arquivo incompleto
  bool was = vidUp;
  { XferLock lk; vidUp = false; if (vidRing) { free(vidRing); vidRing = nullptr; } }
  if (vidFile) vidFile.close();
  if (!was) return;
  char p[20];
  vidPath(vidUpSlot, p, sizeof p);
  LittleFS.remove(p);
  vidInfoLoad(vidUpSlot);
  vidReset();
  fsRefresh();
  statDirty = true;
  if (err) {
    BleClient* c = clientByHandle(vidHandle);
    if (c) sendClient(*c, String("{\"t\":\"vid\",\"st\":\"err\",\"err\":\"") + err + "\"}");
  }
}
// vid s=<espaço>&n=<bytes do arquivo>&f=<quadros>&r=<fps>
static void vidUpBegin(BleClient& c, const String& args) {
  auto fail = [&](const char* e) { sendClient(c, String("{\"t\":\"vid\",\"st\":\"err\",\"err\":\"") + e + "\"}"); };
  if (!fsOk) { fail("fs"); return; }
  if (vidUp || otaBusy || upActive) { fail("busy"); return; }
  String s = argGet(args, "s"), n = argGet(args, "n"), f = argGet(args, "f"), r = argGet(args, "r");
  if (!intText(s) || !intText(n) || !intText(f) || !intText(r)) { fail("params"); return; }
  long si = s.toInt(), fr = f.toInt(), fp = r.toInt();
  long long sz = toLL(n);
  if (si < 1 || si > NUM_VIDS || fr < 1 || fr > 65535 || fp < 1 || fp > VID_MAX_FPS || sz < 16 || sz > 0x7FFFFFFFLL) { fail("params"); return; }
  fsRefresh();
  uint32_t freeB = fsFree + vidInfo[si].size;
  if ((uint64_t)sz + 65536ULL > freeB) { fail("space"); return; }
  vidDropSlot((int)si);
  char path[20];
  vidPath((int)si, path, sizeof path);
  LittleFS.remove(path);
  vidInfo[si].frames = 0; vidInfo[si].fps = 0; vidInfo[si].size = 0;
  vidFile = LittleFS.open(path, "w");
  if (!vidFile) { fail("fs"); return; }
  vidRing = (uint8_t*)psAlloc(VID_RING);           // idem (PSRAM)
  if (!vidRing) { vidFile.close(); LittleFS.remove(path); fail("mem"); return; }
  vidUpSlot = (uint8_t)si; vidUpFrames = (uint16_t)fr; vidUpFps = (uint8_t)fp; vidSize = (uint32_t)sz;
  vidRecv = 0; vidWritten = 0; vidLastAck = 0; vidErr = 0; vidLastT = millis(); vidHandle = c.handle; vidUp = true;
  int mtu = bleServer->getPeerMTU(c.handle);
  int chunk = (mtu > 23 ? mtu - 3 : 20) - 4;
  if (chunk > 500) chunk = 500;
  sendClient(c, "{\"t\":\"vid\",\"st\":\"ready\",\"chunk\":" + String(chunk) + ",\"win\":" + String(VID_ACK_STEP) + "}");
}
// Roda na tarefa do Bluetooth: só copia os bytes para o buffer circular
static void vidPacket(uint16_t handle, const uint8_t* d, size_t len) {
  XferLock lk;
  if (!lk.ok || !vidUp || !vidRing || handle != vidHandle || len < 5 || vidErr) return;
  uint32_t off = (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
  size_t n = len - 4;
  if (off != vidRecv) { vidErr = 1; return; }
  if (off + n > vidSize) { vidErr = 2; return; }
  if ((vidRecv - vidWritten) + n > VID_RING) { vidErr = 3; return; }
  for (size_t i = 0; i < n; i++) vidRing[(off + i) & (VID_RING - 1)] = d[4 + i];
  vidRecv = off + (uint32_t)n;
  vidLastT = millis();
}
static void vidUpTick() {
  if (!vidUp) return;
  if (vidErr) { vidUpEnd(vidErr == 1 ? "order" : (vidErr == 2 ? "size" : "overrun")); return; }
  if (millis() - vidLastT > 20000UL) { vidUpEnd("timeout"); return; }
  uint32_t budget = 8192;
  while (vidWritten < vidRecv && budget) {
    size_t pos = vidWritten & (VID_RING - 1);
    size_t n = vidRecv - vidWritten;
    if (n > budget) n = budget;
    if (n > VID_RING - pos) n = VID_RING - pos;
    if (vidFile.write(vidRing + pos, n) != n) { vidUpEnd("write"); return; }
    vidWritten += (uint32_t)n; budget -= (uint32_t)n;
  }
  BleClient* c = clientByHandle(vidHandle);
  if (vidWritten - vidLastAck >= VID_ACK_STEP || (vidWritten == vidSize && vidLastAck != vidWritten)) {
    vidLastAck = vidWritten;
    if (c) sendClient(*c, "{\"t\":\"vid\",\"st\":\"ack\",\"off\":" + String((unsigned long)vidWritten) + "}");
  }
  if (vidWritten == vidSize) {
    vidFile.close();
    char p[20];
    vidPath(vidUpSlot, p, sizeof p);
    File f = LittleFS.open(p, "r");
    uint16_t fr = 0; uint8_t fp = 0;
    bool ok = f && vidReadHeader(f, fr, fp) && fr == vidUpFrames && fp == vidUpFps && (uint32_t)f.size() == vidSize;
    if (f) f.close();
    if (!ok) { vidUpEnd("format"); return; }
    uint8_t slot = vidUpSlot;
    uint16_t h = vidHandle;
    { XferLock lk; vidUp = false; if (vidRing) { free(vidRing); vidRing = nullptr; } }
    vidInfoLoad(slot);
    vidReset();
    fsRefresh();
    statDirty = true;
    needRender = true;
    BleClient* cc = clientByHandle(h);
    if (cc) sendClient(*cc, "{\"t\":\"vid\",\"st\":\"done\",\"s\":" + String(slot) + "}");
  }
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
  static const char* const NS[] = {"tkcfg", "tkd0", "tkd1", "tkwifi", "tkble", "tkled", "tkdia", "tkopt", "tklast", "tkauth", "tkio"};
  for (size_t i = 0; i < sizeof(NS) / sizeof(NS[0]); i++) { Preferences pf; if (pf.begin(NS[i], false)) { pf.clear(); pf.end(); } }
  if (fsOk) {
    for (int i = 0; i < 2; i++) vidClose(vp[i]);
    char path[20];
    for (int i = 1; i <= NUM_SLOTS; i++) { snprintf(path, sizeof path, "/img%d.bin", i); if (LittleFS.exists(path)) LittleFS.remove(path); }
    for (int i = 1; i <= NUM_VIDS; i++) { vidPath(i, path, sizeof path); if (LittleFS.exists(path)) LittleFS.remove(path); }
  }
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
  if ((upActive || vidUp || otaBusy) && (verb == "img" || verb == "imgdel" || verb == "passwd" || verb == "wifi" || verb == "viddel")) {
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
    if (upActive) upEnd(nullptr);
    if (vidUp) vidUpEnd(nullptr);
    if (otaBusy) otaEnd(nullptr);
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
    if (vidUp && c.handle == vidHandle) vidUpEnd(nullptr);
  } else if (verb == "viddel") {
    String sv = argGet(args, "s");
    int si = intText(sv) ? (int)sv.toInt() : 0;
    if (si >= 1 && si <= NUM_VIDS && fsOk) {
      vidDropSlot(si);
      char path[20];
      vidPath(si, path, sizeof path);
      LittleFS.remove(path);
      vidInfoLoad(si);
      fsRefresh();
      statDirty = true;
      markChange();
    }
  } else if (verb == "ota") {
    otaBegin(c, args);
  } else if (verb == "ota_abort") {
    if (otaBusy && c.handle == otaHandle) otaEnd(nullptr);
  } else if (verb == "img") {
    upBegin(c, args);
  } else if (verb == "img_abort") {
    if (upActive && c.handle == upHandle) upEnd(nullptr);
  } else if (verb == "imgdel") {
    String s = argGet(args, "s");
    int si = intText(s) ? (int)s.toInt() : 0;
    if (si >= 1 && si <= NUM_SLOTS && fsOk) {
      char path[16];
      snprintf(path, sizeof path, "/img%d.bin", si);
      LittleFS.remove(path);
      imgFree(si);
      imgVer++;
      fsRefresh();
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
    upPacket(info.getConnHandle(), v.data(), v.length());
  }
};
static ServerCb serverCb;
static CmdCb    cmdCb;
class OtaCb : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& info) override {
    BleClient* c = clientByHandle(info.getConnHandle());
    if (!c || !c->authed) return;
    NimBLEAttValue v = ch->getValue();
    otaPacket(info.getConnHandle(), v.data(), v.length());
  }
};
class VidCb : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& info) override {
    BleClient* c = clientByHandle(info.getConnHandle());
    if (!c || !c->authed) return;
    NimBLEAttValue v = ch->getValue();
    vidPacket(info.getConnHandle(), v.data(), v.length());
  }
};
static ImgCb    imgCb;
static OtaCb    otaCb;
static VidCb    vidCb;

static void bleSetup() {
  bleQueue = xQueueCreate(24, sizeof(BleEvent));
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
static void dropClient(BleClient& c) {
  if (upActive && c.handle == upHandle) upEnd(nullptr);     // caiu no meio do envio: descarta
  if (otaBusy && c.handle == otaHandle) otaEnd(nullptr);    // idem para a atualização do firmware (o firmware atual fica intacto)
  if (vidUp && c.handle == vidHandle) vidUpEnd(nullptr);
  c.used = false;
  c.authed = false;
}
static void bleTick() {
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
// Modo 1 (padrão, LED_USE_SPI 1): o sinal sai pelo SPI2 com DMA. Cada bit do LED vira 3 bits do SPI a 2,4 MHz (0 = 100, 1 = 110, ou seja
// 0,4 µs/0,8 µs de nível alto). O DMA entrega os bytes sozinho: nenhuma interrupção precisa responder no instante certo, então o Wi-Fi e o
// Bluetooth não conseguem mais "borrar" o sinal. É o mesmo método do driver oficial de fita da Espressif. Usa só ~2 KB de memória.
// Modo 2 (reserva, se o SPI não abrir): RMT, que depende de interrupções rápidas e por isso pode falhar quando o rádio está ocupado.
#define LED_USE_SPI      1
#define LED_SPI_HOST     SPI2_HOST
#define LED_LEAD_BYTES   2                               // começa com a linha em nível baixo: sem isso o 1º LED pode piscar
#define LED_RESET_BYTES  90                              // 300 µs em nível baixo no fim do quadro: os LEDs "travam" o que receberam (os WS2812B novos pedem 280 µs)
#define LED_DMA_BYTES    (LED_LEAD_BYTES + LED_MAX * 9 + LED_RESET_BYTES)
static uint8_t ledKind = 0;                              // 0 fechada, 1 SPI, 2 RMT
static spi_device_handle_t ledSpi = nullptr;
static uint8_t* ledDma = nullptr;
static rmt_data_t* ledRmtBuf = nullptr;
static int ledRmtCap = 0;
static uint8_t ledWire[LED_MAX * 3];                     // bytes na ordem em que vão para a fita (já com a ordem das cores)

static size_t ledEncode3(uint8_t* out, const uint8_t* wire, size_t nbytes) {   // cada bit vira 3 bits: 1 -> 110, 0 -> 100 (MSB primeiro)
  size_t o = 0;
  uint32_t acc = 0;
  int nb = 0;
  for (size_t i = 0; i < nbytes; i++) {
    uint8_t v = wire[i];
    for (int b = 7; b >= 0; b--) {
      acc = (acc << 3) | (((v >> b) & 1) ? 6u : 4u);
      nb += 3;
      while (nb >= 8) { out[o++] = (uint8_t)(acc >> (nb - 8)); nb -= 8; }
    }
  }
  return o;                                              // nbytes * 3 bytes (24 bits do LED = 72 bits do SPI = 9 bytes por LED)
}
static bool ledSpiOpen(int pin) {
#if LED_USE_SPI
  spi_bus_config_t bc = {};
  bc.mosi_io_num = pin; bc.miso_io_num = -1; bc.sclk_io_num = -1; bc.quadwp_io_num = -1; bc.quadhd_io_num = -1;
  bc.max_transfer_sz = LED_DMA_BYTES;
  if (spi_bus_initialize(LED_SPI_HOST, &bc, SPI_DMA_CH_AUTO) != ESP_OK) return false;
  spi_device_interface_config_t dc = {};
  dc.clock_speed_hz = 2400000; dc.mode = 0; dc.spics_io_num = -1; dc.queue_size = 1; dc.flags = SPI_DEVICE_NO_DUMMY;
  if (spi_bus_add_device(LED_SPI_HOST, &dc, &ledSpi) != ESP_OK) { ledSpi = nullptr; spi_bus_free(LED_SPI_HOST); return false; }
  ledDma = (uint8_t*)heap_caps_malloc(LED_DMA_BYTES, MALLOC_CAP_DMA);
  if (!ledDma) { spi_bus_remove_device(ledSpi); ledSpi = nullptr; spi_bus_free(LED_SPI_HOST); return false; }
  ledKind = 1;
  return true;
#else
  (void)pin;
  return false;
#endif
}
static bool ledOutOpen(int pin) {
  memset(ledWire, 0, sizeof ledWire);
  if (ledSpiOpen(pin)) { DLOG("LED: saida por SPI+DMA no GPIO%d\n", pin); return true; }
  if (!rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_4, 10 * 1000 * 1000)) return false;
  ledKind = 2;
  DLOG("LED: saida por RMT no GPIO%d (SPI indisponivel)\n", pin);
  return true;
}
static void ledOutSend(int pin, int npx) {               // envia npx LEDs de ledWire
  if (ledKind == 1) {
    memset(ledDma, 0, LED_LEAD_BYTES);
    size_t o = LED_LEAD_BYTES + ledEncode3(ledDma + LED_LEAD_BYTES, ledWire, (size_t)npx * 3);
    memset(ledDma + o, 0, LED_RESET_BYTES);
    spi_transaction_t t = {};
    t.length = (o + LED_RESET_BYTES) * 8;
    t.tx_buffer = ledDma;
    spi_device_transmit(ledSpi, &t);
  } else if (ledKind == 2) {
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
}
static void ledOutBlank(int pin) {                       // apaga todos os LEDs que a fita possa ter (até LED_MAX)
  memset(ledWire, 0, sizeof ledWire);
  for (int k = 0; k < 2; k++) ledOutSend(pin, LED_MAX);
}
static void ledOutClose(int pin) {
  if (ledKind == 1) {
    spi_bus_remove_device(ledSpi); ledSpi = nullptr;
    spi_bus_free(LED_SPI_HOST);
    heap_caps_free(ledDma); ledDma = nullptr;
    pinMode(pin, OUTPUT); digitalWrite(pin, LOW);        // mantém a linha em nível baixo (um fio solto poderia acender LEDs ao acaso)
  } else if (ledKind == 2) {
    rmtDeinit(pin);
    free(ledRmtBuf); ledRmtBuf = nullptr; ledRmtCap = 0;
  }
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
struct Btn { uint8_t pin, n; bool on, armed, raw, down, used; uint32_t tRaw, tDown; };
static Btn btn[2] = {{PIN_S1, 1, false, false, false, false, false, 0, 0}, {PIN_S2, 2, false, false, false, false, false, 0, 0}};
#define BTN_LONG_MS   800
#define BTN_RESET_MS  10000                              // S1 + S2 juntos por este tempo: volta ao login de fábrica
static void btnTick(uint32_t now) {
  static bool both = false, done = false;
  static uint32_t bothAt = 0;
  static int shown = -1;
  for (int i = 0; i < 2; i++) {
    Btn& b = btn[i];
    if (!pinFree(b.pin)) { b.on = false; b.down = false; continue; }                 // pad emprestado à fita ou ao display 2
    if (!b.on) { pinMode(b.pin, INPUT_PULLUP); b.on = true; b.armed = b.raw = b.down = false; b.tRaw = now; continue; }
    bool r = digitalRead(b.pin) == BTN_ACTIVE;
    if (r != b.raw) { b.raw = r; b.tRaw = now; }
    if (now - b.tRaw < 30) continue;                                                 // filtro de repique
    if (!b.armed) { if (!r) b.armed = true; continue; }                              // só vale depois de ser visto solto uma vez
    if (r && !b.down) { b.down = true; b.used = false; b.tDown = now; broadcast("{\"t\":\"btn\",\"n\":" + String(b.n) + ",\"d\":1}"); }
    else if (!r && b.down) {
      b.down = false;
      broadcast("{\"t\":\"btn\",\"n\":" + String(b.n) + ",\"d\":0}");
      if (!b.used) doAction(i == 0 ? ioCfg.s1s : ioCfg.s2s);
    } else if (b.down && !b.used && !btn[1 - i].down && now - b.tDown >= BTN_LONG_MS) { b.used = true; doAction(i == 0 ? ioCfg.s1l : ioCfg.s2l); }
  }
  if (btn[0].down && btn[1].down) {
    if (!both) { both = true; done = false; bothAt = now; shown = -1; }
    btn[0].used = btn[1].used = true;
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
// ----- LED1 da placa -----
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
  digitalWrite(PIN_LED1, v != (ioCfg.li != 0) ? HIGH : LOW);
}

static const char* resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "ligou a energia";
    case ESP_RST_SW: return "reinicio por software";
    case ESP_RST_PANIC: return "ERRO DE PROGRAMA (panic)";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "WATCHDOG (programa travou)";
    case ESP_RST_BROWNOUT: return "QUEDA DE TENSAO (brownout)";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    default: return "outro";
  }
}
void setup() {
#if DEBUG_SERIAL
  Serial.begin(115200);
  delay(50);
  DLOG("\n=== TikTok Followers Display %s ===\nUltimo reinicio: %s\n", FW_VERSION, resetReasonText());
#endif
  memSetup();
  xferMux = xSemaphoreCreateMutex();
  rstLogBoot();
  safeMode = rstCrashLoop();
  otaUndone = esp_ota_get_last_invalid_partition() != nullptr;
  crashLoad();
#if BROWNOUT_DETECTOR == 0
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
#endif
#if CPU_MHZ != 240
  setCpuFrequencyMhz(CPU_MHZ);
#endif
  DLOG("Pacote ESP32: %s | PSRAM: %u bytes | Flash: %u MB | Heap livre: %u | Maior bloco: %u | Nucleo %d MHz\n", ESP.getSdkVersion(), (unsigned)ESP.getPsramSize(),
       (unsigned)(ESP.getFlashChipSize() / 1048576UL), (unsigned)ESP.getFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (int)getCpuFrequencyMhz());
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
  fsOk = LittleFS.begin(true);           // true: formata na 1ª vez. Falha se a partição de arquivos não existir
  if (fsOk) { for (int s = 1; s <= NUM_SLOTS; s++) imgLoad(s); for (int s = 1; s <= NUM_VIDS; s++) vidInfoLoad(s); }
  fsRefresh();
  displaysInit();
  if (!canvasOk) DLOG("ERRO: sem memoria para a tela (115 KB). Confira a opcao PSRAM na Arduino IDE.\n");
  if (!psramFound()) {                     // opção da IDE esquecida: sem PSRAM a tela de 115 KB sai da memória interna e a placa fica instável
    DLOG("ATENCAO: PSRAM NAO ENCONTRADA. Na IDE: Ferramentas > PSRAM > Enabled, e grave de novo.\n");
    lcdA.setFont(&lgfx::fonts::Font2); lcdA.setTextSize(1); lcdA.setTextDatum(lgfx::middle_center); lcdA.setTextColor(0xFFFFFFu);
    lcdA.drawString("PSRAM DESLIGADA", 120, 100);
    lcdA.drawString("IDE: Ferramentas >", 120, 125);
    lcdA.drawString("PSRAM > Enabled", 120, 145);
    delay(4000);
  }
  lastLoad(cfg.user, cfg.src);             // mostra já o último número conhecido deste perfil
  currentTarget(shownTarget, shownHave);
  dispVal = shownTarget;
  if (safeMode) { DLOG("MODO SEGURO: 3 reinicios por defeito seguidos. Fita e animacoes desligadas.\n"); showNotice("Modo seguro", "veja a página", 8000, -1); }
  renderAll(true, true, shownTarget, shownHave);
  xTaskCreatePinnedToCore(ledTask, "led", 6144, nullptr, 2, &hLed, 0);
  xTaskCreatePinnedToCore(netTask, "net", 16384, nullptr, 1, &hNet, 0);   // o Wi-Fi começa a conectar já, enquanto o Bluetooth sobe
  authLoad();
  bleSetup();
  // Vigia: se o programa principal (ou a tarefa ociosa do núcleo 0) parar, o ESP32 reinicia em vez de ficar congelado, e registra onde parou.
  esp_task_wdt_config_t wc = {};
  wc.timeout_ms = WDT_TIMEOUT_MS; wc.idle_core_mask = 1; wc.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&wc) == ESP_OK) enableLoopWDT();
}

void loop() {
  {                                                  // uma vez por segundo: guarda na RTC há quanto tempo está ligada e o menor valor de memória livre
    static uint32_t lr = 0;
    uint32_t t = millis();
    if (t - lr >= 1000) { lr = t; rstLog.curUp = t / 1000UL; rstLog.curMin = ESP.getMinFreeHeap(); }
  }
  bleTick();
  upTick();
  otaTick();
  vidUpTick();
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
    float t = (now - animStart) / 1200.0f;
    if (t >= 1.0f) animating = false;
    dispVal = countStep(animFrom, shownTarget, t);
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
      float t = (now - dStart) / 1200.0f;
      if (t >= 1.0f) dAnim = false;
      dVal = countStep(dFrom, dShown, t);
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
  if (!memTight() && !otaBusy) vidTick(now);                      // durante o TLS, com a memória apertada, a animação espera (ela volta sozinha)
#if DEBUG_SERIAL
  {                                                  // a cada 30 s, sempre: memória e pilhas (ajuda a achar vazamento ou falta de pilha)
    static uint32_t l30 = 0;
    if (now - l30 >= 30000UL) {
      l30 = now;
      DLOG("MEM t=%lus heap=%u min=%u maior=%u psram=%u pilha_livre(loop/net/led)=%u/%u/%u wifi=%d rssi=%d\n", (unsigned long)(now / 1000), (unsigned)ESP.getFreeHeap(),
           (unsigned)ESP.getMinFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)ESP.getFreePsram(),
           (unsigned)uxTaskGetStackHighWaterMark(NULL), (unsigned)stackLeft(hNet), (unsigned)stackLeft(hLed), (int)wifiSt, (int)(wifiSt == 3 ? WiFi.RSSI() : 0));
    }
  }
  {                                                  // enquanto uma animação toca, escreve a cada 2 s o estado da memória (acha vazamento e falta de pilha)
    static uint32_t lm = 0;
    if ((vp[0].slot || vp[1].slot) && now - lm >= 2000) {
      lm = now;
      DLOG("VID t=%lus heap=%u min=%u maior=%u psram=%u pilha_livre=%u quadros=%u falhas=%u media=%uus wifi=%d\n", (unsigned long)(now / 1000),
           (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
           (unsigned)ESP.getFreePsram(), (unsigned)uxTaskGetStackHighWaterMark(NULL), (unsigned)jpgN, (unsigned)jpgFail,
           (unsigned)(jpgN ? jpgUs / jpgN : 0), (int)wifiSt);
      jpgUs = 0; jpgN = 0;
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
  delay(5);
}
