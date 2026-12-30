# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/home/kieran/Public/espressif/esp-idf/components/bootloader/subproject"
  "/home/kieran/Documents/development/platforms/esp32/firmware.c/build/bootloader"
  "/home/kieran/Documents/development/platforms/esp32/firmware.c/build/bootloader-prefix"
  "/home/kieran/Documents/development/platforms/esp32/firmware.c/build/bootloader-prefix/tmp"
  "/home/kieran/Documents/development/platforms/esp32/firmware.c/build/bootloader-prefix/src/bootloader-stamp"
  "/home/kieran/Documents/development/platforms/esp32/firmware.c/build/bootloader-prefix/src"
  "/home/kieran/Documents/development/platforms/esp32/firmware.c/build/bootloader-prefix/src/bootloader-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/kieran/Documents/development/platforms/esp32/firmware.c/build/bootloader-prefix/src/bootloader-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/kieran/Documents/development/platforms/esp32/firmware.c/build/bootloader-prefix/src/bootloader-stamp${cfgdir}") # cfgdir has leading slash
endif()
