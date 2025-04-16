#include "radio_control.h"
#include "esp_wifi.h"
#include "esp_bt.h"
#include <stdio.h>

void disableRadioModules() {
    // WiFi deaktivieren
    esp_wifi_disconnect(); // Trenne alle Verbindungen
    esp_wifi_stop();       // Stoppe WiFi
    esp_wifi_deinit();     // Deinitialisiere den WiFi-Stack

    // Bluetooth deaktivieren
    btStop();                  // Stoppe den Bluetooth-Stack
    esp_bt_controller_disable(); // Deaktiviere den Bluetooth-Controller
    esp_bt_controller_deinit();  // Deinitialisiere den Bluetooth-Controller

    printf("WiFi und Bluetooth wurden deaktiviert.\n");
}