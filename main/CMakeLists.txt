idf_component_register(SRCS "main.c" "wifi_scanner.c" "wifi_screen.c" "network_panel.c" "settings_dialog.c" "settings_store.c" "signal_bar.c" "spectrum_view.c"
                       PRIV_REQUIRES crowpanel_p4 esp_psram esp_wifi esp_event esp_netif nvs_flash)
