#include "driver/adc.h"
#include "esp_adc_cal.h"
#include "BTT.h"

#define AUDIO_BUFFER_SIZE 1024
#define ADC_CHANNEL ADC1_CHANNEL_0 // ADC1 Channel 0 (GPIO36)

void app_main() {
    // ADC-Konfiguration
    adc1_config_width(ADC_WIDTH_BIT_12); // 12-Bit-Auflösung
    adc1_config_channel_atten(ADC_CHANNEL, ADC_ATTEN_DB_11); // Maximaler Spannungsbereich

    // Beat-Tracking initialisieren
    BTT* btt = btt_new(BTT_SUGGESTED_SPECTRAL_FLUX_STFT_LEN,
                       BTT_SUGGESTED_SPECTRAL_FLUX_STFT_OVERLAP,
                       BTT_SUGGESTED_OSS_FILTER_ORDER,
                       BTT_SUGGESTED_OSS_LENGTH,
                       BTT_SUGGESTED_ONSET_THRESHOLD_N,
                       BTT_SUGGESTED_CBSS_LENGTH,
                       44100, // Abtastrate
                       BTT_DEFAULT_ANALYSIS_LATENCY_ONSET_ADJUSTMENT,
                       BTT_DEFAULT_ANALYSIS_LATENCY_BEAT_ADJUSTMENT);

    btt_set_gaussian_tempo_histogram_decay(btt, 1);
    btt_set_tracking_mode(btt, BTT_ONSET_AND_TEMPO_TRACKING);

    float buffer[AUDIO_BUFFER_SIZE];
    float mult = 1.0f / 4096.0f; // Normierung für 12-Bit-ADC-Werte

    while (1) {
        // Audio-Daten vom ADC lesen
        for (int i = 0; i < AUDIO_BUFFER_SIZE; i++) {
            int adc_reading = adc1_get_raw(ADC_CHANNEL); // Rohwert vom ADC
            buffer[i] = adc_reading * mult; // Normierter Wert
        }

        // Audio-Daten verarbeiten
        btt_process(btt, buffer, AUDIO_BUFFER_SIZE);

        // Tempo auslesen
        float bpm = btt_get_tempo_bpm(btt);
        if (bpm > 0) {
            printf("Aktuelles Tempo: %.1f BPM\n", bpm);
        }

        vTaskDelay(pdMS_TO_TICKS(100)); // Kurze Pause, um die CPU zu entlasten
    }

    btt_destroy(btt);
}