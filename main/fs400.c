#include <stdio.h>
#include "esp_log.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "SHT30_SENSOR";

// Configuración de Pines y Bus I2C
#define I2C_MASTER_SCL_IO           22          // Pin SCL
#define I2C_MASTER_SDA_IO           21          // Pin SDA
#define I2C_MASTER_NUM              I2C_NUM_0   // Puerto I2C interno
#define I2C_MASTER_FREQ_HZ          10000       //Bajado a 10kHz para dar estabilidad       //100000      // 100kHz estándar
#define I2C_MASTER_TX_BUF_DISABLE   0           
#define I2C_MASTER_RX_BUF_DISABLE   0           

// Parámetros del SHT30
#define SHT30_SENSOR_ADDR           0x44        // Dirección I2C por defecto
#define SHT30_CMD_MEAS_MSB          0x24        // Comando MSB
#define SHT30_CMD_MEAS_LSB          0x00        // Comando LSB
#define TCA9548A_ADDR 0x70                      // Dirección I2C por defecto del multiplexor

/**
 * @brief Inicializa el periférico I2C maestro (Sintaxis válida para v4.4.1)
 */
esp_err_t i2c_master_init(void) {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ
    }; // Nota: Sin .clk_flags para evitar errores en v4.4
    
    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) return err;
    
    return i2c_driver_install(I2C_MASTER_NUM, conf.mode, I2C_MASTER_RX_BUF_DISABLE, I2C_MASTER_TX_BUF_DISABLE, 0);
}

/**
 * @brief Tarea principal para leer el sensor periódicamente
 */
/*void sht30_read_task(void *pvParameters) {
    // CORRECCIÓN: Declaración correcta de un array en C puro utilizando corchetes []
    uint8_t cmd[] = {SHT30_CMD_MEAS_MSB, SHT30_CMD_MEAS_LSB};
    // CORRECCIÓN: Asignación de un array (búfer de datos) de 6 posiciones fijas
    uint8_t data[6] = {0};

    while (1) {
        // 1. Enviar comando de medición al SHT30
        esp_err_t err = i2c_master_write_to_device(I2C_MASTER_NUM, SHT30_SENSOR_ADDR, cmd, 2, pdMS_TO_TICKS(100));
        
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Error enviando comando I2C: %s", esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(2000));
            continue;
        }

        // 2. Esperar el tiempo de conversión física del sensor
        vTaskDelay(pdMS_TO_TICKS(20));

        // 3. Leer los 6 bytes del SHT30 (2B Temp + 1B CRC + 2B Humedad + 1B CRC)
        err = i2c_master_read_from_device(I2C_MASTER_NUM, SHT30_SENSOR_ADDR, data, 6, pdMS_TO_TICKS(100));

        if (err == ESP_OK) {
            // 4. Conversión matemática uniendo los bytes individuales desplazados
            uint16_t raw_temp = (data[0] << 8) | data[1];
            uint16_t raw_hum  = (data[3] << 8) | data[4];

            float temperature = -45.0f + (175.0f * ((float)raw_temp / 65535.0f));
            float humidity    = 100.0f * ((float)raw_hum / 65535.0f);

            // Imprimir resultados en consola
            ESP_LOGI(TAG, "Temperatura: %.2f ºC | Humedad: %.2f %%", temperature, humidity);
        } else {
            ESP_LOGE(TAG, "Error leyendo datos del SHT30: %s", esp_err_to_name(err));
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}*/
esp_err_t sht30_read_data(float *temperature, float *humidity) {
    uint8_t cmd[] = {SHT30_CMD_MEAS_MSB, SHT30_CMD_MEAS_LSB};
    uint8_t data[6] = {0};

    // 1. Enviar comando de medición al SHT30
    esp_err_t err = i2c_master_write_to_device(I2C_MASTER_NUM, SHT30_SENSOR_ADDR, cmd, 2, pdMS_TO_TICKS(100));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error enviando comando I2C: %s", esp_err_to_name(err));
        return ESP_FAIL;
    }

    // 2. Esperar el tiempo de conversión física del sensor (Alta precisión requiere ~15ms)
    vTaskDelay(pdMS_TO_TICKS(20));

    // 3. Leer los 6 bytes del SHT30
    err = i2c_master_read_from_device(I2C_MASTER_NUM, SHT30_SENSOR_ADDR, data, 6, pdMS_TO_TICKS(100));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error leyendo datos del SHT30: %s", esp_err_to_name(err));
        return ESP_FAIL;
    }

    // 4. Conversión matemática uniendo los bytes individuales desplazados
    uint16_t raw_temp = (data[0] << 8) | data[1];
    uint16_t raw_hum  = (data[3] << 8) | data[4];

    // Asignar los valores calculados a las variables externas a través de los punteros
    *temperature = -45.0f + (175.0f * ((float)raw_temp / 65535.0f));
    *humidity    = 100.0f * ((float)raw_hum / 65535.0f);

    ESP_LOGI(TAG, "Lectura SHT30 exitosa -> T: %.2f *C | H: %.2f %%", *temperature, *humidity);
    return ESP_OK;
}

esp_err_t tca9548a_select_channel(uint8_t channel) {
    if (channel > 7) return ESP_ERR_INVALID_ARG;
    uint8_t data = (1 << channel); // Activa solo el bit del canal elegido (0 -> 0x01, 1 -> 0x02...)
    return i2c_master_write_to_device(I2C_MASTER_NUM, TCA9548A_ADDR, &data, 1, pdMS_TO_TICKS(100));
}