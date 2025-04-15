#include "driver/adc.h"
#include "esp_adc_cal.h"
#include "BTT.h"

#define AUDIO_BUFFER_SIZE 1024
#define ADC_CHANNEL_1 ADC1_CHANNEL_0 // ADC1 Channel 0 (GPIO36)
#define ADC_CHANNEL_2 ADC1_CHANNEL_3 // ADC1 Channel 3 (GPIO39)

void process_audio_task_1(void *param) {
    // Beat-Tracking initialisieren für Quelle 1
    BTT* btt1 = btt_new(BTT_SUGGESTED_SPECTRAL_FLUX_STFT_LEN,
                        BTT_SUGGESTED_SPECTRAL_FLUX_STFT_OVERLAP,
                        BTT_SUGGESTED_OSS_FILTER_ORDER,
                        BTT_SUGGESTED_OSS_LENGTH,
                        BTT_SUGGESTED_ONSET_THRESHOLD_N,
                        BTT_SUGGESTED_CBSS_LENGTH,
                        44100, // Abtastrate
                        BTT_DEFAULT_ANALYSIS_LATENCY_ONSET_ADJUSTMENT,
                        BTT_DEFAULT_ANALYSIS_LATENCY_BEAT_ADJUSTMENT);

    btt_set_gaussian_tempo_histogram_decay(btt1, 1);
    btt_set_tracking_mode(btt1, BTT_ONSET_AND_TEMPO_TRACKING);

    float buffer1[AUDIO_BUFFER_SIZE];
    float mult = 1.0f / 4096.0f; // Normierung für 12-Bit-ADC-Werte

    while (1) {
        // Audio-Daten von ADC-Kanal 1 lesen
        for (int i = 0; i < AUDIO_BUFFER_SIZE; i++) {
            int adc_reading = adc1_get_raw(ADC_CHANNEL_1); // Rohwert vom ADC
            buffer1[i] = adc_reading * mult; // Normierter Wert
        }

        // Audio-Daten verarbeiten
        btt_process(btt1, buffer1, AUDIO_BUFFER_SIZE);

        // Tempo auslesen
        float bpm1 = btt_get_tempo_bpm(btt1);
        if (bpm1 > 0) {
            printf("Tempo von Quelle 1: %.1f BPM\n", bpm1);
        }

        vTaskDelay(pdMS_TO_TICKS(100)); // Kurze Pause, um die CPU zu entlasten
    }

    btt_destroy(btt1);
    vTaskDelete(NULL);
}

void process_audio_task_2(void *param) {
    // Beat-Tracking initialisieren für Quelle 2
    BTT* btt2 = btt_new(BTT_SUGGESTED_SPECTRAL_FLUX_STFT_LEN,
                        BTT_SUGGESTED_SPECTRAL_FLUX_STFT_OVERLAP,
                        BTT_SUGGESTED_OSS_FILTER_ORDER,
                        BTT_SUGGESTED_OSS_LENGTH,
                        BTT_SUGGESTED_ONSET_THRESHOLD_N,
                        BTT_SUGGESTED_CBSS_LENGTH,
                        44100, // Abtastrate
                        BTT_DEFAULT_ANALYSIS_LATENCY_ONSET_ADJUSTMENT,
                        BTT_DEFAULT_ANALYSIS_LATENCY_BEAT_ADJUSTMENT);

    btt_set_gaussian_tempo_histogram_decay(btt2, 1);
    btt_set_tracking_mode(btt2, BTT_ONSET_AND_TEMPO_TRACKING);

    float buffer2[AUDIO_BUFFER_SIZE];
    float mult = 1.0f / 4096.0f; // Normierung für 12-Bit-ADC-Werte

    while (1) {
        // Audio-Daten von ADC-Kanal 2 lesen
        for (int i = 0; i < AUDIO_BUFFER_SIZE; i++) {
            int adc_reading = adc1_get_raw(ADC_CHANNEL_2); // Rohwert vom ADC
            buffer2[i] = adc_reading * mult; // Normierter Wert
        }

        // Audio-Daten verarbeiten
        btt_process(btt2, buffer2, AUDIO_BUFFER_SIZE);

        // Tempo auslesen
        float bpm2 = btt_get_tempo_bpm(btt2);
        if (bpm2 > 0) {
            printf("Tempo von Quelle 2: %.1f BPM\n", bpm2);
        }

        vTaskDelay(pdMS_TO_TICKS(100)); // Kurze Pause, um die CPU zu entlasten
    }

    btt_destroy(btt2);
    vTaskDelete(NULL);
}

void app_main() {
    // ADC-Konfiguration
    adc1_config_width(ADC_WIDTH_BIT_12); // 12-Bit-Auflösung
    adc1_config_channel_atten(ADC_CHANNEL_1, ADC_ATTEN_DB_11); // Maximaler Spannungsbereich
    adc1_config_channel_atten(ADC_CHANNEL_2, ADC_ATTEN_DB_11); // Maximaler Spannungsbereich

    // Task für Quelle 1 auf Core 0 starten
    xTaskCreatePinnedToCore(process_audio_task_1, "AudioTask1", 4096, NULL, 1, NULL, 0);

    // Task für Quelle 2 auf Core 1 starten
    xTaskCreatePinnedToCore(process_audio_task_2, "AudioTask2", 4096, NULL, 1, NULL, 1);
}