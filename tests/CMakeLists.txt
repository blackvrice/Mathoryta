# Mathoryta 시험. 모듈별 단위 시험 실행 파일은 그 모듈만 링크한다 — 모듈 독립 사용을 빌드가 확인한다.
#   ctest -L unit · accuracy · regression · stress · deps
add_library(mathoryta_doctest_main STATIC main.cpp)
target_include_directories(mathoryta_doctest_main SYSTEM PUBLIC third_party)
target_compile_definitions(mathoryta_doctest_main PUBLIC DOCTEST_CONFIG_USE_STD_HEADERS)
target_compile_features(mathoryta_doctest_main PUBLIC cxx_std_23)

function(mathoryta_test name label)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBS" ${ARGN})
    add_executable(${name} ${ARG_SOURCES})
    target_link_libraries(${name} PRIVATE ${ARG_LIBS} mathoryta_doctest_main mathoryta_warnings mathoryta_fp)
    target_include_directories(${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
    if(MSVC)
        # C4723 (상수 0 나눗셈 가능): 시험이 리터럴 평행 입력을 넣으면 최적화기가 가드(|분모| <= ε·크기 → 반환)로
        # 이미 막힌 경로의 나눗셈을 상수 0 으로 접어 경고한다 — 거짓 양성. 라이브러리 대상에는 끄지 않는다.
        target_compile_options(${name} PRIVATE /wd4723)
    endif()
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES LABELS ${label})
endfunction()

# --- 단위 시험 (모듈마다 그 모듈만) -----------------------------------------------------------
mathoryta_test(mathoryta_base_tests unit SOURCES unit/test_base.cpp LIBS Mathoryta::Base)
mathoryta_test(mathoryta_algebra_tests unit SOURCES unit/test_algebra.cpp unit/test_v0_2.cpp LIBS Mathoryta::Algebra)
mathoryta_test(mathoryta_linalg_tests unit
    SOURCES unit/test_linalg_fixed.cpp unit/test_linalg_dynamic.cpp unit/test_linalg_views.cpp
            unit/test_linalg_elimination.cpp unit/test_linalg_interop.cpp
    LIBS Mathoryta::LinearAlgebra)
mathoryta_test(mathoryta_geometry_tests unit SOURCES unit/test_geometry.cpp LIBS Mathoryta::Geometry)
mathoryta_test(mathoryta_statistics_tests unit SOURCES unit/test_statistics.cpp LIBS Mathoryta::Statistics)

# --- 정확도 · 회귀 · 스트레스 (전체 SDK + 결정론 난수) ---------------------------------------------
mathoryta_test(mathoryta_accuracy_tests accuracy SOURCES accuracy/test_accuracy.cpp LIBS Mathoryta::Math Axiontela::Random)
mathoryta_test(mathoryta_regression_tests regression SOURCES regression/test_regression.cpp LIBS Mathoryta::Math Axiontela::Random)
mathoryta_test(mathoryta_stress_tests stress SOURCES stress/test_stress.cpp LIBS Mathoryta::Math Axiontela::Random)

# --- 모듈 의존 그래프 검사 -------------------------------------------------------------------
add_test(NAME ModuleDependencies
    COMMAND "${CMAKE_COMMAND}" -DMATHORYTA_ROOT=${PROJECT_SOURCE_DIR} -P "${PROJECT_SOURCE_DIR}/tools/check_module_deps.cmake")
set_tests_properties(ModuleDependencies PROPERTIES LABELS deps)

# --- 공개 헤더 단독 컴파일 (각 헤더가 필요한 include 를 스스로 가지는가) --------------------------------
file(GLOB_RECURSE _mathoryta_public_headers RELATIVE "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/include/mathoryta/*.hpp")
set(_mathoryta_header_sources "")
foreach(h IN LISTS _mathoryta_public_headers)
    string(MAKE_C_IDENTIFIER "${h}" id)
    set(src "${CMAKE_CURRENT_BINARY_DIR}/headers/${id}.cpp")
    file(CONFIGURE OUTPUT "${src}" CONTENT "#include <${h}>\n#include <${h}> // include guard\n")
    list(APPEND _mathoryta_header_sources "${src}")
endforeach()
add_library(mathoryta_header_check OBJECT ${_mathoryta_header_sources})
target_link_libraries(mathoryta_header_check PRIVATE Mathoryta::Math mathoryta_warnings)
