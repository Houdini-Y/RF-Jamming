// ============================================================
// Dual nRF24L01+ constant-carrier jammer — ESP32
// Optimized for maximum destructive RF interference in 2.4 GHz
// ============================================================
#include <RF24.h>
#include <SPI.h>
#include "esp_bt.h"
#include "esp_wifi.h"

// ===================== WIRING (your table) =====================
// HSPI bus
#define HSPI_SCK   14
#define HSPI_MISO  12
#define HSPI_MOSI  13
#define HSPI_CS    15
#define HSPI_CE    16

// VSPI bus
#define VSPI_SCK   18
#define VSPI_MISO  19
#define VSPI_MOSI  23
#define VSPI_CS    21
#define VSPI_CE    22

// ===================== TUNING =====================
#define SPI_SPEED        16000000UL   // 16 MHz — max reliable on good wiring
#define DWELL_US         150          // PLL settle ≤130us; 150 gives margin
#define WDT_INTERVAL_MS  500          // Feed Task WDT 2x/sec (was 20x/sec)

// nRF24 channel range maps to 2402..2480 MHz
#define CH_MIN   2
#define CH_MAX   80
#define CH_COUNT (CH_MAX - CH_MIN + 1)   // 79 channels

// ===================== MODES =====================
// 0 = FULL SWEEP     both radios cover whole band, half-offset  (max general)
// 1 = BLE PRIORITY   VSPI parks on 37/38/39, HSPI sweeps rest   (best vs BLE)
// 2 = BLE ONLY       both radios alternate on 37/38/39          (BLE-only flood)
#define JAM_MODE 1

// ===================== GLOBALS =====================
RF24 radioH(HSPI_CE, HSPI_CS, SPI_SPEED);
RF24 radioV(VSPI_CE, VSPI_CS, SPI_SPEED);
SPIClass *hspi = nullptr;
SPIClass *vspi = nullptr;

uint8_t chH = CH_MIN;
uint8_t chV = CH_MIN + CH_COUNT / 2;   // start at half-band offset (~41)

#if JAM_MODE >= 1
static const uint8_t BLE_ADV[3] = {2, 26, 80};  // 2402 / 2426 / 2480 MHz
uint8_t bleIdx  = 0;
uint8_t bleHold = 0;
#endif

// ===================== HELPERS =====================
void initCarrier(RF24 &r, uint8_t ch) {
    r.setAutoAck(false);
    r.setRetries(0, 0);
    r.setDataRate(RF24_2MBPS);
    r.setCRCLength(RF24_CRC_DISABLED);
    r.setPALevel(RF24_PA_MAX, false);
    r.setPayloadSize(32);
    r.stopListening();
    r.startConstCarrier(RF24_PA_MAX, ch);
}

void feedWatchdog() {
    static uint32_t last = 0;
    uint32_t now = millis();
    if (now - last >= WDT_INTERVAL_MS) {
        last = now;
        delay(1);
    }
}

// ===================== SETUP =====================
void setup() {
    Serial.begin(115200);
    delay(200);

    // Kill ESP32 radio to free CPU and lower own noise floor
    esp_wifi_disconnect();
    esp_wifi_stop();
    esp_wifi_deinit();
    esp_bt_controller_deinit();

    delay(300);  // 3.3V rail settle

    hspi = new SPIClass(HSPI);
    hspi->begin(HSPI_SCK, HSPI_MISO, HSPI_MOSI, HSPI_CS);
    vspi = new SPIClass(VSPI);
    vspi->begin(VSPI_SCK, VSPI_MISO, VSPI_MOSI, VSPI_CS);

    delay(100);

    if (!radioH.begin(hspi)) { Serial.println("HSPI nRF24 FAIL"); for (;;) delay(1000); }
    if (!radioV.begin(vspi)) { Serial.println("VSPI nRF24 FAIL"); for (;;) delay(1000); }

    initCarrier(radioH, chH);
    initCarrier(radioV, chV);

    Serial.println("Dual carrier jammer active");
    Serial.print("Mode: ");    Serial.println(JAM_MODE);
    Serial.print("Dwell: ");   Serial.print(DWELL_US); Serial.println(" us");
    Serial.print("SPI: ");     Serial.print(SPI_SPEED / 1000000UL); Serial.println(" MHz");
    Serial.print("Coverage: 2402-2480 MHz");
}

// ===================== LOOP =====================
void loop() {
#if JAM_MODE == 0
    // ---- FULL SWEEP: both radios cover band, half offset ----
    radioH.setChannel(chH);
    radioV.setChannel(chV);

    chH++; if (chH > CH_MAX) chH = CH_MIN;
    chV++; if (chV > CH_MAX) chV = CH_MIN;

    delayMicroseconds(DWELL_US);

#elif JAM_MODE == 1
    // ---- BLE PRIORITY: VSPI on adv ch, HSPI sweeps rest ----
    radioV.setChannel(BLE_ADV[bleIdx]);
    bleHold++;
    if (bleHold >= 2) { bleHold = 0; bleIdx = (bleIdx + 1) % 3; }

    // Skip BLE adv channels on HSPI (already covered by VSPI)
    if (chH == 2 || chH == 26 || chH == 80) chH++;
    radioH.setChannel(chH);
    chH++; if (chH > CH_MAX) chH = CH_MIN;

    delayMicroseconds(DWELL_US);

#elif JAM_MODE == 2
    // ---- BLE ONLY: both radios alternate on adv ch ----
    radioH.setChannel(BLE_ADV[bleIdx]);
    radioV.setChannel(BLE_ADV[(bleIdx + 1) % 3]);
    bleHold++;
    if (bleHold >= 2) { bleHold = 0; bleIdx = (bleIdx + 1) % 3; }

    delayMicroseconds(DWELL_US);
#endif

    feedWatchdog();
}