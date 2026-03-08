cmake_minimum_required(VERSION 3.16)

project(SpectrogramItem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)

option(SELF_ALGO_DEF_SP "Enable SELF_ALGO_DEF_SP (matches qmake DEFINES behavior)" OFF)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Quick Qml SerialPort)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Quick Qml SerialPort)

set(SPECTROGRAMITEM_SOURCES
    main.cpp
    SpectrogramItem.cpp
    ColorMapFactory.cpp
    SpectrogramItem.h
    ColorMapFactory.h
    qml.qrc
)

set(SPECTROGRAMITEM_SAMPLE_FILES
    assets/16k.wav
)

set(SPECTROGRAMITEM_WINDOWS_RUNTIME_FILES
    runtime/windows/classifier-release.dll
    runtime/windows/libdnnvad-2.2.4_0-5035-winx64_openblas-200619-102748.dll
    runtime/windows/libfftw3f-3.dll
    runtime/windows/libgsl-23.dll
    runtime/windows/libgslcblas-0.dll
    runtime/windows/libiomp5md.dll
    runtime/windows/openblas.dll
    runtime/windows/p563_dll.dll
    runtime/windows/pesq_dll.dll
    runtime/windows/qualitycheck-release.dll
    runtime/windows/scd-release.dll
    runtime/windows/SpeechProcess.dll
    runtime/windows/susie-lvcsr-release.dll
    runtime/windows/vad_mfcc_8k_offline_4x64_202002131449.mdl
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_add_executable(SpectrogramItem
        ${SPECTROGRAMITEM_SOURCES}
    )
else()
    add_executable(SpectrogramItem
        ${SPECTROGRAMITEM_SOURCES}
    )
endif()

target_include_directories(SpectrogramItem PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/SpeechProcess
    ${CMAKE_CURRENT_SOURCE_DIR}/SpeechProcess/include
)

target_link_libraries(SpectrogramItem PRIVATE
    Qt${QT_VERSION_MAJOR}::Quick
    Qt${QT_VERSION_MAJOR}::Qml
    Qt${QT_VERSION_MAJOR}::SerialPort
)

if(SELF_ALGO_DEF_SP)
    target_compile_definitions(SpectrogramItem PRIVATE SELF_ALGO_DEF_SP)
endif()

if(WIN32)
    target_link_directories(SpectrogramItem PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/SpeechProcess/lib
    )
    target_link_libraries(SpectrogramItem PRIVATE
        SpeechProcess
        User32
        Dbghelp
    )
elseif(UNIX AND NOT APPLE)
    if(SELF_ALGO_DEF_SP)
        target_link_directories(SpectrogramItem PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/SpeechProcess/linux
        )
        target_link_libraries(SpectrogramItem PRIVATE SpeechProcess)
    endif()
endif()

# qmake: CFLAGS/CXXFLAGS release add -g and remove -O2
if(NOT MSVC)
    target_compile_options(SpectrogramItem PRIVATE
        $<$<CONFIG:Release>:-g>
    )
    string(REPLACE "-O2" "" CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
    string(REPLACE "-O2" "" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
endif()

# qmake platform-specific release/linker behavior
if(MSVC)
    target_compile_options(SpectrogramItem PRIVATE
        /utf-8
        /EHa
        $<$<CONFIG:Release>:/Zi>
    )
    target_link_options(SpectrogramItem PRIVATE
        $<$<CONFIG:Release>:/MAP /DEBUG /OPT:REF /INCREMENTAL:NO>
    )
elseif(WIN32)
    target_link_options(SpectrogramItem PRIVATE
        $<$<CONFIG:Release>:-mthreads>
    )
elseif(UNIX AND NOT APPLE)
    target_compile_options(SpectrogramItem PRIVATE
        $<$<CONFIG:Release>:-Z>
    )
endif()

set_target_properties(SpectrogramItem PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/Dist/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/Dist/bin_d"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/Dist/bin"
)

foreach(sample_file IN LISTS SPECTROGRAMITEM_SAMPLE_FILES)
    add_custom_command(TARGET SpectrogramItem POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/${sample_file}"
            "$<TARGET_FILE_DIR:SpectrogramItem>"
    )
endforeach()

if(WIN32)
    foreach(runtime_file IN LISTS SPECTROGRAMITEM_WINDOWS_RUNTIME_FILES)
        add_custom_command(TARGET SpectrogramItem POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/${runtime_file}"
                "$<TARGET_FILE_DIR:SpectrogramItem>"
        )
    endforeach()
endif()

if(QNX)
    install(TARGETS SpectrogramItem RUNTIME DESTINATION "/tmp/${PROJECT_NAME}/bin")
elseif(UNIX AND NOT ANDROID)
    install(TARGETS SpectrogramItem RUNTIME DESTINATION "/opt/${PROJECT_NAME}/bin")
endif()
