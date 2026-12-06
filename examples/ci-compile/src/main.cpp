// Compile-only consumer: links the STM32 target code the way the Nivalo
// ESP32 bridge uses it. CI builds this sketch; it is never flashed.

#include <Arduino.h>
#include <Adafruit_DAP.h>

namespace {

constexpr int kSwclkPin = 13;
constexpr int kSwdioPin = 12;
constexpr int kResetPin = 27;
constexpr uint32_t kFlashBase = 0x08000000;

Adafruit_DAP_STM32 dap;
uint8_t image[256];

// Told about each failure; it returns, and the call that failed reports it.
void onDapError(const char *message) { Serial.println(message); }

}  // namespace

void setup() {
  Serial.begin(115200);
  if (!dap.begin(kSwclkPin, kSwdioPin, kResetPin, &onDapError) || !dap.targetConnect()) {
    Serial.printf("connect failed: %s\n", dap.error_message);
    return;
  }

  uint32_t id = 0;
  if (dap.select(&id)) {
    Serial.printf("STM32 %s id=0x%08lx flash=%lu\n", dap.target_device.name, static_cast<unsigned long>(id),
                  static_cast<unsigned long>(dap.target_device.flash_size));
    dap.unprotectBoot();
    uint32_t firstWord = 0;
    uint32_t crc = 0;
    if (dap.programPrepare(kFlashBase, sizeof(image)) && dap.programFlash(kFlashBase, image, sizeof(image), true) &&
        dap.verifyFlash(kFlashBase, image, sizeof(image)) && dap.dap_read_word(kFlashBase, &firstWord) &&
        dap.computeFlashCRC32(kFlashBase, sizeof(image), &crc)) {
      Serial.printf("first word=0x%08lx crc32=0x%08lx\n", static_cast<unsigned long>(firstWord),
                    static_cast<unsigned long>(crc));
    } else {
      Serial.printf("programming failed: %s\n", dap.error_message);
    }
    dap.protectBoot();
    dap.deselect();
  }
  dap.dap_disconnect();
}

void loop() {}
