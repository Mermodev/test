#pragma once

#if defined(__linux__)
    #include "platform/linux/Input.h"
#elif defined(_WIN32)
    #include "platform/windows/Input.h"
#elif defined(__APPLE__)
    #include "platform/macos/Input.h"
#else
    #error "Input.h has no input backend for this platform."
#endif