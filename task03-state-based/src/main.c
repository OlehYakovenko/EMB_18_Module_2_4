
#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BTN_GPIO GPIO_NUM_5
#define DEBOUNCE_MS 50
#define RELEASE_GUARD_MS 50
#define POLLING_MS 10

static const char *TAG = "TASK03";

static volatile bool btn_irq_pending = false;
static uint32_t press_count = 0;

/* Interrupt handler */
static void IRAM_ATTR gpio_isr_handler(void *arg)
{
    (void)arg;
    btn_irq_pending = true;
}

/* GPIO configuration */
static void setup_button_irq(void)
{
    gpio_config_t config = {
        .pin_bit_mask = 1ULL << BTN_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };

    ESP_ERROR_CHECK(gpio_config(&config));

    ESP_ERROR_CHECK(
        gpio_install_isr_service(ESP_INTR_FLAG_IRAM)
    );

    ESP_ERROR_CHECK(
        gpio_isr_handler_add(
            BTN_GPIO,
            gpio_isr_handler,
            NULL
        )
    );
}

/* Wait for stable button release */
static void wait_for_release(void)
{
    uint32_t stable_ms = 0;

    while (stable_ms < RELEASE_GUARD_MS) {

        vTaskDelay(pdMS_TO_TICKS(POLLING_MS));

        if (gpio_get_level(BTN_GPIO) == 1) {
            stable_ms += POLLING_MS;
        } else {
            stable_ms = 0;
        }
    }
}

/* Process button event */
static void handle_button_if_needed(void)
{
    if (!btn_irq_pending) {
        return;
    }

    btn_irq_pending = false;

    vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_MS));

    if (gpio_get_level(BTN_GPIO) != 0) {
        ESP_LOGW(TAG, "Ignored: button is not pressed");
        return;
    }

    press_count++;

    ESP_LOGI(
        TAG,
        "Press count: %lu",
        (unsigned long)press_count
    );

    wait_for_release();

    btn_irq_pending = false;

    ESP_LOGI(TAG, "Button released. Ready");
}

void app_main(void)
{
    setup_button_irq();

    ESP_LOGI(TAG, "State-based debounce started");
    ESP_LOGI(TAG, "Press debounce: 50 ms");
    ESP_LOGI(TAG, "Release guard: 50 ms");

    while (1) {
        handle_button_if_needed();
        vTaskDelay(pdMS_TO_TICKS(POLLING_MS));
    }
}
