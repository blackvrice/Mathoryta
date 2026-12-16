# 패키지 소비자 검증: 압축을 푼 패키지 폴더만으로 외부 프로젝트를 빌드 · 실행한다.
#   cmake -DPACKAGE_DIR=out/packages/Mathoryta-0.1.0-windows-x64-msvc [-DGENERATOR="Ninja Multi-Config"] -P tools/test_consumer.cmake
# 단계:
#   1. checksums.sha256 의 모든 파일 해시 확인 · 구현 소스(.cpp)가 섞이지 않았는지 확인
#   2. tests/consumer      — 전체 SDK + 모듈 단위 소비자 4 개, Debug · Release 빌드 후 ctest
#   3. packaging/consumer  — 하류 프로젝트 템플릿, Debug · Release
#   4. tests/consumer/mismatch — 다른 Axiontela 버전이 이미 연결되어 있으면 find_package(Mathoryta) 가 실패해야 한다 (음성 시험)
cmake_minimum_required(VERSION 3.28)
get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT PACKAGE_DIR)
    message(FATAL_ERROR "usage: cmake -DPACKAGE_DIR=<unpacked package> -P tools/test_consumer.cmake")
endif()
get_filename_component(PACKAGE_DIR "${PACKAGE_DIR}" ABSOLUTE BASE_DIR "${ROOT}")
if(NOT GENERATOR)
    set(GENERATOR "Ninja Multi-Config")
endif()
get_filename_component(pkgname "${PACKAGE_DIR}" NAME)
set(build_root "${ROOT}/build/consumer-${pkgname}")
file(REMOVE_RECURSE "${build_root}")

# 1. 체크섬
file(STRINGS "${PACKAGE_DIR}/checksums.sha256" lines)
foreach(line IN LISTS lines)
    if(line MATCHES "^([0-9a-f]+)  (.+)$")
        file(SHA256 "${PACKAGE_DIR}/${CMAKE_MATCH_2}" actual)
        if(NOT actual STREQUAL CMAKE_MATCH_1)
            message(FATAL_ERROR "checksum mismatch: ${CMAKE_MATCH_2}")
        endif()
    endif()
endforeach()
list(LENGTH lines n)
message(STATUS "checksums OK (${n} files)")
file(GLOB_RECURSE leaked RELATIVE "${PACKAGE_DIR}" "${PACKAGE_DIR}/*.cpp" "${PACKAGE_DIR}/*.c")
if(leaked)
    message(FATAL_ERROR "package contains implementation sources: ${leaked}")
endif()

macro(run)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "failed (${rc}): ${ARGN}")
    endif()
endmacro()

# 2 · 3. 소비자 프로젝트
foreach(project tests/consumer packaging/consumer)
    string(MAKE_C_IDENTIFIER "${project}" id)
    set(build "${build_root}/${id}")
    run("${CMAKE_COMMAND}" -S "${ROOT}/${project}" -B "${build}" -G "${GENERATOR}" "-DCMAKE_PREFIX_PATH=${PACKAGE_DIR}")
    foreach(config Debug Release)
        run("${CMAKE_COMMAND}" --build "${build}" --config ${config})
        run("${CMAKE_CTEST_COMMAND}" --test-dir "${build}" -C ${config} --output-on-failure)
    endforeach()
    message(STATUS "consumer OK: ${project}")
endforeach()

# 4. 음성 시험: 구성이 실패해야 하고, 실패 이유가 Axiontela 버전 충돌이어야 한다
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${ROOT}/tests/consumer/mismatch" -B "${build_root}/mismatch" -G "${GENERATOR}"
    "-DCMAKE_PREFIX_PATH=${PACKAGE_DIR}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(rc EQUAL 0)
    message(FATAL_ERROR "mismatch test: find_package(Mathoryta) accepted a different Axiontela version\n${out}")
endif()
if(NOT err MATCHES "already linked")
    message(FATAL_ERROR "mismatch test failed for an unexpected reason:\n${err}")
endif()
message(STATUS "mismatch test OK: a different Axiontela version is rejected")
message(STATUS "consumer test OK: ${PACKAGE_DIR}")
