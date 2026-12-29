cmake_minimum_required(VERSION 3.28)
project(Mathoryta VERSION 0.2.0 DESCRIPTION "Cross-platform high-performance mathematics SDK" LANGUAGES CXX)

# Mathoryta — 독립 C++23 범용 수학 SDK. docs/ARCHITECTURE.md
#
# 타깃 (v0.1.0 에서 실제로 구현된 모듈만 — 그래프: cmake/MathorytaModuleGraph.cmake):
#   Mathoryta::Base           MathError · MathResult · NumericTraits · Tolerance · PrecisionPolicy · 합산 · 버전
#   Mathoryta::Algebra        Polynomial · 1·2·3차 방정식 · 다항식 나눗셈
#   Mathoryta::LinearAlgebra  Fixed/Dynamic Vector · Matrix · View · 행렬식 · 역행렬 · 선형계 · Axiontela 상호 운용
#   Mathoryta::Geometry       점 · 직선 · 반직선 · 선분 · 평면 · 삼각형 · 원/구 · AABB · 다각형 · 교차 · 거리 · 술어
#   Mathoryta::Statistics     기술 통계 · 분위수 · 상관 · 공분산 행렬 · 온라인 통계 · 히스토그램 · 단순 회귀
#   Mathoryta::Math           위 전체 (INTERFACE)
#
# Axiontela 는 필수 의존성 — cmake/AxiontelaDependency.cmake (PACKAGE 기본 · SYSTEM · SOURCE), 버전은 mathoryta.lock.json.

set(MATHORYTA_IS_TOP_LEVEL ${PROJECT_IS_TOP_LEVEL})
option(MATHORYTA_BUILD_TESTS "Build Mathoryta tests" ${MATHORYTA_IS_TOP_LEVEL})
option(MATHORYTA_BUILD_EXAMPLES "Build Mathoryta examples" ${MATHORYTA_IS_TOP_LEVEL})
option(MATHORYTA_BUILD_BENCHMARKS "Build Mathoryta benchmarks" ${MATHORYTA_IS_TOP_LEVEL})
option(MATHORYTA_INSTALL "Generate install rules" ON)
option(MATHORYTA_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
option(MATHORYTA_ENABLE_SANITIZERS "ASan (+UBSan on GCC/Clang)" OFF)
option(MATHORYTA_ENABLE_TSAN "ThreadSanitizer (GCC/Clang)" OFF)
option(MATHORYTA_ENABLE_DETERMINISTIC "Build Mathoryta without floating-point contraction (FMA)" OFF)
option(BUILD_SHARED_LIBS "Build Mathoryta as shared libraries" OFF)
# MATHORYTA_ENABLE_SIMD · MATHORYTA_ENABLE_PARALLEL 은 해당 모듈이 구현될 때 (v0.7 · v0.8) 추가한다 — ROADMAP.
set(MATHORYTA_AXIONTELA_MODE "PACKAGE" CACHE STRING "Axiontela dependency mode: PACKAGE | SYSTEM | SOURCE")
set_property(CACHE MATHORYTA_AXIONTELA_MODE PROPERTY STRINGS PACKAGE SYSTEM SOURCE)
set(MATHORYTA_AXIONTELA_SOURCE_DIR "${PROJECT_SOURCE_DIR}/../Axiontela" CACHE PATH "Axiontela checkout (SOURCE mode)")

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(cmake/MathorytaCompilerSettings.cmake)
include(cmake/MathorytaModuleGraph.cmake)
include(cmake/AxiontelaDependency.cmake)

axiontela_dependency(
    MODE ${MATHORYTA_AXIONTELA_MODE}
    LOCKFILE "${PROJECT_SOURCE_DIR}/mathoryta.lock.json"
    SOURCE_DIR "${MATHORYTA_AXIONTELA_SOURCE_DIR}"
    COMPONENTS ${MATHORYTA_AXIONTELA_COMPONENTS})

# 잠금 파일의 버전과 실제로 연결된 버전이 같아야 한다 (SOURCE 모드 포함 — 다른 버전이 섞이지 않게)
file(READ "${PROJECT_SOURCE_DIR}/mathoryta.lock.json" _mathoryta_lock)
string(JSON MATHORYTA_AXIONTELA_VERSION GET "${_mathoryta_lock}" sdks Axiontela version)
string(REGEX MATCH "^[0-9]+\\.[0-9]+" _math_ax_found_minor "${Axiontela_VERSION}")
string(REGEX MATCH "^[0-9]+\\.[0-9]+" _math_ax_pin_minor "${MATHORYTA_AXIONTELA_VERSION}")
if(NOT Axiontela_VERSION)
    message(FATAL_ERROR "Mathoryta: could not determine the linked Axiontela version (mathoryta.lock.json pins ${MATHORYTA_AXIONTELA_VERSION})")
elseif(NOT _math_ax_found_minor VERSION_EQUAL _math_ax_pin_minor)
    message(FATAL_ERROR "Mathoryta: Axiontela ${Axiontela_VERSION} found, mathoryta.lock.json pins ${MATHORYTA_AXIONTELA_VERSION} (MINOR must match)")
endif()

# --- 버전 헤더 ---------------------------------------------------------------
set(MATHORYTA_GENERATED_INCLUDE_DIR "${PROJECT_BINARY_DIR}/generated/include")
if(NOT DEFINED MATHORYTA_GIT_COMMIT)
    find_package(Git QUIET)
    set(MATHORYTA_GIT_COMMIT "unknown")
    if(GIT_FOUND AND EXISTS "${PROJECT_SOURCE_DIR}/.git")
        execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --verify -q HEAD WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
            OUTPUT_VARIABLE MATHORYTA_GIT_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(NOT MATHORYTA_GIT_COMMIT)
            set(MATHORYTA_GIT_COMMIT "unknown")
        endif()
    endif()
endif()
configure_file(cmake/Version.hpp.in "${MATHORYTA_GENERATED_INCLUDE_DIR}/mathoryta/base/Version.hpp" @ONLY)

# --- 모듈 --------------------------------------------------------------------
set(MATHORYTA_SOURCES_Base
    src/base/MathError.cpp
    src/base/Version.cpp)
set(MATHORYTA_SOURCES_Algebra
    src/algebra/Equation.cpp
    src/algebra/Polynomial.cpp)
set(MATHORYTA_SOURCES_LinearAlgebra
    src/linalg/DynamicMatrix.cpp
    src/linalg/Elimination.cpp)
set(MATHORYTA_SOURCES_Geometry
    src/geometry/Geometry.cpp)
set(MATHORYTA_SOURCES_Statistics
    src/statistics/Descriptive.cpp
    src/statistics/Correlation.cpp
    src/statistics/Regression.cpp)

set(MATHORYTA_LIBRARY_TARGETS "")
foreach(module IN LISTS MATHORYTA_MODULES)
    set(t Mathoryta${module})
    add_library(${t} ${MATHORYTA_SOURCES_${module}})
    add_library(Mathoryta::${module} ALIAS ${t})
    set_target_properties(${t} PROPERTIES EXPORT_NAME ${module} OUTPUT_NAME ${t})
    target_include_directories(${t} PUBLIC
        "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
        "$<BUILD_INTERFACE:${MATHORYTA_GENERATED_INCLUDE_DIR}>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
    target_include_directories(${t} PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_compile_features(${t} PUBLIC cxx_std_23)
    foreach(dep IN LISTS MATHORYTA_MODULE_DEPS_${module})
        target_link_libraries(${t} PUBLIC Mathoryta${dep})
    endforeach()
    foreach(dep IN LISTS MATHORYTA_MODULE_AXIONTELA_${module})
        target_link_libraries(${t} PUBLIC Axiontela::${dep})
    endforeach()
    # 빌드 전용 (내보내지 않는다)
    target_link_libraries(${t} PRIVATE $<BUILD_INTERFACE:mathoryta_warnings> $<BUILD_INTERFACE:mathoryta_fp>)
    if(MSVC)
        # 정적 라이브러리의 디버그 정보: 컴파일 PDB 를 모아 둔다 (심볼 패키지)
        # Release 에도 /Zi (코드 생성은 같다) — 심볼 패키지에 Debug · Release PDB 가 모두 들어간다
        set_target_properties(${t} PROPERTIES
            MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,Release,RelWithDebInfo>:ProgramDatabase>"
            COMPILE_PDB_NAME ${t}
            COMPILE_PDB_NAME_DEBUG ${t}d
            COMPILE_PDB_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/pdb/$<CONFIG>")
    endif()
    list(APPEND MATHORYTA_LIBRARY_TARGETS ${t})
endforeach()

# 전체 SDK (INTERFACE)
add_library(MathorytaMath INTERFACE)
add_library(Mathoryta::Math ALIAS MathorytaMath)
set_target_properties(MathorytaMath PROPERTIES EXPORT_NAME Math)
target_link_libraries(MathorytaMath INTERFACE ${MATHORYTA_LIBRARY_TARGETS})

if(MATHORYTA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
if(MATHORYTA_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
if(MATHORYTA_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()
if(MATHORYTA_INSTALL)
    include(cmake/MathorytaInstall.cmake)
endif()
