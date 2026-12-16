# 패키지 소비자 시험 — 설치된 (또는 압축을 푼) Mathoryta 패키지만으로 빌드한다. 소스 트리를 보지 않는다.
#   cmake -S tests/consumer -B build/consumer -DCMAKE_PREFIX_PATH=<package dir>
cmake_minimum_required(VERSION 3.28)
project(MathorytaConsumer LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
if(MSVC)
    add_compile_options(/utf-8 /W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Werror)
endif()

find_package(Mathoryta 0.1 CONFIG REQUIRED COMPONENTS Base Algebra LinearAlgebra Geometry Statistics Math)
message(STATUS "Mathoryta ${Mathoryta_VERSION} (${Mathoryta_LIBRARY_TYPE}, commit ${Mathoryta_GIT_COMMIT}) — Axiontela ${Axiontela_VERSION}")
if(NOT Axiontela_VERSION VERSION_EQUAL Mathoryta_AXIONTELA_VERSION)
    message(FATAL_ERROR "resolved Axiontela ${Axiontela_VERSION} != Mathoryta's pinned ${Mathoryta_AXIONTELA_VERSION}")
endif()

# 전체 SDK
add_executable(consumer_full main.cpp)
target_link_libraries(consumer_full PRIVATE Mathoryta::Math)

# 모듈 단위 소비자 — 각자 그 모듈 하나만 링크한다
add_executable(consumer_linalg linalg_only.cpp)
target_link_libraries(consumer_linalg PRIVATE Mathoryta::LinearAlgebra)
add_executable(consumer_statistics statistics_only.cpp)
target_link_libraries(consumer_statistics PRIVATE Mathoryta::Statistics)
add_executable(consumer_algebra algebra_only.cpp)
target_link_libraries(consumer_algebra PRIVATE Mathoryta::Algebra)

enable_testing()
foreach(t consumer_full consumer_linalg consumer_statistics consumer_algebra)
    add_test(NAME ${t} COMMAND ${t})
endforeach()
