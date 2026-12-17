#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include "sdkconfig.h"
#include "soc/soc_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/adc.h"
#include "driver/rtc_io.h"
#include "driver/ledc.h"
#include "driver/i2c.h"
#include "esp_adc_cal.h"
#include "soc/rtc.h"
#include "ulp.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "string.h"
#include "esp_system.h"
#include "nvs_flash.h"

#include "ds18b20.h"  // Librería para la sonda de temperatura.
#include "conexion_mqtt_thingsboard.c"
#include "conexion_http_telegram.c"
#include "credentials.h"
#include "fs400.h"


#define TEMP_SENSOR_PIN     GPIO_NUM_14  // Sonda de temperatura.
#define Presion_1  ADC1_CHANNEL_4  // Sensor 
#define Presion_2  ADC1_CHANNEL_5  // Sensor   
#define Humedad_1  ADC1_CHANNEL_6  // Sensor     
#define Humedad_2  ADC1_CHANNEL_7  // Sensor 

#define LEDC_TIMER              LEDC_TIMER_0
#define LEDC_MODE               LEDC_LOW_SPEED_MODE
#define LEDC_OUTPUT_IO          (5) // Define the output GPIO
#define LEDC_CHANNEL            LEDC_CHANNEL_0
#define LEDC_DUTY_RES           LEDC_TIMER_13_BIT // Set duty resolution to 13 bits
#define LEDC_DUTY               (4096) // Set duty to 50%. (2 ** 13) * 50% = 4096
#define LEDC_FREQUENCY          (4000) // Frequency in Hertz. Set frequency at 4 kHz

static const char *SBC = PROYECTO;

static esp_adc_cal_characteristics_t adc1_chars;
static RTC_DATA_ATTR struct timeval sleep_enter_time;


float tempValor1 = 25.0, tempValor2 = 25.0, humValor1, humValor2, preValor1, preValor2, watValor1, watValor2, voltaje; 
float sht30_temp1 = 0.0, sht30_hum1 = 0.0, sht30_temp2 = 0.0, sht30_hum2 = 0.0, sht30_temp3 = 0.0, sht30_hum3 = 0.0, sht30_temp4 = 0.0, sht30_hum4 = 0.0, sht30_temp5 = 0.0, sht30_hum5 = 0.0;

int cont = 0;

void sensor_temperatura(int cont) {
    if(cont == 0){
    tempValor1 = ds18b20_get_temp(); 
    printf("Temperatura: %0.1f ºC\n", tempValor1);
    }else{
    tempValor2 = ds18b20_get_temp(); 
    printf("Temperatura: %0.1f ºC\n", tempValor2);
    }
   
}

void sensor_presion(adc1_channel_t canal, int numSensor, int cont) {
    voltaje = esp_adc_cal_raw_to_voltage(adc1_get_raw(canal), &adc1_chars); 
    if(cont == 0){
        watValor1 = voltaje * 100 / 1045;
        watValor1 = 100 - watValor1;
        preValor1 = (voltaje * 239) * 10 / 1045;
        printf("Watermark-%d: \tPresion: %fmb\tHumedad: %f%%\n",numSensor, preValor1, watValor1);
    }else{
        watValor2 = voltaje * 100 / 1045;
        watValor2 = 100 - watValor2;
        preValor2 = (voltaje * 239) * 10 / 1045;
        printf("Watermark-%d: \tPresion: %fmb\tHumedad: %f%%\n",numSensor, preValor2, watValor2);
    }
   
    
}

void sensor_humedad(adc1_channel_t canal, int numSensor, int cont) {
    voltaje = esp_adc_cal_raw_to_voltage(adc1_get_raw(canal), &adc1_chars); 
    if(cont == 0){
    humValor1 = voltaje * 100 / 4095;
    printf("Moisture Soil-%d: \tHumedad: %f%%\n",numSensor, humValor1);
    }else{
    humValor2 = voltaje * 100 / 4095;
    printf("Moisture Soil-%d: \tHumedad: %f%%\n",numSensor, humValor2);
    }
}


void medir_humedad(void) {
    sensor_temperatura(cont);
    sensor_presion(Presion_1, 1, cont);
    sensor_humedad(Humedad_1, 1, cont);
    cont++;
    sensor_temperatura(cont);
    sensor_presion(Presion_2, 2, cont);
    sensor_humedad(Humedad_2, 2, cont);
    cont = 0;

    // // Leer la sonda industrial FS400-SHT30 secuencialmente antes de transmitir
    /*printf("Leyendo sonda industrial SHT30...\n");
    esp_err_t ret = sht30_read_data(&sht30_temp1, &sht30_hum1);
    
    if (ret != ESP_OK) {
        // Si el sensor falla o se desconecta, asignamos valores de error seguros
        sht30_temp1 = -999.0f;
        sht30_hum1  = -999.0f;
        printf("ALERTA: No se pudo leer la sonda SHT30\n");
    }*/
    // --- SONDA 1 (Canal 0 del multiplexor) ---
    if (tca9548a_select_channel(0) == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(100)); // Pequeña pausa de estabilización al conmutar canal
        if (sht30_read_data(&sht30_temp1, &sht30_hum1) != ESP_OK) {
            sht30_temp1 = -999.0f;
            sht30_hum1  = -999.0f;
            printf("ALERTA: Fallo leyendo SHT30-1\n");
        }
    }else {
    sht30_temp1 = -999.0f;
    sht30_hum1  = -999.0f;
    printf("ALERTA: Fallo seleccionando Canal 0 en MUX\n");
    }

    // --- SONDA 2 (Canal 1 del multiplexor) ---
    if (tca9548a_select_channel(1) == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(100));
        if (sht30_read_data(&sht30_temp2, &sht30_hum2) != ESP_OK) {
            sht30_temp2 = -999.0f;
            sht30_hum2  = -999.0f;
            printf("ALERTA: Fallo leyendo SHT30-2\n");
        }
    }else {
    sht30_temp2 = -999.0f;
    sht30_hum2  = -999.0f;
    printf("ALERTA: Fallo seleccionando Canal 1 en MUX\n");
    }

    // --- SONDA 3 (Canal 2 del multiplexor) ---
    if (tca9548a_select_channel(2) == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(100));
        if (sht30_read_data(&sht30_temp3, &sht30_hum3) != ESP_OK) {
            sht30_temp3 = -999.0f;
            sht30_hum3  = -999.0f;
            printf("ALERTA: Fallo leyendo SHT30-3\n");
        }else{
            // Corrige el offset de +4,0 %HR a ~70 %HR, reduciéndolo hasta 0 a 100 %HR
            sht30_hum3 = 100.0f - (100.0f - sht30_hum3) * (30.0f / 26.0f);
            // Se limita a 0 para evitar valores negativos
            if (sht30_hum3 < 0.0f){
                sht30_hum3 = 0.0f;
            }
        }
    }else {
    sht30_temp3 = -999.0f;
    sht30_hum3  = -999.0f;
    printf("ALERTA: Fallo seleccionando Canal 2 en MUX\n");
    }

    // --- SONDA 4 (Canal 3 del multiplexor) ---
    if (tca9548a_select_channel(3) == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(100));
        if (sht30_read_data(&sht30_temp4, &sht30_hum4) != ESP_OK) {
            sht30_temp4 = -999.0f;
            sht30_hum4  = -999.0f;
            printf("ALERTA: Fallo leyendo SHT30-4\n");
        }else{
            // Corrige el offset de -4,3 %HR a ~70 %HR, reduciéndolo hasta 0 a 100 %HR
	        sht30_hum4 = 100.0f - (100.0f - sht30_hum4) * (30.0f / 34.3f);
	        // Límite de seguridad: la humedad no puede superar el 100 %HR
            if (sht30_hum4 > 100.0f){
                sht30_hum4 = 100.0f;
            }
        }
    }else {
    sht30_temp4 = -999.0f;
    sht30_hum4  = -999.0f;
    printf("ALERTA: Fallo seleccionando Canal 3 en MUX\n");
    }

    // --- SONDA 5 (Canal 4 del multiplexor) ---
    if (tca9548a_select_channel(4) == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(100));
        if (sht30_read_data(&sht30_temp5, &sht30_hum5) != ESP_OK) {
            sht30_temp5 = -999.0f;
            sht30_hum5  = -999.0f;
            printf("ALERTA: Fallo leyendo SHT30-5\n");
        }
    }else {
    sht30_temp5 = -999.0f;
    sht30_hum5  = -999.0f;
    printf("ALERTA: Fallo seleccionando Canal 4 en MUX\n");
    }
}

void pwm(void)
{
    // Prepare and then apply the LEDC PWM timer configuration
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_MODE,
        .duty_resolution  = LEDC_DUTY_RES,
        .timer_num        = LEDC_TIMER,
        .freq_hz          = LEDC_FREQUENCY,  // Set output frequency at 4 kHz
        .clk_cfg          = LEDC_AUTO_CLK
    };
    ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));

    // Prepare and then apply the LEDC PWM channel configuration
    ledc_channel_config_t ledc_channel = {
        .speed_mode     = LEDC_MODE,
        .channel        = LEDC_CHANNEL,
        .timer_sel      = LEDC_TIMER,
        .intr_type      = LEDC_INTR_DISABLE,
        .gpio_num       = LEDC_OUTPUT_IO,
        .duty           = 0, // Set duty to 0%
        .hpoint         = 0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));
}

/*void despertar(){
    struct timeval now;
    gettimeofday(&now, NULL);                                                                                                   // Hora actual al desperta
    int sleep_time_ms = (now.tv_sec - sleep_enter_time.tv_sec) * 1000 + (now.tv_usec - sleep_enter_time.tv_usec) / 1000;        // Tiempo que ha estado dormido (ms)


    const int wakeup_time_sec = 10;                                                                                             // Tiempo entre lecturas (s)
    printf("Enabling timer wakeup, %ds\n", wakeup_time_sec);
    esp_sleep_enable_timer_wakeup(wakeup_time_sec * 1000000);                                                                   // Programa el despertar en 10 s (en µs)
}
void dormir(void){
    
    printf("Entering deep sleep\n");
    gettimeofday(&sleep_enter_time, NULL);                                                                                      // Guarda la hora de entrada en reposo
    esp_deep_sleep_start();                                                                                                     // Entra en deep sleep hasta que salte el temporizador

}*/

void app_main(void) {

    // Configuramos los puertos GPIO y el ADC de los dispositivos.
    //despertar();
    pwm();
    gpio_set_direction(TEMP_SENSOR_PIN, GPIO_MODE_INPUT);
    esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_0, ADC_WIDTH_BIT_DEFAULT, 0, &adc1_chars);
    ESP_ERROR_CHECK(adc1_config_width(ADC_WIDTH_BIT_DEFAULT));
    ESP_ERROR_CHECK(adc1_config_channel_atten(Humedad_1, ADC_ATTEN_DB_0));
    ESP_ERROR_CHECK(adc1_config_channel_atten(Humedad_2, ADC_ATTEN_DB_0));
    ESP_ERROR_CHECK(adc1_config_channel_atten(Presion_1, ADC_ATTEN_DB_0));
    ESP_ERROR_CHECK(adc1_config_channel_atten(Presion_2, ADC_ATTEN_DB_0));
    
    // 1. Inicializa el bus I2C
    ESP_ERROR_CHECK(i2c_master_init());
    ESP_LOGI("MAIN", "I2C v4.4.1 iniciado correctamente.");
    
    // 2. CORRECCIÓN: Añade aquí la creación de la tarea del SHT30
    //xTaskCreate(sht30_read_task, "sht30_read_task", 3072, NULL, 5, NULL);
    //esp_err_t sht30_read_data(float *temperature, float *humidity);

    ds18b20_init(TEMP_SENSOR_PIN);  // Iniciamos la sonda de temperatura.
    
    iniciar_mqtt();  // Iniciamos la conexión MQTT.
    vTaskDelay(pdMS_TO_TICKS(3000)); // Espera 3s para que el móvil y ThingsBoard conecten siempre

    mqtt_mandar_credenciales_telegram();  // Mandamos las credenciales de Telegram a ThingsBoard como atributos del servidor.
    while(1){
    printf("\nTRANSMITIR_____________________________________________________________________\n");
    medir_humedad();
    //mqtt_mandar_datos(tempValor1, tempValor2, humValor1, humValor2, preValor1, preValor2, watValor1, watValor2, sht30_temp1, sht30_hum1, sht30_temp2, sht30_hum2, sht30_temp3, sht30_hum3, sht30_temp4, sht30_hum4, sht30_temp5, sht30_hum5);
    mqtt_mandar_datos(sht30_temp1, sht30_hum1, sht30_temp2, sht30_hum2, sht30_temp3, sht30_hum3, sht30_temp4, sht30_hum4, sht30_temp5, sht30_hum5);
    vTaskDelay(1000);
    //iniciar_http();  // Iniciamos la conexión HTTP.
    vTaskDelay(1000);
    }
    //detener_mqtt();
    //dormir();
}
