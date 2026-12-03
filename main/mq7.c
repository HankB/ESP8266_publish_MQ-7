#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/adc.h"
#include "driver/pwm.h"
#include "esp_system.h"
#include "my_main.h"
#include "my_wifi.h"
#include "my_mqtt.h"
#include "mq7.h"

static const char *TAG = "MQ7";

#define MQ7_CTRL_GPIO          4U
#define MQ7_PWM_CHANNEL        0U
#define MQ7_PWM_PERIOD_US      5000U      /* 200 Hz PWM period */
#define MQ7_PWM_DUTY_SOLID_US  5000U      /* 100% duty for 60s solid-on phase */
#define MQ7_PWM_DUTY_LOW_US    1450U      /* ~29.2% duty for 90s PWM phase */

#define MQ7_SOLID_PHASE_MS     (60U * 1000U)
#define MQ7_PWM_PHASE_MS       (90U * 1000U)

#define MQ7_ADC_SAMPLES        8U
#define MQ7_RAW_ZERO_OFFSET    18.0f
#define MQ7_MV_PER_COUNT       2.806f

#define payload_len 100
static char payload_buf[payload_len];
#define topic_len   64
static char topic_buf[topic_len];

static esp_err_t mq7_apply_duty(uint32_t duty_us)
{
    esp_err_t err = pwm_stop(0);
    if (err != ESP_OK) {
        return err;
    }

    err = pwm_set_duty(MQ7_PWM_CHANNEL, duty_us);
    if (err != ESP_OK) {
        return err;
    }

    return pwm_start();
}

static void mq7_take_measurement(void)
{
    uint32_t sum = 0;
    uint16_t sample = 0;
    uint16_t valid = 0;

    for (uint16_t i = 0; i < MQ7_ADC_SAMPLES; i++) {
        if (adc_read(&sample) == ESP_OK) {
            sum += sample;
            valid++;
        } else {
            ESP_LOGW(TAG, "adc_read failed on sample %u", i);
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }

    if (valid == 0U) {
        ESP_LOGE(TAG, "No valid ADC samples collected");
        return;
    }

    float avg_raw = (float)sum / (float)valid;
    int mv = (int)((avg_raw - MQ7_RAW_ZERO_OFFSET) * MQ7_MV_PER_COUNT);

    ESP_LOGI(TAG, "Start of 60s solid phase -> avg_raw: %.2f | est: %d mV",
             avg_raw, mv);
    snprintf(payload_buf, payload_len, "{\"heap\":%d, \"t\":%ld, \"uptime\":%ld, \"raw\":%.2f, \"est_mV\": %d, \"device\":\"MQ-7\"}",
        esp_get_free_heap_size(), now, uptime, avg_raw, mv);
    mqtt_publish(topic_buf, payload_buf);

}

static void mq7_cycle_task(void *pvParameters)
{
    (void)pvParameters;

    while (1) {
        /* Phase 1: Solid ON for 60s, sample immediately at transition */
        ESP_LOGI(TAG, "Phase: 60s solid ON");
        ESP_ERROR_CHECK(mq7_apply_duty(MQ7_PWM_DUTY_SOLID_US));

        mq7_take_measurement();
        vTaskDelay(pdMS_TO_TICKS(MQ7_SOLID_PHASE_MS));

        /* Phase 2: PWM ON for 90s */
        ESP_LOGI(TAG, "Phase: 90s PWM (duty=%u/%u us)",
                 MQ7_PWM_DUTY_LOW_US, MQ7_PWM_PERIOD_US);
        ESP_ERROR_CHECK(mq7_apply_duty(MQ7_PWM_DUTY_LOW_US));

        vTaskDelay(pdMS_TO_TICKS(MQ7_PWM_PHASE_MS));
    }
}

esp_err_t proj_MQ7_init(void)
{
    const uint32_t pin_list[1] = { MQ7_CTRL_GPIO };
    uint32_t duties[1] = { MQ7_PWM_DUTY_SOLID_US };
    float phase[1] = { 0 };
    esp_err_t err;
    
    adc_config_t adc_config = {
        .mode = ADC_READ_TOUT_MODE,
        .clk_div = 8,
    };
    err = adc_init(&adc_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "adc_init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = pwm_init(MQ7_PWM_PERIOD_US, duties, 1, pin_list);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "pwm_init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = pwm_set_phases(phase);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "pwm_set_phases failed: %s", esp_err_to_name(err));
        return err;
    }

    err = pwm_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "pwm_start failed: %s", esp_err_to_name(err));
        return err;
    }

    BaseType_t created = xTaskCreate(
        mq7_cycle_task,
        "mq7_cycle_task",
        2048,
        NULL,
        5,
        NULL
    );

    if (created != pdPASS) {
        ESP_LOGE(TAG, "Failed to create mq7_cycle_task");
        return ESP_FAIL;
    }

    // build topic using hostname
    snprintf(topic_buf, topic_len, "HA/%s/lab/CO", get_my_hostname());    

    return ESP_OK;
}