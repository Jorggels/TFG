#ifndef FS400_H
#define FS400_H

#include <stdint.h>
#include "esp_err.h"

// Prototipos de las funciones para que main.c las pueda utilizar
esp_err_t i2c_master_init(void);
esp_err_t sht30_read_data(float *temperature, float *humidity);
esp_err_t tca9548a_select_channel(uint8_t channel);


#endif // FS400_H