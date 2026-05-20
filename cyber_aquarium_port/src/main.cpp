#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <esp_heap_caps.h>

#include "board_pins.h"
#include "config.h"
#include "core/ascii_tank.h"
#include "core/gfx.h"

namespace {

Adafruit_ST7789 tft(PIN_LCD_CS, PIN_LCD_DC, PIN_LCD_RST);

// 行指针表 + 每行像素缓冲。帧缓冲不再要求 115KB 连续块：
// 先尝试整块分配（最快），失败则逐行分配（每行 480B，几乎必成）。
uint16_t **rowPtrs = nullptr;
uint16_t *framebuffer = nullptr;  // 整块快速路径（可能为 nullptr）
bool fbPerRow = false;
gfx::Canvas canvas{nullptr, 0, 0, gfx::W, gfx::H};
tank::Tank *aquarium = nullptr;

constexpr uint32_t kFrameIntervalMs = 1000 / cfg::kFps;

void initDisplay() {
    pinMode(PIN_LCD_BL, OUTPUT);
    digitalWrite(PIN_LCD_BL, HIGH);

    SPI.begin(PIN_LCD_SCLK, PIN_LCD_MISO, PIN_LCD_MOSI, PIN_LCD_CS);
    tft.init(LCD_W, LCD_H);
    tft.setRotation(0);
    tft.invertDisplay(true);
    tft.setSPISpeed(27000000);
    tft.fillScreen(0x0000);
}

// 分配帧缓冲：优先整块，失败则逐行。返回是否成功。
bool allocFramebuffer() {
    rowPtrs = (uint16_t **)heap_caps_malloc(gfx::H * sizeof(uint16_t *), MALLOC_CAP_8BIT);
    if (!rowPtrs) return false;

    framebuffer = (uint16_t *)heap_caps_malloc(
        (size_t)gfx::W * gfx::H * sizeof(uint16_t), MALLOC_CAP_8BIT);
    if (framebuffer) {
        for (int y = 0; y < gfx::H; y++) rowPtrs[y] = framebuffer + (size_t)y * gfx::W;
        fbPerRow = false;
        Serial.printf("[fb] contiguous ok, largest_before=%u\n",
                      (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
        return true;
    }

    // 逐行分配（每行 W*2=480 字节）
    Serial.println("[fb] contiguous failed, allocating per-row");
    for (int y = 0; y < gfx::H; y++) {
        rowPtrs[y] = (uint16_t *)heap_caps_malloc((size_t)gfx::W * sizeof(uint16_t), MALLOC_CAP_8BIT);
        if (!rowPtrs[y]) {
            Serial.printf("[fb] per-row failed at y=%d\n", y);
            return false;
        }
    }
    fbPerRow = true;
    Serial.println("[fb] per-row ok");
    return true;
}

void initTank() {
    aquarium->begin(millis());
    aquarium->set_cartoon(cfg::kDefaultStyle != 0);

    // 展示配置：4 条普通鱼 + 1 只水母（共 5）。begin() 默认播种 3 条，先补到 4 条。
    while (aquarium->fish_count() < 4) {
        aquarium->add_fish();
    }
    // 追加一只发光水母（SP_JELLY，温吞慢漂、呼吸脉动）
    aquarium->add_fish((int)tank::SP_JELLY);
}

void pushFrame() {
    // 整窗一次寻址，逐行推送像素（行在显示顺序上是连续的）。
    tft.startWrite();
    tft.setAddrWindow(0, 0, gfx::W, gfx::H);
    for (int y = 0; y < gfx::H; y++) {
        tft.writePixels(rowPtrs[y], gfx::W);
    }
    tft.endWrite();
}

void renderFrame(float dt) {
    aquarium->step(dt);
    aquarium->render(canvas);
    pushFrame();
}

uint32_t frameDelay(uint32_t now) {
    static uint32_t nextFrame = 0;
    if (nextFrame == 0) nextFrame = now + kFrameIntervalMs;
    if (now < nextFrame) return nextFrame - now;
    nextFrame += kFrameIntervalMs;
    if (nextFrame < now) nextFrame = now + kFrameIntervalMs;
    return 0;
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(100);

    Serial.printf("[mem] free=%u largest=%u\n",
                  (unsigned)ESP.getFreeHeap(),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));

    if (!allocFramebuffer()) {
        Serial.println("[fatal] framebuffer allocation failed");
        while (true) delay(1000);
    }
    canvas.rows = rowPtrs;

    aquarium = new tank::Tank();
    if (!aquarium) {
        Serial.println("[fatal] tank allocation failed");
        while (true) delay(1000);
    }

    initDisplay();
    initTank();

    Serial.printf("[cyber-aquarium] fish=%d fps=%d per_row=%d\n",
                  aquarium->fish_count(), cfg::kFps, (int)fbPerRow);
}

void loop() {
    static uint32_t lastFrame = 0;
    const uint32_t now = millis();

    float dt = lastFrame ? static_cast<float>(now - lastFrame) / 1000.0f
                         : 1.0f / static_cast<float>(cfg::kFps);
    lastFrame = now;

    if (dt > 0.12f) dt = 0.12f;
    if (dt < 0.001f) dt = 0.001f;

    renderFrame(dt);

    const uint32_t remaining = frameDelay(millis());
    if (remaining > 0 && remaining < 100) {
        delay(remaining);
    } else if (remaining >= 100) {
        // If rendering is behind schedule, skip ahead instead of freezing.
        frameDelay(millis() + kFrameIntervalMs);
    }
}
