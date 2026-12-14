add_library(device STATIC
    src/device.c
)

target_include_directories(device PUBLIC
    include
)

# тип платы библиотека получает из переменной проекта
target_compile_definitions(device PRIVATE
    DEVICE_BOARD="${PICO_BOARD}"
)

target_link_libraries(device PRIVATE
    pico_stdlib
    pico_unique_id
)
