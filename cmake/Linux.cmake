find_package(X11 REQUIRED)

if(NOT X11_FOUND)
    message(FATAL_ERROR "X11 libraries were not found. Install the X11 development package for your distribution.")
endif()

set(PLATFORM_LIBRARIES
    X11::X11
)

# For when we have Audio.h finished
# find_package(ALSA REQUIRED)
# list(APPEND PLATFORM_LIBRARIES ${ALSA_LIBRARIES})
# target_include_directories(${PROJECT_NAME} PRIVATE ${ALSA_INCLUDE_DIRS})