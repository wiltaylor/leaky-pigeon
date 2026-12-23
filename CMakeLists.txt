cmake_minimum_required(VERSION 3.21)
project(LeakyPigeon LANGUAGES C ASM VERSION 1.0)
psn00bsdk_add_executable(pigeon GPREL src/main.c src/gpu.c src/game.c src/ui.c src/scene.c src/sound.c)
target_include_directories(pigeon PRIVATE "${PROJECT_SOURCE_DIR}/build/art")
target_compile_options(pigeon PRIVATE -Wall -Wextra -fno-strict-aliasing)
foreach(asset sounds title ui skies streets cast)
  psn00bsdk_target_incbin(pigeon PRIVATE ${asset}_data
    "${PROJECT_SOURCE_DIR}/build/art/${asset}.bin")
endforeach()
psn00bsdk_add_cd_image(disc LeakyPigeon disc/iso.xml
  DEPENDS pigeon "${PROJECT_SOURCE_DIR}/disc/system.cnf" "${PROJECT_SOURCE_DIR}/disc/readme.txt"
          "${PROJECT_SOURCE_DIR}/disc/iso.xml")
