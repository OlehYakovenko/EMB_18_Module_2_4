
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BTN_GPIO GPIO_NUM_5
#define POLLING_MS 10
#define DEBOUNCE_MS 50

static const char *TAG = "TASK04";

typedef enum {
    RELEASED,
    PRESS_DEBOUNCE,
    PRESSED,
    RELEASE_DEBOUNCE
} button_state_t;

static button_state_t state = RELEASED;

static uint32_t stable_ms = 0;
static uint32_t press_count = 0;

/* GPIO configuration without interrupts */
static void setup_button(void)
{
    gpio_config_t config = {
        .pin_bit_mask = 1ULL << BTN_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&config));
}

/* Button state machine */
static void process_button(void)
{
    int level = gpio_get_level(BTN_GPIO);

    switch (state) {

        case RELEASED:

            if (level == 0) {
                stable_ms = 0;
                state = PRESS_DEBOUNCE;
            }

            break;

        case PRESS_DEBOUNCE:

            if (level == 0) {

                stable_ms += POLLING_MS;

                if (stable_ms >= DEBOUNCE_MS) {

                    state = PRESSED;
                    stable_ms = 0;
                    press_count++;

                    ESP_LOGI(
                        TAG,
                        "Press count: %lu",
                        (unsigned long)press_count
                    );
                }

            } else {
                stable_ms = 0;
                state = RELEASED;
            }

            break;

        case PRESSED:

            if (level == 1) {
                stable_ms = 0;
                state = RELEASE_DEBOUNCE;
            }

            break;

        case RELEASE_DEBOUNCE:

            if (level == 1) {

                stable_ms += POLLING_MS;

                if (stable_ms >= DEBOUNCE_MS) {

                    stable_ms = 0;
                    state = RELEASED;

                    ESP_LOGI(
                        TAG,
                        "Button released. Ready"
                    );
                }

            } else {
                stable_ms = 0;
                state = PRESSED;
            }

            break;
    }
}

void app_main(void)
{
    setup_button();

    ESP_LOGI(TAG, "Polling debounce started");
    ESP_LOGI(TAG, "Polling interval: 10 ms");
    ESP_LOGI(TAG, "Debounce threshold: 50 ms");

    while (1) {
        process_button();
        vTaskDelay(pdMS_TO_TICKS(POLLING_MS));
    }
}
