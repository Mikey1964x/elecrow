idf_component_register(SRCS "crowpanel_p4.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_gpio esp_driver_i2c esp_lcd
                       PRIV_REQUIRES esp_driver_ledc esp_hw_support)
