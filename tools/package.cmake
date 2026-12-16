# 바이너리 SDK 패키지를 만든다 (Debug + Release 를 한 패키지에, MSVC 심볼은 별도 아카이브).
#
#   cmake -DPRESET=windows-msvc [-DOUTPUT_DIR=out/packages] -P tools/package.cmake
#
# 앞서 빌드되어 있어야 한다: cmake --build --preset <PRESET>-debug 와 <PRESET>-release (스크립트는 다시 빌드하지 않는다).
# 결과 (OUTPUT_DIR):
#   Mathoryta-<ver>-<os>-<arch>-<compiler>/            include · lib · lib/cmake/Mathoryta · docs · manifest.json · checksums.sha256 · LICENSE
#   Mathoryta-<ver>-<os>-<arch>-<compiler>.zip         (Windows) / .tar.gz (그 밖)
#   Mathoryta-<ver>-<os>-<arch>-<compiler>-symbols.zip (MSVC — 컴파일 PDB)
#   *.sha256                                           아카이브 자체의 체크섬
# Axiontela 는 패키지에 넣지 않는다 — lib/cmake/Mathoryta/mathoryta.lock.json 이 정확한 버전 · SHA-256 을 고정하고,
# manifest.json 의 dependencies 에 전이 의존성으로 기록된다.
cmake_minimum_required(VERSION 3.28)

get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT PRESET)
    message(FATAL_ERROR "usage: cmake -DPRESET=<configure preset> -P tools/package.cmake")
endif()
if(NOT OUTPUT_DIR)
    set(OUTPUT_DIR "${ROOT}/out/packages")
endif()
get_filename_component(OUTPUT_DIR "${OUTPUT_DIR}" ABSOLUTE BASE_DIR "${ROOT}")
set(BUILD_DIR "${ROOT}/build/${PRESET}")
if(NOT EXISTS "${BUILD_DIR}/CMakeCache.txt")
    message(FATAL_ERROR "not configured: ${BUILD_DIR} (run cmake --preset ${PRESET})")
endif()

load_cache("${BUILD_DIR}" READ_WITH_PREFIX C_ MATHORYTA_MSVC_STATIC_RUNTIME)
file(STRINGS "${BUILD_DIR}/CMakeFiles/mathoryta-package-info.txt" info_lines)
foreach(line IN LISTS info_lines)
    if(line MATCHES "^([A-Z_]+)=(.*)$")
        set(INFO_${CMAKE_MATCH_1} "${CMAKE_MATCH_2}")
    endif()
endforeach()

set(name "Mathoryta-${INFO_VERSION}-${INFO_PLATFORM}")
if(INFO_LIBRARY_TYPE STREQUAL "shared")
    string(APPEND name "-shared")
endif()
set(stage "${OUTPUT_DIR}/${name}")
set(symstage "${OUTPUT_DIR}/${name}-symbols")
file(REMOVE_RECURSE "${stage}" "${symstage}")

foreach(config Debug Release)
    execute_process(COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --config ${config} --prefix "${stage}"
        --component Development RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "install (${config}) failed — build it first: cmake --build --preset ${PRESET}-<debug|release>")
    endif()
    if(INFO_MSVC)
        execute_process(COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --config ${config} --prefix "${symstage}"
            --component Symbols RESULT_VARIABLE rc)
        if(NOT rc EQUAL 0)
            message(FATAL_ERROR "install symbols (${config}) failed")
        endif()
    endif()
endforeach()

# 두 구성의 라이브러리가 모두 들어갔는가 (Debug 접미사 d)
foreach(module IN LISTS INFO_MODULES)
    foreach(suffix "" "d")
        file(GLOB found "${stage}/lib/Mathoryta${module}${suffix}.lib" "${stage}/lib/libMathoryta${module}${suffix}.a"
            "${stage}/lib/libMathoryta${module}${suffix}.so*" "${stage}/lib/libMathoryta${module}${suffix}.dylib"
            "${stage}/lib/Mathoryta${module}${suffix}.lib")
        if(NOT found)
            message(FATAL_ERROR "missing library for module ${module} (suffix '${suffix}') in ${stage}/lib")
        endif()
    endforeach()
endforeach()

# 라이브러리 목록 · 체크섬
file(GLOB_RECURSE all_files RELATIVE "${stage}" "${stage}/*")
list(SORT all_files)
set(checksums "")
set(libs_json "")
foreach(f IN LISTS all_files)
    file(SHA256 "${stage}/${f}" h)
    string(APPEND checksums "${h}  ${f}\n")
    if(f MATCHES "^(lib|bin)/[^/]+\\.(lib|a|dll|so[.0-9]*|dylib)$")
        if(libs_json)
            string(APPEND libs_json ",\n    ")
        endif()
        string(APPEND libs_json "{\"file\": \"${f}\", \"sha256\": \"${h}\"}")
    endif()
endforeach()

set(modules_json "")
foreach(m IN LISTS INFO_MODULES)
    if(modules_json)
        string(APPEND modules_json ", ")
    endif()
    string(APPEND modules_json "\"${m}\"")
endforeach()

# 고정된 Axiontela 패키지 (이 플랫폼). linux-clang 처럼 공개 패키지가 없는 플랫폼은 SOURCE 모드 → sha 비움.
file(READ "${ROOT}/mathoryta.lock.json" lock)
string(JSON ax_sha ERROR_VARIABLE ax_err GET "${lock}" sdks Axiontela packages ${INFO_PLATFORM} sha256)
if(ax_err)
    set(ax_sha "")
endif()

string(REPLACE "." "_" abi_ns "${INFO_ABI_TAG}")
string(TIMESTAMP now "%Y-%m-%dT%H:%M:%SZ" UTC)
set(runtime "n/a")
if(INFO_MSVC)
    if(C_MATHORYTA_MSVC_STATIC_RUNTIME)
        set(runtime "static (/MT, /MTd)")
    else()
        set(runtime "dynamic (/MD, /MDd)")
    endif()
endif()
if(INFO_DETERMINISTIC)
    set(det_json "true")
else()
    set(det_json "false")
endif()
file(WRITE "${stage}/manifest.json" "{
  \"format\": 1,
  \"name\": \"Mathoryta\",
  \"version\": \"${INFO_VERSION}\",
  \"gitCommit\": \"${INFO_GIT_COMMIT}\",
  \"createdUtc\": \"${now}\",
  \"platform\": \"${INFO_PLATFORM}\",
  \"os\": \"${INFO_OS}\",
  \"architecture\": \"${INFO_ARCH}\",
  \"compiler\": {\"id\": \"${INFO_COMPILER_ID}\", \"version\": \"${INFO_COMPILER_VERSION}\"},
  \"cxxStandard\": 23,
  \"abi\": {\"tag\": \"${INFO_ABI_TAG}\", \"namespace\": \"mathoryta::abi_v${abi_ns}\", \"compatibility\": \"same MAJOR.MINOR (0.x)\", \"msvcRuntime\": \"${runtime}\"},
  \"configurations\": [\"Debug\", \"Release\"],
  \"debugPostfix\": \"d\",
  \"libraryType\": \"${INFO_LIBRARY_TYPE}\",
  \"deterministicBuild\": ${det_json},
  \"modules\": [${modules_json}],
  \"umbrellaTarget\": \"Mathoryta::Math\",
  \"dependencies\": [{\"name\": \"Axiontela\", \"version\": \"${INFO_AXIONTELA_VERSION}\", \"match\": \"exact\", \"packageSha256\": \"${ax_sha}\", \"lockfile\": \"lib/cmake/Mathoryta/mathoryta.lock.json\"}],
  \"libraries\": [
    ${libs_json}
  ],
  \"checksums\": \"checksums.sha256\"
}
")
file(SHA256 "${stage}/manifest.json" mh)
string(APPEND checksums "${mh}  manifest.json\n")
file(WRITE "${stage}/checksums.sha256" "${checksums}")

# 아카이브
if(INFO_OS STREQUAL "windows")
    set(ext zip)
    set(fmt zip)
else()
    set(ext tar.gz)
    set(fmt gnutar)
endif()
function(make_archive dir out)
    get_filename_component(base "${dir}" NAME)
    file(REMOVE "${out}")
    if(fmt STREQUAL "zip")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${out}" --format=zip "${base}"
            WORKING_DIRECTORY "${OUTPUT_DIR}" RESULT_VARIABLE rc)
    else()
        execute_process(COMMAND "${CMAKE_COMMAND}" -E tar czf "${out}" "${base}"
            WORKING_DIRECTORY "${OUTPUT_DIR}" RESULT_VARIABLE rc)
    endif()
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "archive failed: ${out}")
    endif()
    file(SHA256 "${out}" h)
    get_filename_component(fname "${out}" NAME)
    file(WRITE "${out}.sha256" "${h}  ${fname}\n")
    message(STATUS "package: ${out}")
endfunction()
make_archive("${stage}" "${OUTPUT_DIR}/${name}.${ext}")
if(INFO_MSVC AND EXISTS "${symstage}")
    make_archive("${symstage}" "${OUTPUT_DIR}/${name}-symbols.${ext}")
endif()
