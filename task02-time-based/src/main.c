#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BTN_GPIO GPIO_NUM_5
#define DEBOUNCE_US 50000
#define BUFFER_SIZE 256

static const char *TAG = "TASK02";

static int64_t timestamps[BUFFER_SIZE];
static uint32_t irq_count = 0;
static uint32_t dropped_count = 0;

static portMUX_TYPE buffer_lock = portMUX_INITIALIZER_UNLOCKED;

/* ISR: capture interrupt timestamp */
static void gpio_isr_handler(void *arg)
{
    (void)arg;

    int64_t now = esp_timer_get_time();

    portENTER_CRITICAL_ISR(&buffer_lock);

    if (irq_count < BUFFER_SIZE) {
        timestamps[irq_count] = now;
        irq_count++;
    } else {
        dropped_count++;
    }

    portEXIT_CRITICAL_ISR(&buffer_lock);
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
    ESP_ERROR_CHECK(gpio_install_isr_service(0));

    ESP_ERROR_CHECK(
        gpio_isr_handler_add(
            BTN_GPIO,
            gpio_isr_handler,
            NULL
        )
    );
}

void app_main(void)
{
    uint32_t processed_count = 0;
    uint32_t accepted_count = 0;
    uint32_t rejected_count = 0;
    uint32_t reported_dropped = 0;

    int64_t previous_irq_time = 0;

    setup_button_irq();

    ESP_LOGI(TAG, "Time-based debounce started");
    ESP_LOGI(TAG, "Debounce threshold: 50 ms");

    while (1) {

        int64_t current_irq_time = 0;
        bool event_available = false;
        uint32_t dropped;

        portENTER_CRITICAL(&buffer_lock);

        if (processed_count < irq_count) {
            current_irq_time =
                timestamps[processed_count];

            event_available = true;
        }

        dropped = dropped_count;

        portEXIT_CRITICAL(&buffer_lock);

        if (event_available) {

            int64_t delta =
                current_irq_time - previous_irq_time;

            if (processed_count == 0 ||
                delta >= DEBOUNCE_US) {

                accepted_count++;

                ESP_LOGI(
                    TAG,
                    "IRQ: %" PRIu32
                    " | ACCEPTED: %" PRIu32
                    " | Delta: %" PRId64 " us",
                    processed_count + 1,
                    accepted_count,
                    delta
                );

            } else {

                rejected_count++;

                ESP_LOGW(
                    TAG,
                    "IRQ: %" PRIu32
                    " | REJECTED: %" PRIu32
                    " | Delta: %" PRId64 " us",
                    processed_count + 1,
                    rejected_count,
                    delta
                );
            }

            previous_irq_time = current_irq_time;
            processed_count++;
        }

        if (dropped != reported_dropped) {
            ESP_LOGW(
                TAG,
                "Buffer overflow. Dropped: %" PRIu32,
                dropped
            );

            reported_dropped = dropped;
        }

        if (!event_available) {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}