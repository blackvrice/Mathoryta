# 예제: 각 예제는 필요한 모듈만 링크한다 (모듈 단위 사용 예시).
add_executable(mathoryta_example_linear_system linear_system.cpp)
target_link_libraries(mathoryta_example_linear_system PRIVATE Mathoryta::LinearAlgebra)

add_executable(mathoryta_example_statistics statistics_summary.cpp)
target_link_libraries(mathoryta_example_statistics PRIVATE Mathoryta::Statistics)

add_executable(mathoryta_example_geometry geometry_queries.cpp)
target_link_libraries(mathoryta_example_geometry PRIVATE Mathoryta::Geometry)

add_executable(mathoryta_example_polynomial polynomial_roots.cpp)
target_link_libraries(mathoryta_example_polynomial PRIVATE Mathoryta::Algebra)

foreach(e linear_system statistics geometry polynomial)
    target_link_libraries(mathoryta_example_${e} PRIVATE mathoryta_warnings)
    if(MATHORYTA_BUILD_TESTS)
        add_test(NAME example_${e} COMMAND mathoryta_example_${e})
        set_tests_properties(example_${e} PROPERTIES LABELS examples)
    endif()
endforeach()
