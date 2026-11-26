# Copyright (C) 2026 Telechips Inc.
# SPDX-License-Identifier: LGPL-3.0-only

if(NOT DEFINED TOPST_SOURCE_DIR)
    message(FATAL_ERROR "TOPST_SOURCE_DIR is required")
endif()

set(required_license_files
    "${TOPST_SOURCE_DIR}/LICENSE.txt"
)
foreach(path IN LISTS required_license_files)
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "Required license file is missing: ${path}")
    endif()
endforeach()

file(READ "${TOPST_SOURCE_DIR}/LICENSE.txt" consolidated_license)
foreach(required_notice IN ITEMS
        "SPDX-License-Identifier: LGPL-3.0-only"
        "GNU LESSER GENERAL PUBLIC LICENSE"
        "GNU GENERAL PUBLIC LICENSE"
        "GCC RUNTIME LIBRARY EXCEPTION"
        "MinGW-w64 runtime"
        "Inno Setup License"
        "Qt 6.12.0"
        "Telechips tools, firmware and drivers")
    string(FIND "${consolidated_license}" "${required_notice}" notice_position)
    if(notice_position EQUAL -1)
        message(FATAL_ERROR
            "Required consolidated license notice is missing: ${required_notice}")
    endif()
endforeach()

file(SIZE "${TOPST_SOURCE_DIR}/LICENSE.txt" consolidated_license_size)
if(consolidated_license_size GREATER 250000)
    message(FATAL_ERROR
        "Consolidated license contains unexpected or duplicate records: "
        "${consolidated_license_size} bytes")
endif()

foreach(unneeded_record IN ITEMS
        "AFL-2.1.txt"
        "CC-BY-3.0.txt"
        "GFDL-1.3-no-invariants-only.txt"
        "LicenseRef-Qt-Commercial.txt"
        "Linux-syscall-note.txt"
        "OFL-1.1.txt"
        "Qt-GPL-exception-1.0.txt"
        "Unlicense.txt")
    string(FIND "${consolidated_license}" "${unneeded_record}" record_position)
    if(NOT record_position EQUAL -1)
        message(FATAL_ERROR
            "Unneeded license record is present: ${unneeded_record}")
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
    "${TOPST_SOURCE_DIR}/tests/*.py"
    "${TOPST_SOURCE_DIR}/scripts/*.ps1"
    "${TOPST_SOURCE_DIR}/scripts/*.cmd"
    "${TOPST_SOURCE_DIR}/installer/*.iss"
    "${TOPST_SOURCE_DIR}/deploy/*.in"
    "${TOPST_SOURCE_DIR}/deploy/*.manifest"
    "${TOPST_SOURCE_DIR}/deploy/linux/*.rules"
    "${TOPST_SOURCE_DIR}/deploy/linux/postinst"
    "${TOPST_SOURCE_DIR}/deploy/linux/postrm"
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
