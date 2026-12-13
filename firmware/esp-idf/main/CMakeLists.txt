# Sources and embedded assets depend on the mode (Kconfig, C11).
set(srcs main.c dev_config.c epd_1in54e.c refresh.c)
if(CONFIG_KEYCHAIN_MODE_SYSTEM)
    list(APPEND srcs portal.c dns_server.c)
else()
    list(APPEND srcs display_test.c)
endif()

idf_component_register(SRCS ${srcs}
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_timer esp_app_format
                                     esp_event esp_netif esp_wifi nvs_flash esp_http_server lwip)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra)

# ---- Embedded assets (C14, US-2). Generated into the build folder on every build where the
# ---- source changed, by a script in this project's own folder. Nothing is copied by hand.
get_filename_component(KC_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(KC_EMBED "${CMAKE_CURRENT_LIST_DIR}/../tools/embed_assets.py")
idf_build_get_property(python PYTHON)

if(CONFIG_KEYCHAIN_MODE_SYSTEM)
    set(page_src "${KC_ROOT}/web/index.html")
    set(page_gz "${CMAKE_CURRENT_BINARY_DIR}/index.html.gz")
    add_custom_command(OUTPUT "${page_gz}"
                       COMMAND "${python}" "${KC_EMBED}" page "${page_src}" "${page_gz}"
                       DEPENDS "${page_src}" "${KC_EMBED}"
                       COMMENT "Embedding web/index.html (gzip)"
                       VERBATIM)
    add_custom_target(keychain_page DEPENDS "${page_gz}")
    target_add_binary_data(${COMPONENT_LIB} "${page_gz}" BINARY DEPENDS keychain_page)
else()
    set(factory_src "${KC_ROOT}/waveshare-1in54e/repo/example/ESP32/ImageData.cpp")
    set(face_src "${KC_ROOT}/out/face.bin")
    set(factory_bin "${CMAKE_CURRENT_BINARY_DIR}/factory.bin")
    set(face_bin "${CMAKE_CURRENT_BINARY_DIR}/face.bin")
    add_custom_command(OUTPUT "${factory_bin}"
                       COMMAND "${python}" "${KC_EMBED}" factory "${factory_src}" "${factory_bin}"
                       DEPENDS "${factory_src}" "${KC_EMBED}"
                       COMMENT "Embedding the Waveshare factory frame (G19)"
                       VERBATIM)
    add_custom_command(OUTPUT "${face_bin}"
                       COMMAND "${python}" "${KC_EMBED}" frame "${face_src}" "${face_bin}"
                       DEPENDS "${face_src}" "${KC_EMBED}"
                       COMMENT "Embedding out/face.bin"
                       VERBATIM)
    add_custom_target(keychain_frames DEPENDS "${factory_bin}" "${face_bin}")
    target_add_binary_data(${COMPONENT_LIB} "${factory_bin}" BINARY DEPENDS keychain_frames)
    target_add_binary_data(${COMPONENT_LIB} "${face_bin}" BINARY DEPENDS keychain_frames)
endif()
