# 설치 · export. 빌드 트리와 설치 트리가 같은 타깃 이름 (Mathoryta::<Module> · Mathoryta::Math) 을 쓴다.
# tools/package.cmake 가 이 규칙으로 Debug + Release 를 한 패키지에 담는다.

set(MATHORYTA_CMAKE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/Mathoryta")

install(TARGETS ${MATHORYTA_LIBRARY_TARGETS} MathorytaMath
    EXPORT MathorytaTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT Development
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT Development
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT Development
    INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")

install(DIRECTORY "${PROJECT_SOURCE_DIR}/include/mathoryta"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}" COMPONENT Development
    FILES_MATCHING PATTERN "*.hpp")
install(FILES "${MATHORYTA_GENERATED_INCLUDE_DIR}/mathoryta/base/Version.hpp"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/mathoryta/base" COMPONENT Development)

# 디버그 심볼 (MSVC 정적 라이브러리의 컴파일 PDB · 공유 라이브러리의 링크 PDB) — 별도 컴포넌트 Symbols
if(MSVC)
    install(DIRECTORY "${PROJECT_BINARY_DIR}/pdb/$<CONFIG>/"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT Symbols
        FILES_MATCHING PATTERN "*.pdb")
    if(BUILD_SHARED_LIBS)
        foreach(t IN LISTS MATHORYTA_LIBRARY_TARGETS)
            install(FILES "$<TARGET_PDB_FILE:${t}>" DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT Symbols OPTIONAL)
        endforeach()
    endif()
endif()

install(EXPORT MathorytaTargets
    NAMESPACE Mathoryta::
    DESTINATION "${MATHORYTA_CMAKE_INSTALL_DIR}"
    COMPONENT Development)

if(BUILD_SHARED_LIBS)
    set(MATHORYTA_LIBRARY_TYPE shared)
else()
    set(MATHORYTA_LIBRARY_TYPE static)
endif()
string(JOIN " " MATHORYTA_MODULES_STRING ${MATHORYTA_MODULES})
string(JOIN " " MATHORYTA_AXIONTELA_COMPONENTS_STRING ${MATHORYTA_AXIONTELA_COMPONENTS})
configure_package_config_file(cmake/MathorytaConfig.cmake.in
    "${PROJECT_BINARY_DIR}/MathorytaConfig.cmake"
    INSTALL_DESTINATION "${MATHORYTA_CMAKE_INSTALL_DIR}")
# 0.x: MINOR 가 같아야 호환 (ABI 가 MINOR 마다 바뀔 수 있다)
write_basic_package_version_file("${PROJECT_BINARY_DIR}/MathorytaConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMinorVersion)
install(FILES
    "${PROJECT_BINARY_DIR}/MathorytaConfig.cmake"
    "${PROJECT_BINARY_DIR}/MathorytaConfigVersion.cmake"
    "${PROJECT_SOURCE_DIR}/mathoryta.lock.json"
    "${PROJECT_SOURCE_DIR}/cmake/AxiontelaDependency.cmake"
    DESTINATION "${MATHORYTA_CMAKE_INSTALL_DIR}"
    COMPONENT Development)

install(FILES LICENSE DESTINATION "." COMPONENT Development)
foreach(_doc README.md CHANGELOG.md THIRD_PARTY_NOTICES.md)
    if(EXISTS "${PROJECT_SOURCE_DIR}/${_doc}")
        install(FILES "${PROJECT_SOURCE_DIR}/${_doc}" DESTINATION "." COMPONENT Development)
    endif()
endforeach()
foreach(_doc API.md QUICKSTART.md DEPENDENCIES.md ARCHITECTURE.md)
    if(EXISTS "${PROJECT_SOURCE_DIR}/docs/${_doc}")
        install(FILES "${PROJECT_SOURCE_DIR}/docs/${_doc}" DESTINATION "docs" COMPONENT Development)
    endif()
endforeach()

# tools/package.cmake 가 읽는 패키지 식별 정보 (Axiontela 와 같은 플랫폼 ID 규칙)
_axiontela_dep_platform_id(_mathoryta_platform)
string(REGEX MATCH "^[a-z]+" _mathoryta_os "${_mathoryta_platform}")
string(REGEX REPLACE "^[a-z]+-([a-z0-9_]+)-.*$" "\\1" _mathoryta_arch "${_mathoryta_platform}")
if(MSVC)
    set(_mathoryta_is_msvc 1)
else()
    set(_mathoryta_is_msvc "")
endif()
file(WRITE "${PROJECT_BINARY_DIR}/CMakeFiles/mathoryta-package-info.txt"
"VERSION=${PROJECT_VERSION}
PLATFORM=${_mathoryta_platform}
OS=${_mathoryta_os}
ARCH=${_mathoryta_arch}
COMPILER_ID=${CMAKE_CXX_COMPILER_ID}
COMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}
ABI_TAG=${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
GIT_COMMIT=${MATHORYTA_GIT_COMMIT}
LIBRARY_TYPE=${MATHORYTA_LIBRARY_TYPE}
DETERMINISTIC=${MATHORYTA_DETERMINISTIC_VALUE}
AXIONTELA_VERSION=${MATHORYTA_AXIONTELA_VERSION}
MODULES=${MATHORYTA_MODULES}
MSVC=${_mathoryta_is_msvc}
")
