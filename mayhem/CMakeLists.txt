# Fuzz harness build, configured by mayhem/build.sh against an already built OTB tree (OTB_BUILD_DIR).
# OTB's build tree exports no usable package config for its modules, so the include dirs and
# the static module libraries are collected by hand.
cmake_minimum_required(VERSION 3.16)
project(OtbFuzz C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ITK REQUIRED)
include(${ITK_USE_FILE})

file(GLOB OTB_INC_DIRS
  ${OTB_SRC_DIR}/Modules/*/*/include
  ${OTB_SRC_DIR}/Modules/*/*/*/include
  ${OTB_SRC_DIR}/Modules/ThirdParty/*/include)
include_directories(${OTB_INC_DIRS}
  ${OTB_SRC_DIR}/Modules/ThirdParty/Boost/src
  ${OTB_BUILD_DIR}/Modules/Core/Common
  ${OTB_BUILD_DIR}/Modules/ThirdParty/TinyXML/src
  /usr/include/gdal /usr/include/geotiff)

file(GLOB OTB_LIBS ${OTB_BUILD_DIR}/lib/libOTB*.a)
set(OTB_LINK -Wl,--start-group ${OTB_LIBS} -Wl,--end-group
  ${ITK_LIBRARIES} -lgdal -ltinyxml -lgeotiff
  -lboost_filesystem -lboost_date_time -lboost_serialization -lboost_system -lboost_atomic
  -lfftw3 -lfftw3f -lfftw3_threads -lfftw3f_threads -lgsl -lgslcblas -lm -ldl)

set(STANDALONE_MAIN_SRC "$ENV{STANDALONE_FUZZ_MAIN}")
if(HARNESSES)
add_library(standalone_main OBJECT ${STANDALONE_MAIN_SRC})
set_source_files_properties(${STANDALONE_MAIN_SRC} PROPERTIES LANGUAGE C)
add_library(lsan_off OBJECT lsan_off.cc)
endif()

foreach(h IN LISTS HARNESSES)
  add_executable(${h} ${h}.cc $<TARGET_OBJECTS:lsan_off>)
  target_link_libraries(${h} ${OTB_LINK} -fsanitize=fuzzer)
  add_executable(${h}-standalone ${h}.cc $<TARGET_OBJECTS:lsan_off> $<TARGET_OBJECTS:standalone_main>)
  target_link_libraries(${h}-standalone ${OTB_LINK})
  set_target_properties(${h} ${h}-standalone PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUT_DIR})
  target_compile_options(${h} PRIVATE -fsanitize=fuzzer-no-link)
endforeach()

if(ENABLE_ORACLE)
  add_executable(otb_oracle otb_oracle.cc)
  target_link_libraries(otb_oracle ${OTB_LINK})
  set_target_properties(otb_oracle PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUT_DIR})
endif()
