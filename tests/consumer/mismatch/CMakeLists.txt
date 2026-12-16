# 음성 시험: 다른 버전의 Axiontela 가 이미 연결된 상태에서 find_package(Mathoryta) 는 실패해야 한다.
# (호환되지 않는 Axiontela 바이너리 두 개가 한 애플리케이션에 섞이는 것을 구성 단계에서 막는다.)
# tools/test_consumer.cmake 가 이 프로젝트의 구성이 "실패"하는지 확인한다.
cmake_minimum_required(VERSION 3.28)
project(MathorytaMismatchConsumer LANGUAGES CXX)
add_library(Axiontela::Base INTERFACE IMPORTED) # 가짜: 소비자가 먼저 연결한 다른 Axiontela
set(Axiontela_VERSION 9.9.0)
find_package(Mathoryta 0.1 CONFIG REQUIRED)
message(STATUS "UNEXPECTED: Mathoryta accepted Axiontela ${Axiontela_VERSION}")
