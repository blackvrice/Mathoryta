# 하류 프로젝트 템플릿: 바이너리 Mathoryta 패키지를 쓰는 최소 구성.
#
#   cmake -S . -B build -DCMAKE_PREFIX_PATH=<압축을 푼 Mathoryta-0.1.0-<platform> 폴더>
#
# Axiontela 는 따로 설치하지 않아도 된다: MathorytaConfig.cmake 가 패키지에 든 mathoryta.lock.json 으로
# 고정 버전(SHA-256 검증)을 받아 캐시한다. 이미 Axiontela 를 쓰는 프로젝트라면 같은 버전이어야 한다.
# 오프라인: AXIONTELA_CACHE_DIR 캐시에 미리 받아 둔 패키지가 있으면 네트워크 없이 구성된다 (docs/DEPENDENCIES.md).
cmake_minimum_required(VERSION 3.28)
project(MathorytaTemplate LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Mathoryta 0.1 CONFIG REQUIRED)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE Mathoryta::LinearAlgebra Mathoryta::Statistics) # 필요한 모듈만

enable_testing()
add_test(NAME app COMMAND app)
