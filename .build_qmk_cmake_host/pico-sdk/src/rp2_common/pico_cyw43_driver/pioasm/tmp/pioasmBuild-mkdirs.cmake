# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "D:/project/GitHub/Pico-PIO-USB_offical/pico-sdk/tools/pioasm")
  file(MAKE_DIRECTORY "D:/project/GitHub/Pico-PIO-USB_offical/pico-sdk/tools/pioasm")
endif()
file(MAKE_DIRECTORY
  "D:/project/GitHub/qmk_firmware2350github/.build_qmk_cmake_host/pioasm"
  "D:/project/GitHub/qmk_firmware2350github/.build_qmk_cmake_host/pioasm-install"
  "D:/project/GitHub/qmk_firmware2350github/.build_qmk_cmake_host/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/tmp"
  "D:/project/GitHub/qmk_firmware2350github/.build_qmk_cmake_host/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src/pioasmBuild-stamp"
  "D:/project/GitHub/qmk_firmware2350github/.build_qmk_cmake_host/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src"
  "D:/project/GitHub/qmk_firmware2350github/.build_qmk_cmake_host/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src/pioasmBuild-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "D:/project/GitHub/qmk_firmware2350github/.build_qmk_cmake_host/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src/pioasmBuild-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "D:/project/GitHub/qmk_firmware2350github/.build_qmk_cmake_host/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src/pioasmBuild-stamp${cfgdir}") # cfgdir has leading slash
endif()
