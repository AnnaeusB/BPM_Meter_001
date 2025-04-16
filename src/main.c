#include "radio_control.h" // Header-Datei einbinden
#include "driver/adc.h"
#include "esp_adc_cal.h"
#include "BTT.h"
#include "driver/gpio.h"

#define AUDIO_BUFFER_SIZE 1024
#define ADC_CHANNEL_1 ADC1_CHANNEL_0 // ADC1 Channel 0 (GPIO36)
#define ADC_CHANNEL_2 ADC1_CHANNEL_3 // ADC1 Channel 3 (GPIO39)

// GPIO-Pins für LEDs
#define LED1_GPIO 18 // LED für bpm1
#define LED2_GPIO 19 // LED für bpm2

void disableRadioModules(){
    Serial.println("WiFi und Bluetooth sind deaktiviert.");
}

void process_audio_task_1(void *param) {
    BTT* btt1 = btt_new(BTT_SUGGESTED_SPECTRAL_FLUX_STFT_LEN,
                        BTT_SUGGESTED_SPECTRAL_FLUX_STFT_OVERLAP,
                        BTT_SUGGESTED_OSS_FILTER_ORDER,
                        BTT_SUGGESTED_OSS_LENGTH,
                        BTT_SUGGESTED_ONSET_THRESHOLD_N,
                        BTT_SUGGESTED_CBSS_LENGTH,
                        44100,
                        BTT_DEFAULT_ANALYSIS_LATENCY_ONSET_ADJUSTMENT,
                        BTT_DEFAULT_ANALYSIS_LATENCY_BEAT_ADJUSTMENT);

    btt_set_gaussian_tempo_histogram_decay(btt1, 1);
    btt_set_tracking_mode(btt1, BTT_ONSET_AND_TEMPO_TRACKING);

    float buffer1[AUDIO_BUFFER_SIZE];
    float mult = 1.0f / 4096.0f; // Normierung für 12-Bit-ADC-Werte
    float bpm1 = 0;
    float confidence1 = 0;

    while (1) {
        for (int i = 0; i < AUDIO_BUFFER_SIZE; i++) {
            int adc_reading = adc1_get_raw(ADC_CHANNEL_1);
            buffer1[i] = adc_reading * mult;
        }

        btt_process(btt1, buffer1, AUDIO_BUFFER_SIZE);
        bpm1 = btt_get_tempo_bpm(btt1);
        confidence1 = btt_get_tempo_confidence(btt1);

        // BPM-Wert in globaler Variable speichern
        if (confidence1 > 0.5) {
            *((float *)param) = bpm1;
            gpio_set_level(LED1_GPIO, 1); // LED1 einschalten
        } else {
            *((float *)param) = 0;
            gpio_set_level(LED1_GPIO, 0); // LED1 ausschalten
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }

    btt_destroy(btt1);
    vTaskDelete(NULL);
}

void process_audio_task_2(void *param) {
    BTT* btt2 = btt_new(BTT_SUGGESTED_SPECTRAL_FLUX_STFT_LEN,
                        BTT_SUGGESTED_SPECTRAL_FLUX_STFT_OVERLAP,
                        BTT_SUGGESTED_OSS_FILTER_ORDER,
                        BTT_SUGGESTED_OSS_LENGTH,
                        BTT_SUGGESTED_ONSET_THRESHOLD_N,
                        BTT_SUGGESTED_CBSS_LENGTH,
                        44100,
                        BTT_DEFAULT_ANALYSIS_LATENCY_ONSET_ADJUSTMENT,
                        BTT_DEFAULT_ANALYSIS_LATENCY_BEAT_ADJUSTMENT);

    btt_set_gaussian_tempo_histogram_decay(btt2, 1);
    btt_set_tracking_mode(btt2, BTT_ONSET_AND_TEMPO_TRACKING);

    float buffer2[AUDIO_BUFFER_SIZE];
    float mult = 1.0f / 4096.0f; // Normierung für 12-Bit-ADC-Werte
    float bpm2 = 0;
    float confidence2 = 0;

    while (1) {
        for (int i = 0; i < AUDIO_BUFFER_SIZE; i++) {
            int adc_reading = adc1_get_raw(ADC_CHANNEL_2);
            buffer2[i] = adc_reading * mult;
        }

        btt_process(btt2, buffer2, AUDIO_BUFFER_SIZE);
        bpm2 = btt_get_tempo_bpm(btt2);
        confidence2 = btt_get_tempo_confidence(btt2);

        // BPM-Wert in globaler Variable speichern
        if (confidence2 > 0.5) {
            *((float *)param) = bpm2;
            gpio_set_level(LED2_GPIO, 1); // LED2 einschalten
        } else {
            *((float *)param) = 0;
            gpio_set_level(LED2_GPIO, 0); // LED2 ausschalten
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }

    btt_destroy(btt2);
    vTaskDelete(NULL);
}

void app_main() {
    // WiFi und Bluetooth deaktivieren
    disableRadioModules();

    // ADC-Konfiguration
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC_CHANNEL_1, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(ADC_CHANNEL_2, ADC_ATTEN_DB_11);

    // GPIO-Konfiguration für LEDs
    gpio_pad_select_gpio(LED1_GPIO);
    gpio_set_direction(LED1_GPIO, GPIO_MODE_OUTPUT);
    gpio_pad_select_gpio(LED2_GPIO);
    gpio_set_direction(LED2_GPIO, GPIO_MODE_OUTPUT);

    // Globale Variablen für BPM-Werte
    static float bpm1 = 0;
    static float bpm2 = 0;

    // Tasks starten
    xTaskCreatePinnedToCore(process_audio_task_1, "AudioTask1", 4096, &bpm1, 1, NULL, 0);
    xTaskCreatePinnedToCore(process_audio_task_2, "AudioTask2", 4096, &bpm2, 1, NULL, 1);

    // Anzeige der BPM
    while (1) {
        if (bpm1 > 0 && bpm2 > 0) {
            // Beide Quellen aktiv: Differenz berechnen
            float diff = bpm1 - bpm2;
            float faster_bpm = (bpm1 > bpm2) ? bpm1 : bpm2;

            // Differenz auf Display anzeigen
            int display_value = (int)(diff * 10); // Umwandeln, um Nachkommastelle darzustellen
            display.showNumberDecEx(display_value, 0b01000000, true); // Dezimalpunkt aktivieren

            // Wartezeit entsprechend der schnelleren BPM
            vTaskDelay(pdMS_TO_TICKS((int)(60000 / faster_bpm)));
        } else if (bpm1 > 0) {
            // Nur Quelle 1 aktiv
            int display_value = (int)(bpm1 * 10); // Umwandeln, um Nachkommastelle darzustellen
            display.showNumberDecEx(display_value, 0b01000000, true); // Dezimalpunkt aktivieren

            // Wartezeit entsprechend BPM1
            vTaskDelay(pdMS_TO_TICKS((int)(60000 / bpm1)));
        } else if (bpm2 > 0) {
            // Nur Quelle 2 aktiv
            int display_value = (int)(bpm2 * 10); // Umwandeln, um Nachkommastelle darzustellen
            display.showNumberDecEx(display_value, 0b01000000, true); // Dezimalpunkt aktivieren

            // Wartezeit entsprechend BPM2
            vTaskDelay(pdMS_TO_TICKS((int)(60000 / bpm2)));
        } else {
            // Keine Quelle aktiv
            display.clear(); // Zeigt nichts an

            // Standardverzögerung
            vTaskDelay(pdMS_TO_TICKS(500));
        }
    }
}