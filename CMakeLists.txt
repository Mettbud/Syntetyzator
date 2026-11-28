cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico2_w CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(pico_chord_synth C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(pico_chord_synth
    src/main.cpp
    src/hw/audio_i2s.cpp
    src/hw/controls.cpp
    src/hw/ssd1306.cpp
    src/hw/usb_midi.cpp
    src/hw/usb_descriptors.c
    src/core/synth.cpp
    src/core/params.cpp
    src/core/presets.cpp
    src/core/chords.cpp
    src/core/ui.cpp
    src/core/canvas.cpp
)

pico_generate_pio_header(pico_chord_synth ${CMAKE_CURRENT_LIST_DIR}/src/hw/audio_i2s.pio)

target_include_directories(pico_chord_synth PRIVATE src src/core src/hw)
target_compile_definitions(pico_chord_synth PRIVATE SYNTH_ON_PICO=1)
target_compile_options(pico_chord_synth PRIVATE -Wall -Wno-unused-parameter)
# Silnik audio: maksymalna optymalizacja i pilnowanie, by nie użyć przypadkiem double.
set_source_files_properties(src/core/synth.cpp PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-Wdouble-promotion")

target_link_libraries(pico_chord_synth
    pico_stdlib
    pico_multicore
    pico_unique_id
    hardware_pio
    hardware_dma
    hardware_i2c
    hardware_adc
    hardware_clocks
    tinyusb_device
)

pico_enable_stdio_usb(pico_chord_synth 0)   # USB zajęte przez MIDI
pico_enable_stdio_uart(pico_chord_synth 1)

pico_add_extra_outputs(pico_chord_synth)
