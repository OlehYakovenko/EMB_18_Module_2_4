#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"

#define BUTTON_PIN GPIO_NUM_5

static const char *TAG = "TASK01";

static TaskHandle_t button_task_handle = NULL;

static void button_isr_handler(void *arg)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    vTaskNotifyGiveFromISR(
        button_task_handle,
        &higher_priority_task_woken
    );

    if (higher_priority_task_woken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

void app_main(void)
{
    button_task_handle = xTaskGetCurrentTaskHandle();

    gpio_config_t config = {
        .pin_bit_mask = (1ULL << BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };

    ESP_ERROR_CHECK(gpio_config(&config));

    ESP_ERROR_CHECK(gpio_install_isr_service(0));

    ESP_ERROR_CHECK(gpio_isr_handler_add(
        BUTTON_PIN,
        button_isr_handler,
        NULL
    ));

    uint32_t interrupt_count = 0;

    ESP_LOGI(TAG, "Task 01: No debounce");
    ESP_LOGI(TAG, "Waiting for button interrupts...");

    while (1) {
        uint32_t events = ulTaskNotifyTake(
            pdTRUE,
            portMAX_DELAY
        );

        for (uint32_t i = 0; i < events; i++) {
            interrupt_count++;

            ESP_LOGI(
                TAG,
                "Interrupt count: %lu",
                (unsigned long)interrupt_count
            );
        }
    }
}