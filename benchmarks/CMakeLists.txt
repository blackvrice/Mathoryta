# 기초 벤치마크 (외부 프레임워크 없음 — std::chrono). Release 로 빌드해 실행한다:
#   build/<preset>/benchmarks/Release/mathoryta_bench [--quick]
# 결과는 docs/performance/BENCHMARK_RESULTS.md 에 하드웨어 · 컴파일러 · 설정과 함께 기록한다.
add_executable(mathoryta_bench bench_main.cpp)
target_link_libraries(mathoryta_bench PRIVATE Mathoryta::Math Axiontela::Random mathoryta_warnings mathoryta_fp)
