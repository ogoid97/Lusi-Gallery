if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/gallery.bin")
    message(FATAL_ERROR "Run python3 pack.py --demo or --private first")
endif()
idf_component_register(SRCS "main.c" INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_lcd esp_timer
    EMBED_FILES "gallery.bin")
