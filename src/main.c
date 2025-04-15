#include "driver/adc.h"
#include "esp_adc_cal.h"
#include "BTT.h"

#define AUDIO_BUFFER_SIZE 1024
#define ADC_CHANNEL_1 ADC1_CHANNEL_0 // ADC1 Channel 0 (GPIO36)
#define ADC_CHANNEL_2 ADC1_CHANNEL_3 // ADC1 Channel 3 (GPIO39)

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

    while (1) {
        for (int i = 0; i < AUDIO_BUFFER_SIZE; i++) {
            int adc_reading = adc1_get_raw(ADC_CHANNEL_1);
            buffer1[i] = adc_reading * mult;
        }

        btt_process(btt1, buffer1, AUDIO_BUFFER_SIZE);
        bpm1 = btt_get_tempo_bpm(btt1);

        // BPM-Wert in globaler Variable speichern
        *((float *)param) = bpm1;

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

    while (1) {
        for (int i = 0; i < AUDIO_BUFFER_SIZE; i++) {
            int adc_reading = adc1_get_raw(ADC_CHANNEL_2);
            buffer2[i] = adc_reading * mult;
        }

        btt_process(btt2, buffer2, AUDIO_BUFFER_SIZE);
        bpm2 = btt_get_tempo_bpm(btt2);

        // BPM-Wert in globaler Variable speichern
        *((float *)param) = bpm2;

        vTaskDelay(pdMS_TO_TICKS(100));
    }

    btt_destroy(btt2);
    vTaskDelete(NULL);
}

void app_main() {
    // ADC-Konfiguration
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC_CHANNEL_1, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(ADC_CHANNEL_2, ADC_ATTEN_DB_11);

    // Globale Variablen für BPM-Werte
    static float bpm1 = 0;
    static float bpm2 = 0;

    // Tasks starten
    xTaskCreatePinnedToCore(process_audio_task_1, "AudioTask1", 4096, &bpm1, 1, NULL, 0);
    xTaskCreatePinnedToCore(process_audio_task_2, "AudioTask2", 4096, &bpm2, 1, NULL, 1);

    while (1) {
        if (bpm1 > 0 && bpm2 > 0) {
            // Beide Quellen aktiv: Differenz berechnen
            float diff = bpm1 - bpm2;
            float faster_bpm = (bpm1 > bpm2) ? bpm1 : bpm2;
            printf("BPM1: %.1f, BPM2: %.1f, Differenz: %.1f BPM\n", bpm1, bpm2, diff);

            // Wartezeit entsprechend der schnelleren BPM
            vTaskDelay(pdMS_TO_TICKS((int)(60000 / faster_bpm)));
        } else if (bpm1 > 0) {
            // Nur Quelle 1 aktiv
            printf("BPM von Quelle 1: %.1f BPM\n", bpm1);

            // Wartezeit entsprechend BPM1
            vTaskDelay(pdMS_TO_TICKS((int)(60000 / bpm1)));
        } else if (bpm2 > 0) {
            // Nur Quelle 2 aktiv
            printf("BPM von Quelle 2: %.1f BPM\n", bpm2);

            // Wartezeit entsprechend BPM2
            vTaskDelay(pdMS_TO_TICKS((int)(60000 / bpm2)));
        } else {
            // Keine Quelle aktiv
            printf("Kein Signal erkannt.\n");

            // Standardverzögerung
            vTaskDelay(pdMS_TO_TICKS(500));
        }
    }
}