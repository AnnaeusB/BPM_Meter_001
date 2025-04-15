#include "BTT.h"

void app_main() {
    BeatTracker tracker;
    BeatTracker_Init(&tracker);

    // Beispiel: Audio-Daten verarbeiten
    float audio_data[1024]; // Füllen Sie dies mit Ihren Audio-Daten
    BeatTracker_ProcessAudioFrame(&tracker, audio_data, 1024);

    // Nur das Tempo auslesen
    float tempo = BeatTracker_GetTempo(&tracker);
    printf("Aktuelles Tempo: %.2f BPM\n", tempo);
}