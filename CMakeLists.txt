cmake_minimum_required(VERSION 3.21)
project(LeakyPigeon LANGUAGES C ASM VERSION 2.0.0)
psn00bsdk_add_executable(pigeon GPREL src/main.c src/gpu.c src/game.c src/ui.c src/scene.c src/sound.c
  src/models.c src/city.c src/traffic.c src/cues.c)
target_include_directories(pigeon PRIVATE "${PROJECT_SOURCE_DIR}/build/art")
target_compile_options(pigeon PRIVATE -Wall -Wextra -fno-strict-aliasing)
foreach(asset sounds title ui skies streets cast)
  psn00bsdk_target_incbin(pigeon PRIVATE ${asset}_data
    "${PROJECT_SOURCE_DIR}/build/art/${asset}.bin")
endforeach()

# mkpsxiso records file dates. Stage copies with stable timestamps without
# touching the actual sources, and use a normal stamp for incremental builds.
set(HOST_PYTHON python3 CACHE STRING "Host Python 3 interpreter")
add_custom_command(OUTPUT track.stamp
  COMMAND "${HOST_PYTHON}" "${PROJECT_SOURCE_DIR}/tools/stage.py"
  COMMAND "${CMAKE_COMMAND}" -E touch track.stamp
  BYPRODUCTS track/PIGEON.EXE track/SYSTEM.CNF track/README.TXT
  DEPENDS pigeon "${PROJECT_SOURCE_DIR}/disc/system.cnf" "${PROJECT_SOURCE_DIR}/disc/readme.txt"
          "${PROJECT_SOURCE_DIR}/tools/stage.py"
  VERBATIM)
psn00bsdk_add_cd_image(disc LeakyPigeon disc/iso.xml
  DEPENDS track.stamp "${PROJECT_SOURCE_DIR}/disc/iso.xml")
