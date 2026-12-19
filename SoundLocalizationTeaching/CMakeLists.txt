cmake_minimum_required(VERSION 3.16)
project(SoundLocalizationTeaching LANGUAGES CXX)

include(qt.cmake)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS
        Core
        Gui
        Widgets
        Multimedia
)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

set(PROJECT_SOURCES
    main.cpp
    SoundLocalizationTeaching.h
    SoundLocalizationTeaching.cpp
    SoundLocalizationTeaching.qrc
    vectorscope.h vectorscope.cpp vectorscope.ui
)

qt_add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

set_target_properties(${PROJECT_NAME}
    PROPERTIES
        WIN32_EXECUTABLE TRUE
        MACOSX_BUNDLE TRUE
)

find_package(FFTW3 CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE FFTW3::fftw3)

target_link_libraries(${PROJECT_NAME}
    PUBLIC
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::Multimedia
)

if (MSVC)
    # warning level 4 and some
    add_compile_options(/W4 /sdl /EHsc /arch:AVX)
else()
    # lots of warnings
    add_compile_options(-Wall -Wextra -pedantic 
       #-Werror
       )
endif()

if(WIN32 OR APPLE)
install(TARGETS ${PROJECT_NAME}
	RUNTIME
	BUNDLE DESTINATION .)
	qt_generate_deploy_app_script(
    TARGET ${PROJECT_NAME}
    OUTPUT_SCRIPT deploy_script
	NO_COMPILER_RUNTIME
	)
install(SCRIPT ${deploy_script})
    if(WIN32)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/fftw3.dll TYPE BIN)
    endif()
else()
	install(TARGETS ${PROJECT_NAME}
		BUNDLE DESTINATION .
		RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
	)
endif()