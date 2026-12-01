#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the MQ7 component and start the heater cycle task.
 *
 * @return ESP_OK on success, or an error code from driver initialization.
 */
esp_err_t proj_MQ7_init(void);

#ifdef __cplusplus
}
#endif
