# Copyright (C) 2026 Telechips Inc.
# SPDX-License-Identifier: LGPL-3.0-only

if(NOT DEFINED TOPST_SOURCE_DIR)
    message(FATAL_ERROR "TOPST_SOURCE_DIR is required")
endif()

set(required_license_files
    "${TOPST_SOURCE_DIR}/LICENSE.txt"
    "${TOPST_SOURCE_DIR}/LICENSES/LGPL-3.0-only.txt"
    "${TOPST_SOURCE_DIR}/LICENSES/GPL-3.0-only.txt"
    "${TOPST_SOURCE_DIR}/THIRD_PARTY_NOTICES.txt"
)
foreach(path IN LISTS required_license_files)
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "Required license file is missing: ${path}")
    endif()
endforeach()

file(GLOB_RECURSE licensed_sources
    "${TOPST_SOURCE_DIR}/src/*.cpp"
    "${TOPST_SOURCE_DIR}/src/*.h"
    "${TOPST_SOURCE_DIR}/src/*.in"
    "${TOPST_SOURCE_DIR}/qml/*.qml"
    "${TOPST_SOURCE_DIR}/qml/*.js"
    "${TOPST_SOURCE_DIR}/tests/*.cpp"
    "${TOPST_SOURCE_DIR}/tests/*.cmake"
    "${TOPST_SOURCE_DIR}/scripts/*.ps1"
    "${TOPST_SOURCE_DIR}/scripts/*.cmd"
    "${TOPST_SOURCE_DIR}/installer/*.iss"
    "${TOPST_SOURCE_DIR}/deploy/*.in"
    "${TOPST_SOURCE_DIR}/deploy/*.manifest"
    "${TOPST_SOURCE_DIR}/.github/workflows/*.yml"
)
list(APPEND licensed_sources "${TOPST_SOURCE_DIR}/CMakeLists.txt")

foreach(path IN LISTS licensed_sources)
    file(READ "${path}" content LIMIT 1024)
    if(NOT content MATCHES "Copyright \\(C\\) 2026 Telechips Inc\\.")
        message(FATAL_ERROR "Telechips copyright header is missing: ${path}")
    endif()
    if(NOT content MATCHES "SPDX-License-Identifier: LGPL-3\\.0-only")
        message(FATAL_ERROR "LGPL SPDX header is missing: ${path}")
    endif()
endforeach()
