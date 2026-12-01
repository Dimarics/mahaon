add_library(TinyGPS++ STATIC
    TinyGPS++.cpp
)

target_include_directories(TinyGPS++ PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
