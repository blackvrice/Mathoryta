# Mathoryta API (v0.1.0)

모듈별 공개 API 요약. 각 헤더 상단 주석이 세부 (복잡도 · 오류 · NaN · 스레드 안전 · 예) 를 가진다. 공통 정책: [architecture/NUMERICS.md](architecture/NUMERICS.md).
모든 이름은 `mathoryta::` (실제로는 `mathoryta::inline abi_v0_1::`). 전체 include: `<mathoryta/Mathoryta.hpp>`, 모듈 include: 아래 "우산 헤더".

| 모듈 | 타깃 | 우산 헤더 |
|---|---|---|
| Base | `Mathoryta::Base` | (개별 헤더) `base/Base.hpp` `MathError.hpp` `NumericTraits.hpp` `Policy.hpp` `Summation.hpp` `MathVersion.hpp` `Version.hpp` |
| Algebra | `Mathoryta::Algebra` | `algebra/Algebra.hpp` |
| LinearAlgebra | `Mathoryta::LinearAlgebra` | `linalg/LinearAlgebra.hpp` (+ `linalg/AxiontelaInterop.hpp`) |
| Geometry | `Mathoryta::Geometry` | `geometry/Geometry.hpp` |
| Statistics | `Mathoryta::Statistics` | `statistics/Statistics.hpp` |
| 전체 | `Mathoryta::Math` | `Mathoryta.hpp` |

---

## Base

### 개념 (`base/Base.hpp`)

| 개념 | 형식 |
|---|---|
| `Real<T>` | 부동소수점 |
| `StandardReal<T>` | float · double · long double (컴파일된 알고리즘의 인스턴스 집합) |
| `Integer<T>` | bool 제외 정수 |
| `Arithmetic<T>` | Real 또는 Integer |

Axiontela 별칭 재노출: `f32 f64 i8 … u64 usize`.

### 오류 (`base/MathError.hpp`)

```cpp
enum class MathErrorCode : u32 { InvalidArgument = 1, DimensionMismatch, EmptyInput, InsufficientData, DomainError, DivisionByZero,
                                 SingularMatrix, NotConverged, Overflow, NonFiniteInput, AliasingViolation, Unsupported, OutOfRange };
struct MathError { MathErrorCode code; const char* detail; };     // 할당 없음, detail 은 정적 문자열
template <class T> using MathResult = std::expected<T, MathError>;

std::unexpected<MathError> makeMathError(MathErrorCode, const char* detail = "");   // MathError 의 == 는 code 만 비교
std::string_view errorCodeName(MathErrorCode);                    // "SingularMatrix"
std::string describe(const MathError&);                           // "SingularMatrix: inverse: zero (or below-tolerance) pivot"
axiontela::Error toAxiontelaError(const MathError&);
template <class T> axiontela::Result<T> toAxiontelaResult(MathResult<T>);
MATHORYTA_EXPECTS(cond, "message")                                // 항상 켜짐, 실패 시 stderr + std::abort
```

### 수치 특성 · 허용 오차 (`base/NumericTraits.hpp`)

```cpp
NumericTraits<T>::epsilon() · minPositive() · maxFinite()
struct Tolerance<T> { T absolute, relative; static exact(); static defaults(); static epsilons(T k); static of(T abs, T rel); };
bool approxEqual(T a, T b, Tolerance<T> = defaults());   // |a−b| <= max(abs, rel·max(|a|,|b|))
std::uint64_t ulpDistance(T a, T b);                     // float · double, NaN → max
bool isFinite(std::span<const T>);
```

### 정밀도 · 합 (`base/Policy.hpp`, `base/Summation.hpp`)

```cpp
enum class PrecisionPolicy { Fast, Balanced /*기본*/, Accurate };
class NeumaierSum<T> { void add(T); T value() const; };
T sum(std::span<const T>, PrecisionPolicy = Balanced);
T sumIndexed(std::size_t n, Get get, PrecisionPolicy);              // get(i)
T dotIndexed(std::size_t n, GetA, GetB, PrecisionPolicy);
inline constexpr std::size_t kPairwiseBlock = 128;
```

### 버전 (`base/MathVersion.hpp`, 생성 `base/Version.hpp`)

```cpp
struct MathVersion { int major, minor, patch; std::string_view string, gitCommit, axiontelaVersion; bool deterministicBuild; };
MathVersion version();                       // 링크된 라이브러리
bool isAbiCompatible(const MathVersion&);    // 헤더와 MAJOR.MINOR 비교
// 매크로: MATHORYTA_VERSION_{MAJOR,MINOR,PATCH,STRING} MATHORYTA_GIT_COMMIT MATHORYTA_ABI_TAG MATHORYTA_ABI_NAMESPACE
//        MATHORYTA_DETERMINISTIC_BUILD MATHORYTA_AXIONTELA_VERSION_STRING
```

---

## Algebra

표준 라이브러리 것을 쓴다: `std::gcd` · `std::lcm` (`<numeric>`), `std::complex` (`<complex>`).

### 방정식 (`algebra/Equation.hpp`) — T: StandardReal

```cpp
struct RealRoots<T> { std::array<T, 3> values; std::size_t count; std::span<const T> roots() const; bool empty() const; };
MathResult<RealRoots<T>> solveLinear(T a, T b);                         // ax + b = 0; 0 = 0 → DomainError
MathResult<RealRoots<T>> solveQuadratic(T a, T b, T c);                 // a = 0 → 1 차
MathResult<std::array<std::complex<T>, 2>> solveQuadraticComplex(T a, T b, T c);   // a ≠ 0
MathResult<RealRoots<T>> solveCubic(T a, T b, T c, T d);                // a = 0 → 2 차
```
서로 다른 실근을 오름차순 (중근 한 번). 실근이 없으면 `count == 0` (오류 아님). NaN/Inf 계수 → `NonFiniteInput`.

### 다항식 (`algebra/Polynomial.hpp`) — `Polynomial<T>`, T: StandardReal

| 멤버 / 함수 | 설명 |
|---|---|
| `Polynomial{c0, c1, …}` · `Polynomial(std::vector<T>)` · `Polynomial(std::span<const T>)` · `constant(c)` · `fromRoots(span)` | 오름차순 계수, 끝의 정확한 0 은 자름 |
| `coefficients()` · `degree()` (0 다항식 −1) · `isZero()` · `leading()` · `operator[]` | 조회 |
| `evaluate(x)` / `operator()(x)` · `evaluateWithDerivative(x)` → `{p, p′}` | Horner |
| `derivative()` · `integral(c0 = 0)` · `definiteIntegral(a, b)` · `trimmed(tol)` | 미적분 · 작은 계수 제거 |
| `+ − *` (다항식 · 스칼라), `+= −= *=` · `multiply(a, b)` | 산술 |
| `divide(num, den)` → `MathResult<PolynomialDivision<T>{quotient, remainder}>` | 장제법, 0 으로 나누면 DivisionByZero |
| `realRoots()` → `MathResult<RealRoots<T>>` | 차수 ≤ 3, 그 이상 Unsupported (v0.2) |

---

## LinearAlgebra

### 형식

| 형식 | 요약 |
|---|---|
| `FixedVector<T, N>` | 집합체 `{elements}`, `x() y() z() w()`, `operator[]`, `size()`, `zero()` · `filled(v)` · `unit(i)`, `view()`, constexpr |
| `FixedMatrix<T, R, C>` | 행 우선 집합체, `operator()(r, c)`, `rows() cols()`, `identity()` · `zero()` · `filled` · `diagonal(v)` · `fromRows` · `fromColumns`, `row/col/setRow/setCol`, `view()` |
| `DynamicVector<T, Alloc>` | `(n)` · `(n, value)` · `{…}` · `(span)` · `(VectorView)`, `size() data() resize() fill() view() span()`, `pmr::DynamicVector<T>` |
| `DynamicMatrix<T, Alloc>` | `(r, c)` · `(r, c, value)` · `(r, c, {행 우선 값})`, `identity(n)` · `zero(r, c)` · `fromView(MatrixView)`, `operator()(r,c)` · `at(r,c)` (검사), `rows() cols() data() view() row(r) col(c) resize() fill()`, `pmr::DynamicMatrix<T>` |
| `VectorView<T>` | `(data, size, stride = 1)` · `(std::span)`, `operator[] size() stride() empty() isContiguous() subview(first, count) span()` |
| `MatrixView<T>` | `rowMajor(p, r, c)` · `columnMajor(p, r, c)` · `withOrder(p, r, c, StorageOrder)` · `(p, r, c, rowStride, colStride)`, `block(r0, c0, nr, nc)` · `transposed()` · `row(i)` · `col(j)` · `diagonal()`, `isContiguousRowMajor() isSquare()`, `toMdspan()` (`__cpp_lib_mdspan`) |
| `mayAlias(view, view)` | 두 뷰의 주소 범위가 겹치는가 |

### 연산자

- Fixed: `+ − ` (같은 형식), `* /` 스칼라, 행렬 × 행렬 · 행렬 × 벡터 (차원 불일치는 컴파일 오류), `==`.
- Dynamic: `+ − *` (차원 불일치는 `MATHORYTA_EXPECTS` 중단), 스칼라 `* /`, `==`. 검사 결과를 값으로 받으려면 아래 이름 있는 함수.

### 벡터 함수 (FixedVector · DynamicVector)

`dot` · `cross` (3D, 2D 는 스칼라) · `outer` · `hadamard` · `elementwiseDivide/Min/Max` · `map(v, f)` · `normSquared` · `norm` · `stableNorm` (넘침 안전) · `norm1` · `normInf` ·
`distance` · `distanceSquared` · `normalize` → `MathResult` (영벡터 DivisionByZero) · `lerp` · `project(a, onto)` → `MathResult` · `angle(a, b)` (Kahan 식, `MathResult`) · `orthogonalize` (Fixed) ·
`orthonormalizeColumns(DynamicMatrix&)` (수정 Gram–Schmidt, 계수 부족 시 DomainError).

### 뷰 커널 (`linalg/Operations.hpp`) — 할당 없음, `MathResult<void>`

| 함수 | 연산 |
|---|---|
| `addInto(a, b, out)` · `subtractInto` · `hadamardInto` · `scaleInto(a, s, out)` · `axpy(alpha, x, y)` | 원소 단위 (벡터 · 행렬 뷰). out == 입력 (정확히 같은 뷰) 이면 제자리 |
| `dot(VectorView, VectorView, policy)` → `MathResult<T>` · `norm2(v)` · `norm1(v)` · `normInf(v)` | 벡터 뷰 |
| `multiplyInto(A, B, C, alpha = 1, beta = 0)` · `multiplyInto(A, x, y)` | gemm · gemv. 출력이 입력과 겹치면 AliasingViolation |
| `transposeInto(A, out)` · `transposeInPlace(A)` (정사각) | 전치 |
| `trace(A)` · `norm(A, MatrixNorm)` (`One` · `Infinity` · `Frobenius` · `MaxAbs`) | |
| `swapRows` · `swapColumns` · `scaleRow` · `scaleColumn` · `addScaledRow` · `addScaledColumn` | 행 · 열 연산 (제자리) |

### 소유 형식 함수 → `MathResult<…>`

`add` · `subtract` · `multiply(A, B)` · `multiply(A, x)` · `hadamard` · `transpose` (항상 성공) · `trace` · `norm` · `dot` · `outer` · `cross` · `distance` · `normalize` · `project` · `angle`.

### 소거 (`linalg/Elimination.hpp`)

```cpp
struct EliminationOptions<T> { std::optional<T> pivotTolerance; };   // 없으면 정확한 0 만 특이
MathResult<T> determinant(MatrixView / DynamicMatrix);               T determinant(FixedMatrix<T, N, N>)   // N ≤ 3 닫힌 식
MathResult<DynamicMatrix<T>> inverse(const DynamicMatrix<T>&, EliminationOptions<T> = {});   // FixedMatrix 판도 있음
MathResult<DynamicMatrix<T>> solve(A, B);   MathResult<DynamicVector<T>> solve(A, b);   MathResult<FixedVector<T,N>> solve(FixedA, b)
std::size_t rank(MatrixView / DynamicMatrix, std::optional<T> tolerance = {});              // 완전 피벗
MathResult<T> conditionNumber(A, MatrixNorm = One);                                          // 특이 → +Inf
```
오류: 정사각이 아니거나 차원 불일치 → DimensionMismatch, 피벗 0 (또는 허용치 이하) → SingularMatrix, NaN/Inf 입력 (inverse · solve) → NonFiniteInput.

### Axiontela 상호 운용 (`linalg/AxiontelaInterop.hpp`, Axiontela::Math 필요)

`toFixed<T = float>(Vec2 | Vec3 | Vec4 | Quat | Mat4)` · `toAxiontela(FixedVector<float, 2|3|4> | FixedMatrix<float, 4, 4>)` · `toQuat(FixedVector<float, 4>)` · `rotationMatrix<T>(Quat)` → 3×3.
`Mat4` (열 우선) ↔ `FixedMatrix` (행 우선) 변환은 원소 (r, c) 의 값을 지킨다.

---

## Geometry

### 도형 (`geometry/Primitives.hpp`) — 값 타입, T: Real

`Point<T, N>` (= FixedVector), `Point2` · `Point3`, `Line{origin, direction}` · `Ray` · `Segment{a, b}` (각각 `at(t)`), `Plane{normal, offset}` (`fromPointNormal` · `fromPoints` → `MathResult`, `signedDistance(p)`),
`Triangle{a, b, c}`, `Ball{center, radius}` (`Circle` = Ball<T,2>, `Sphere` = Ball<T,3>), `Aabb{min, max}` (`Rectangle` = Aabb<T,2>; `empty()` · `fromPoints` · `isEmpty` · `center` · `size` · `halfExtents` · `contains` · `expand`), `Ellipse{center, semiAxisA, semiAxisB, rotation}` (`contains`).
다각형: `std::span<const Point2<T>>` (닫는 점 반복 없음).

### 질의 (`geometry/Queries.hpp`)

| 함수 | 반환 |
|---|---|
| `closestParameter(Line/Ray/Segment, p)` · `closestPoint(Line/Ray/Segment/Plane/Aabb/Triangle, p)` | 매개변수 · 점 |
| `closestPoints(Segment, Segment)` | `{s, t, onFirst, onSecond}` |
| `distance(…)` · `distanceSquared(…)` · `signedDistance(Plane | Ball, p)` | 거리 |
| `intersect(Ray, Plane)` · `intersect(Ray, Ball)` → `optional<T>` | 첫 교차 t ≥ 0 |
| `intersect(Ray, Aabb)` → `optional<RayInterval{tEnter, tExit}>` | 슬랩 |
| `intersect(Ray3, Triangle3)` → `optional<TriangleHit{t, u, v}>` | Möller–Trumbore, 양면 |
| `intersect(Segment3, Plane)` → `optional<T>` · `intersect(Line2, Line2)` → `optional<Point2>` · `intersect(Plane, Plane)` → `optional<Line3>` | |
| `overlaps(Aabb, Aabb)` · `overlaps(Ball, Ball)` · `overlaps(Ball, Aabb)` · `segmentsIntersect(Segment2, Segment2)` | bool |

### 측정 · 술어 (`geometry/Measure.hpp`)

`area(Triangle2/3 | Circle | Rectangle | Ellipse)` · `signedArea(Triangle2)` · `circumference(Circle)` · `surfaceArea(Sphere | Aabb3)` · `volume(Sphere | Aabb3)` · `signedVolume(a, b, c, d)` ·
`barycentric(Triangle, p)` → `MathResult<FixedVector<T,3>>` (퇴화 DomainError) ·
`polygonSignedArea` · `polygonArea` · `polygonPerimeter` · `polygonCentroid` → `MathResult` · `pointInPolygon` · `isConvex` (컴파일됨, StandardReal) ·
`orient2d` · `orient3d` · `inCircle` · `orientation(a, b, c)` → `Orientation{Clockwise, Collinear, CounterClockwise}` · `pointInTriangle`.

### 좌표계 (`geometry/Coordinates.hpp`)

`toPolar` · `fromPolar` · `toSpherical` · `fromSpherical` (ISO 80000-2: θ 극각, φ 방위각) · `toCylindrical` · `fromCylindrical` · `toRadians` · `toDegrees`.

---

## Statistics

입력: float · double · long double 의 연속 범위 (`RealRange` — vector · array · span · DynamicVector …). 결과 `MathResult<T>` (벡터 결과는 `MathResult<std::vector<T>>`).
`enum class VarianceKind { Sample /*기본, n−1*/, Population /*n*/ };`

| 범주 | 함수 |
|---|---|
| 중심 | `mean(x, policy)` · `weightedMean(x, w, policy)` · `geometricMean` · `harmonicMean` · `median` · `mode` |
| 산포 | `variance(x, kind, policy)` · `standardDeviation` · `standardError` · `range` · `minimum` · `maximum` |
| 위치 | `quantile(x, p)` (Hyndman–Fan 7) · `quantiles(x, ps)` · `percentile(x, pct)` |
| 형태 | `skewness(x, kind)` · `kurtosis(x, kind)` (초과 첨도) |
| 변환 | `zScores(x, kind)` · `normalizeMinMax(x)` · `movingAverage(x, window)` · `removeNonFinite(x)` (`std::vector<T>`) |
| 관계 (`Correlation.hpp`) | `covariance(x, y, kind)` · `pearson(x, y)` · `spearman(x, y)` · `ranks(x)` · `covarianceMatrix(MatrixView data, kind)` · `correlationMatrix(data)` → `DynamicMatrix` |
| 회귀 (`Regression.hpp`) | `linearRegression(x, y)` → `LinearFit{intercept, slope, rSquared, residualStandardError, count; predict(x)}` |
| 히스토그램 (`Histogram.hpp`) | `histogram(x, bins, lower, upper)` · `histogram(x, bins)` → `Histogram{lower, upper, counts, below, above, nonFinite; binCount() binWidth() binLower(i) binUpper(i) total()}` |
| 누적 (`RunningStatistics.hpp`) | `RunningStatistics<T>`: `add(x)` · `merge(other)` · `count() mean() min() max() variance(kind) standardDeviation(kind) skewness(kind) kurtosis(kind)` |

NaN 정책 · 최소 표본 수: [NUMERICS.md 3 장](architecture/NUMERICS.md), [algorithms/STATISTICS.md](algorithms/STATISTICS.md).
