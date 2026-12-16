# Mathoryta 모듈 의존 그래프 — 단일 원본 (Single source of truth).
#
# 규칙
#   - 목록 순서 = 위상 순서. 모듈은 자기보다 앞에 있는 모듈에만 의존할 수 있다 (순환 금지).
#   - 다른 모듈의 헤더를 include 하려면 먼저 여기에 의존을 적는다. tools/check_module_deps.cmake 가
#     include/mathoryta/<dir>/ · src/<dir>/ 의 #include 를 이 표와 비교한다 (ctest -R ModuleDependencies).
#   - 실제로 구현된 모듈만 적는다. 계획 중인 모듈 (Numerical · Probability · Optimization · Transform ·
#     Special · Combinatorics · SIMD · Parallel) 은 docs/roadmap/ROADMAP.md 에만 있다.
#
#   MATHORYTA_MODULE_DIR_<M>        include/mathoryta/<dir> · src/<dir>
#   MATHORYTA_MODULE_DEPS_<M>       Mathoryta 모듈 의존 (PUBLIC)
#   MATHORYTA_MODULE_AXIONTELA_<M>  Axiontela 모듈 의존 (PUBLIC — 공개 헤더가 쓴다)

set(MATHORYTA_MODULES Base Algebra LinearAlgebra Geometry Statistics)

set(MATHORYTA_MODULE_DIR_Base base)
set(MATHORYTA_MODULE_DEPS_Base "")
set(MATHORYTA_MODULE_AXIONTELA_Base Base)

set(MATHORYTA_MODULE_DIR_Algebra algebra)
set(MATHORYTA_MODULE_DEPS_Algebra Base)
set(MATHORYTA_MODULE_AXIONTELA_Algebra "")

set(MATHORYTA_MODULE_DIR_LinearAlgebra linalg)
set(MATHORYTA_MODULE_DEPS_LinearAlgebra Base)
set(MATHORYTA_MODULE_AXIONTELA_LinearAlgebra Math) # linalg/AxiontelaInterop.hpp (Vec2 · Vec3 · Vec4 · Quat · Mat4)

set(MATHORYTA_MODULE_DIR_Geometry geometry)
set(MATHORYTA_MODULE_DEPS_Geometry Base LinearAlgebra)
set(MATHORYTA_MODULE_AXIONTELA_Geometry "")

set(MATHORYTA_MODULE_DIR_Statistics statistics)
set(MATHORYTA_MODULE_DEPS_Statistics Base LinearAlgebra)
set(MATHORYTA_MODULE_AXIONTELA_Statistics "")

# 패키지가 찾아야 하는 Axiontela 컴포넌트 전체 (MathorytaConfig · axiontela_dependency)
set(MATHORYTA_AXIONTELA_COMPONENTS "")
foreach(_m IN LISTS MATHORYTA_MODULES)
    list(APPEND MATHORYTA_AXIONTELA_COMPONENTS ${MATHORYTA_MODULE_AXIONTELA_${_m}})
endforeach()
list(REMOVE_DUPLICATES MATHORYTA_AXIONTELA_COMPONENTS)
unset(_m)
