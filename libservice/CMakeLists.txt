cmake_minimum_required(VERSION 3.16)
project(libservice LANGUAGES CXX)

# Build as shared or static (default: static)
option(LIBSERVICE_BUILD_SHARED "Build libservice as a shared library" OFF)

# Guard against accidental double inclusion
if(TARGET libservice)
    return()
endif()

# Source list (add src/daemon.cpp here only if the file exists)
set(LIBSERVICE_SOURCES
        src/state/setup.cpp
        src/state/running.cpp
        src/state/teardown.cpp
        # src/daemon.cpp
)

# Create the target exactly once
if(LIBSERVICE_BUILD_SHARED)
    add_library(libservice SHARED ${LIBSERVICE_SOURCES})
else()
    add_library(libservice STATIC ${LIBSERVICE_SOURCES})
endif()

# Target properties
set_target_properties(libservice PROPERTIES
        OUTPUT_NAME service
        POSITION_INDEPENDENT_CODE ON
)

# Public interface
target_compile_features(libservice PUBLIC cxx_std_17)
target_include_directories(libservice PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# Link the shared headers target only for builds (not installs), so
# exporting libservice doesn't require exporting common_headers too.
target_link_libraries(libservice PUBLIC $<BUILD_INTERFACE:common_headers>)

# Nice alias for consumers
add_library(libservice::service ALIAS libservice)

# -----------------------------------------------------------
# Optional install/export: only when building libservice by itself.
# This avoids export errors when libservice is a subproject.
# -----------------------------------------------------------
set(LIBSERVICE_TOPLEVEL OFF)
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(LIBSERVICE_TOPLEVEL ON)
endif()

if(LIBSERVICE_TOPLEVEL)
    include(GNUInstallDirs)

    install(TARGETS libservice
            EXPORT libserviceTargets
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
            DESTINATION ${CME_INSTALL_INCLUDEDIR}
    )

    # If you need installs, fix the typo above or use the canonical var:
    # DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}

    install(EXPORT libserviceTargets
            NAMESPACE libservice::
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libservice
    )
endif()
