cmake_minimum_required(VERSION 3.16...3.27)
project(Spectrometer)

# Geant4 со всеми UI (Qt) и драйверами визуализации
option(WITH_GEANT4_UIVIS "Build with Geant4 UI and Vis drivers" ON)
if(WITH_GEANT4_UIVIS)
  find_package(Geant4 REQUIRED ui_all vis_all)
else()
  find_package(Geant4 REQUIRED)
endif()

include(${Geant4_USE_FILE})
include_directories(${PROJECT_SOURCE_DIR}/include)

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

add_executable(spectrometer spectrometer.cc ${sources} ${headers})
target_link_libraries(spectrometer ${Geant4_LIBRARIES})

# Копируем макросы и ROOT-скрипт анализа в каталог сборки
file(GLOB macros RELATIVE ${PROJECT_SOURCE_DIR}
     ${PROJECT_SOURCE_DIR}/macros/*.mac
     ${PROJECT_SOURCE_DIR}/macros/*.C)
foreach(_m ${macros})
  get_filename_component(_name ${_m} NAME)
  configure_file(${PROJECT_SOURCE_DIR}/${_m} ${PROJECT_BINARY_DIR}/${_name} COPYONLY)
endforeach()
