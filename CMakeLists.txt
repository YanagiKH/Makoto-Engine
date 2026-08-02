cmake_minimum_required(VERSION 3.21)

project(
    MakotoEngine
    VERSION 1.0.0
    DESCRIPTION "Engine-agnostic 3D character motion and collision motor"
    HOMEPAGE_URL "https://github.com/YanagiKH/Makoto-Engine"
    LANGUAGES C CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(MAKOTO_BUILD_SHARED "Build Makoto Engine as a shared library" ON)
option(MAKOTO_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(MAKOTO_BUILD_EXAMPLES "Build examples and the diagnostic CLI" ${PROJECT_IS_TOP_LEVEL})
option(MAKOTO_WARNINGS_AS_ERRORS "Treat Makoto Engine warnings as errors" OFF)
option(MAKOTO_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN YES)

if(MAKOTO_BUILD_SHARED)
    add_library(makoto_engine SHARED)
    target_compile_definitions(makoto_engine PRIVATE MAKOTO_ENGINE_BUILD_SHARED)
    target_compile_definitions(makoto_engine INTERFACE MAKOTO_ENGINE_USE_SHARED)
else()
    add_library(makoto_engine STATIC)
endif()

add_library(Makoto::Engine ALIAS makoto_engine)

target_sources(makoto_engine PRIVATE src/character_motor.cpp src/c_api.cpp)

target_include_directories(
    makoto_engine
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
           $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

set_target_properties(
    makoto_engine
    PROPERTIES OUTPUT_NAME makoto_engine
               EXPORT_NAME Engine
               VERSION ${PROJECT_VERSION}
               SOVERSION ${PROJECT_VERSION_MAJOR}
               DEBUG_POSTFIX d
               POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(makoto_engine PRIVATE /W4 /permissive- /EHsc)
    if(MAKOTO_WARNINGS_AS_ERRORS)
        target_compile_options(makoto_engine PRIVATE /WX)
    endif()
else()
    target_compile_options(makoto_engine PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    if(MAKOTO_WARNINGS_AS_ERRORS)
        target_compile_options(makoto_engine PRIVATE -Werror)
    endif()
endif()

if(MAKOTO_ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(makoto_engine PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(makoto_engine PUBLIC -fsanitize=address,undefined)
endif()

if(MAKOTO_BUILD_EXAMPLES)
    add_executable(makoto-doctor src/cli.cpp)
    target_link_libraries(makoto-doctor PRIVATE Makoto::Engine)
    add_executable(makoto-minimal examples/minimal/main.cpp)
    target_link_libraries(makoto-minimal PRIVATE Makoto::Engine)
endif()

if(MAKOTO_BUILD_TESTS)
    include(CTest)
    add_executable(makoto-tests tests/test_motor.cpp)
    target_link_libraries(makoto-tests PRIVATE Makoto::Engine)
    if(MSVC)
        target_compile_options(makoto-tests PRIVATE /W4 /WX /permissive-)
    else()
        target_compile_options(makoto-tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME makoto-unit-tests COMMAND makoto-tests)

    add_executable(makoto-c-header-smoke tests/c_header_smoke.c)
    target_link_libraries(makoto-c-header-smoke PRIVATE Makoto::Engine)
    set_target_properties(makoto-c-header-smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME makoto-c-header-smoke COMMAND makoto-c-header-smoke)
endif()

install(
    TARGETS makoto_engine
    EXPORT MakotoEngineTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

if(MAKOTO_BUILD_EXAMPLES)
    install(TARGETS makoto-doctor RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

install(DIRECTORY integrations/ DESTINATION ${CMAKE_INSTALL_DATADIR}/makoto-engine/integrations)
install(DIRECTORY docs/ DESTINATION ${CMAKE_INSTALL_DOCDIR})
install(FILES README.md LICENSE CHANGELOG.md DESTINATION ${CMAKE_INSTALL_DOCDIR})

configure_package_config_file(
    cmake/MakotoEngineConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/MakotoEngineConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MakotoEngine)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/MakotoEngineConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)

install(
    EXPORT MakotoEngineTargets
    FILE MakotoEngineTargets.cmake
    NAMESPACE Makoto::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MakotoEngine)
install(
    FILES ${CMAKE_CURRENT_BINARY_DIR}/MakotoEngineConfig.cmake
          ${CMAKE_CURRENT_BINARY_DIR}/MakotoEngineConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MakotoEngine)

export(EXPORT MakotoEngineTargets FILE ${CMAKE_CURRENT_BINARY_DIR}/MakotoEngineTargets.cmake
       NAMESPACE Makoto::)

set(CPACK_PACKAGE_VENDOR "Makoto Engine")
set(CPACK_PACKAGE_CONTACT "YanagiKH")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY ${PROJECT_DESCRIPTION})
set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE)
set(CPACK_PACKAGE_FILE_NAME "Makoto-Engine-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
include(CPack)
