# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/home/chandu/esp/esp-idf/components/bootloader/subproject"
  "/home/chandu/Documents/Projects/Electronic/ble_jam/ble_jam1/build/bootloader"
  "/home/chandu/Documents/Projects/Electronic/ble_jam/ble_jam1/build/bootloader-prefix"
  "/home/chandu/Documents/Projects/Electronic/ble_jam/ble_jam1/build/bootloader-prefix/tmp"
  "/home/chandu/Documents/Projects/Electronic/ble_jam/ble_jam1/build/bootloader-prefix/src/bootloader-stamp"
  "/home/chandu/Documents/Projects/Electronic/ble_jam/ble_jam1/build/bootloader-prefix/src"
  "/home/chandu/Documents/Projects/Electronic/ble_jam/ble_jam1/build/bootloader-prefix/src/bootloader-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/chandu/Documents/Projects/Electronic/ble_jam/ble_jam1/build/bootloader-prefix/src/bootloader-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/chandu/Documents/Projects/Electronic/ble_jam/ble_jam1/build/bootloader-prefix/src/bootloader-stamp${cfgdir}") # cfgdir has leading slash
endif()
