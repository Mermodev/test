# Math

Naming: objects and free functions are `PascalCase`, members of objects are `camelCase`.
Errors and undefined behaviour are reported with `LogError` (`Debug.h`, outside this folder) and return a safe value. Logging is chosen per entry by a type (0 info, 1 warning, 2 error, 3 critical) and a string of 9 fields written as `0` and `1` (time, elapsed, thread, library, function, place, variable types, names, values), for example `"000110011"`. It can be switched with compiler flags without changing code: `-DNODEBUGINFO` makes every call do nothing, `-DNODEBUG_INFO`, `-DNODEBUG_WARNING`, `-DNODEBUG_ERROR`, `-DNODEBUG_CRITICAL` do the same for one type, `-DDEBUG_NO_TIME`, `-DDEBUG_NO_VALUES` and the like remove one field, `-DDEBUG_NO_COLOR` turns colors off.
`<A, B, C> Arg` means the argument can be any one of those types. `<Number>` means any of Short, Integer, Long, Float, Double. `<Integral>` means Short, Integer or Long. `<Floating>` means Float or Double.

Headers: `Math.h` = `Numeric.h` + `Geo.h`. `Numeric.h` = Core, Algebra, Linear, Noise, Signal. `Geo.h` = Geometry, Curves, Algorithms. Noise, Signal and Curves are prepared but empty.

---

# Core (`Core/Core.h`)

## Objects

### Short, Integer, Long, Float, Double (`Type.h`)
Checked wrappers of int16, int32, int64, float and double. They support all arithmetic, bitwise (integral only), comparison and stream operators, mixing with each other and with standard types, and report overflow and division by zero with `LogError`.
- `x.raw()` returns the underlying standard value.
- `x.root(<Number> Degree)` returns the Degree-th root (Newton-Raphson). Errors on zero degree and on negative values with even degree.
- `x.pow(<Integral> Exponent)` returns x to the power Exponent (fast exponentiation, negative exponents give the inverse).
- `T::min`, `T::max`, `T::bitLength`, `T::isInteger` are constants of each type.

### Degree (`Trigonometry.h`)
Angle holding both units. Fields: `radians`, `numeric` (degrees). Created with `MakeDegree` or `FromRadians`.

### Random (`Random.h`)
Seedable generator (xoshiro256++ mixed with mt19937_64 and a final scramble). Works on all five number types.
- `Random()` seeds from the system. `Random(uint64_t Seed)` seeds deterministically.
- `bits()` returns 64 random bits.
- `chance(Double Probability)` returns true with the given probability in [0, 1].
- `next<T>()` returns a random value of T: full range for integral types, [0, 1) for floating types.
- `nextBool()` returns a random bool.
- `nextNormal()` returns a standard normal double (polar Box-Muller).
- `nextUnit()` returns a double in [0, 1).
- `normal(<Number> Mean, <Number> StdDev)` returns a normally distributed value of the same type (integers are rounded and clamped to the type).
- `normalClamped(<Number> Mean, <Number> StdDev, <Number> Low, <Number> High)` returns a normal value inside [Low, High].
- `pick(vector<T> Items)` returns a random element.
- `range(<Number> A, <Number> B)` returns a uniform value in [A, B] (integral, unbiased) or [A, B) (floating).
- `seed(uint64_t Seed)` reseeds the generator.
- `shuffle(vector<T>& Items)` shuffles in place.
- `weighted(vector<pair<T, W>> Items)` returns an element chosen by its weight.
- `weightedIndex(vector<W> Weights)` returns the chosen index, -1 on error.

## Constants (`Constants.h`)
`Pi`, `TwoPi`, `HalfPi`, `QuarterPi`, `SixthPi`, `TanTwelfthPi`, `InvPi`, `DegToRad`, `RadToDeg`, `E`, `Ln2`, `Ln10`, `InvLn2`, `InvLn10`, `Phi`, `Sqrt2`, `Sqrt3`, `InvSqrt2`, `Epsilon` (1e-9), `GeometryEpsilon` (1e-9), `Infinity`.

## Functions

Core::Abs(<Number> Arg1)
returns the absolute value.

Core::Acos(Double Arg1)
returns the arc cosine in radians. Argument must be in [-1, 1].

Core::Acosh(Double Arg1)
returns the inverse hyperbolic cosine. Argument must be at least 1.

Core::Asin(Double Arg1)
returns the arc sine in radians. Argument must be in [-1, 1].

Core::Asinh(Double Arg1)
returns the inverse hyperbolic sine.

Core::Atan(Double Arg1)
returns the arc tangent in radians.

Core::Atan2(Double Y, Double X)
returns the angle of the point (X, Y) in range [-Pi, Pi].

Core::Atanh(Double Arg1)
returns the inverse hyperbolic tangent. Argument must be in (-1, 1).

Core::Ceil(<Floating> Arg1)
returns the smallest whole number not lower than Arg1.

Core::Clamp(<Number> Val, <Number> Low, <Number> High)
returns Val limited to [Low, High].

Core::Cos(<Double, Degree> Arg1)
returns the cosine.

Core::Cosh(Double Arg1)
returns the hyperbolic cosine.

Core::Cot(<Double, Degree> Arg1)
returns the cotangent.

Core::Csc(<Double, Degree> Arg1)
returns the cosecant.

Core::Cube(<Number> Arg1)
returns Arg1 * Arg1 * Arg1.

Core::Equal(<Floating> Arg1, <Floating> Arg2, Double Tol = Epsilon)
returns true if the difference of the arguments is smaller than Tol.

Core::Exp(Double Arg1)
returns e to the power Arg1.

Core::Floor(<Floating> Arg1)
returns the largest whole number not greater than Arg1.

Core::FloorMod(Double Val, Double Mod)
returns Val modulo Mod with the sign of Mod (always in [0, Mod) for positive Mod).

Core::Fract(<Floating> Arg1)
returns Arg1 minus Floor(Arg1).

Core::FromRadians(Double Radians)
returns a Degree built from radians.

Core::GlobalRandom()
returns the shared Random object used by the Random* functions.

Core::Greater(<Floating> Arg1, <Floating> Arg2, Double Tol = Epsilon)
returns true if Arg1 is bigger than Arg2 by more than Tol.

Core::GreaterEqual(Double Arg1, Double Arg2, Double Tol = Epsilon)
returns true if Arg1 is not lesser than Arg2 within Tol.

Core::Hypot(Double X, Double Y)
returns sqrt(X*X + Y*Y) without overflow.

Core::InverseLerp(Double From, Double To, Double Val)
returns the Time for which Lerp(From, To, Time) equals Val.

Core::IsFinite(<Floating> Arg1)
returns true if Arg1 is neither NaN nor infinite.

Core::IsInfinite(<Floating> Arg1)
returns true if Arg1 is infinite.

Core::IsNan(<Floating> Arg1)
returns true if Arg1 is NaN.

Core::IsZero(<Floating> Arg1, Double Tol = Epsilon)
returns true if the absolute value of Arg1 is smaller than Tol.

Core::Lerp(<Number> From, <Number> To, <Number> Time)
returns From + (To - From) * Time.

Core::Lesser(<Floating> Arg1, <Floating> Arg2, Double Tol = Epsilon)
returns true if Arg1 is lower than Arg2 by more than Tol.

Core::LesserEqual(Double Arg1, Double Arg2, Double Tol = Epsilon)
returns true if Arg1 is not greater than Arg2 within Tol.

Core::Log(Double Arg1)
returns the natural logarithm. Argument must be positive.

Core::Log10(Double Arg1)
returns the base 10 logarithm.

Core::Log2(Double Arg1)
returns the base 2 logarithm.

Core::MakeDegree(Double Degrees)
returns a Degree built from degrees.

Core::Max(<Number> Arg1, <Number> Arg2)
returns the bigger argument.

Core::Min(<Number> Arg1, <Number> Arg2)
returns the smaller argument.

Core::MoveTowards(Double From, Double To, Double MaxStep)
returns From moved towards To by at most MaxStep.

Core::Positive(<Number> Arg1)
returns true if Arg1 is greater than 0.

Core::Pow(Double Base, Double Exponent)
returns Base to the power Exponent. Negative base needs an integer exponent.

Core::RandomNormal(<Number> Mean, <Number> StdDev)
returns a normal random value from the global generator.

Core::RandomNormalClamped(<Number> Mean, <Number> StdDev, <Number> Low, <Number> High)
returns a normal random value limited to [Low, High].

Core::RandomRange(<Number> A, <Number> B)
returns a uniform random value between A and B.

Core::RandomSeed(uint64_t Seed)
seeds the global generator.

Core::RandomValue<T>()
returns a random value of type T (see `Random::next`).

Core::RandomWeighted(vector<pair<T, W>> Items)
returns an element chosen by its weight.

Core::ReduceAngle(Double Radians)
returns the angle moved into [-Pi, Pi].

Core::Remap(Double Val, Double FromLow, Double FromHigh, Double ToLow, Double ToHigh)
returns Val moved from the first range to the second one.

Core::Round(<Floating> Arg1)
returns the nearest whole number, halves go away from zero.

Core::Saturate(<Number> Arg1)
returns Arg1 limited to [0, 1].

Core::Sec(<Double, Degree> Arg1)
returns the secant.

Core::Sign(<Number> Arg1)
returns -1, 0 or 1 depending on the sign.

Core::Sin(<Double, Degree> Arg1)
returns the sine.

Core::Sinh(Double Arg1)
returns the hyperbolic sine.

Core::SmootherStep(Double Time)
returns the smoother Hermite curve (6t^5 - 15t^4 + 10t^3) of Time limited to [0, 1].

Core::SmoothStep(Double Time)
returns the Hermite curve (3t^2 - 2t^3) of Time limited to [0, 1].

Core::Sqrt(Double Arg1)
returns the square root. Argument must not be negative.

Core::Square(<Number> Arg1)
returns Arg1 * Arg1.

Core::Tan(<Double, Degree> Arg1)
returns the tangent.

Core::Tanh(Double Arg1)
returns the hyperbolic tangent.

Core::TolerantSign(Double Arg1, Double Tol = Epsilon)
returns -1, 0 or 1, values closer to zero than Tol give 0.

Core::Trunc(<Floating> Arg1)
returns Arg1 with the fractional part removed.

Core::Wrap(Double Val, Double Low, Double High)
returns Val wrapped into [Low, High).

Core::WrapAngle(Double Radians)
returns the angle wrapped into [-Pi, Pi).

Core::WrapAngleTwoPi(Double Radians)
returns the angle wrapped into [0, 2*Pi).

---

# Algebra (`Algebra/Algebra.h`)

## Objects

### Complex<Float | Double> (`Complex.h`)
Complex number with fields `real`, `imag` and all arithmetic, comparison and stream operators.
- `Complex<T>::polar(Double Radius, Double Angle)` builds a number from polar form.
- `abs()` returns the modulus.
- `arg()` returns the angle in radians.
- `conjugate()` returns the conjugate.
- `norm()` returns real^2 + imag^2.
- `reciprocal()` returns 1 / the number.

### Fraction<Short | Integer | Long> (`Fraction.h`)
Always reduced fraction with a positive denominator. Supports all arithmetic, comparison and stream operators (`3/4`).
- `Fraction<T>::approximate(Double Value, T MaxDenominator)` returns the best continued-fraction approximation of Value.
- `abs()` returns the absolute value.
- `ceil()` returns the smallest whole number not lower than the fraction.
- `floor()` returns the largest whole number not greater than the fraction.
- `getDenominator()` returns the denominator.
- `getNumerator()` returns the numerator.
- `pow(Long Exponent)` returns the fraction to the power Exponent.
- `reciprocal()` returns denominator / numerator.
- `toDouble()` returns the value as Double.

### Montgomery (`Modular.h`)
Montgomery multiplication context for an odd 64-bit modulus.
- `Montgomery(Long Mod)` builds the context. Mod must be odd and greater than 1.
- `fromForm(Long Value)` converts from Montgomery form.
- `getModulus()` returns the modulus.
- `isValid()` returns true if the context was built correctly.
- `modMultiply(Long A, Long B)` returns A * B mod Mod for plain numbers.
- `multiply(Long A, Long B)` multiplies two numbers that are in Montgomery form.
- `one()` returns 1 in Montgomery form.
- `power(Long Base, Long Exponent)` returns Base^Exponent mod Mod for plain numbers.
- `toForm(Long Value)` converts to Montgomery form.

### Polynomial (`Polynomial.h`)
Polynomial with Double coefficients (index = power) with `+`, `-`, `*` (polynomial or Double) and stream operators.
- `Polynomial(vector<Double> Coefficients)` builds from coefficients, lowest power first.
- `Polynomial::interpolate(vector<Double> X, vector<Double> Y)` returns the Lagrange polynomial through the points.
- `evaluate(Double X)` returns the value at X.
- `getCoefficient(int Index)` returns the coefficient of x^Index, 0 outside the range.
- `getDegree()` returns the degree.
- `plot(ostream& Out, Double XMin, Double XMax, Double YMin, Double YMax, int Width, int Height)` draws the graph in text.

## Functions

Algebra::Abs(Complex<T> Arg1)
returns the modulus of the complex number.

Algebra::Binomial(<Integral> N, <Integral> K)
returns N choose K. Errors on negative arguments and overflow.

Algebra::BinomialMod(<Integral> N, <Integral> K, <Integral> Mod)
returns N choose K modulo a prime Mod (Lucas theorem).

Algebra::BitCount(<Integral> Arg1)
returns the number of set bits.

Algebra::Catalan(<Integral> N)
returns the N-th Catalan number.

Algebra::Conjugate(Complex<T> Arg1)
returns the conjugate.

Algebra::Cos(Complex<T> Arg1)
returns the complex cosine.

Algebra::Exp(Complex<T> Arg1)
returns e to the power Arg1.

Algebra::ExtendedGcd(<Integral> Arg1, <Integral> Arg2)
returns the pair (x, y) with Arg1*x + Arg2*y = Gcd(Arg1, Arg2).

Algebra::Factorial(<Integral> N)
returns N!. Errors on negative N and overflow.

Algebra::FactorialMod(<Integral> N, <Integral> Mod)
returns N! modulo Mod.

Algebra::Factorize(<Integer, Short, Long> Arg1)
returns all prime factors in ascending order, with repetition. Argument must be at least 2.

Algebra::Fibonacci(Long N)
returns the N-th Fibonacci number using matrix powering. N must be in [-92, 92].

Algebra::FibonacciMod(Long N, Long Mod)
returns the N-th Fibonacci number modulo Mod using matrix powering.

Algebra::FindFactor(<Integer, Long> Arg1)
returns a non-trivial divisor of a composite number (Pollard rho).

Algebra::Gcd(<Integral> Arg1, <Integral> Arg2)
returns the greatest common divisor. Arguments must not be negative.

Algebra::IsEven(<Integral> Arg1)
returns true if Arg1 is even.

Algebra::IsOdd(<Integral> Arg1)
returns true if Arg1 is odd.

Algebra::IsPowerOfTwo(<Integral> Arg1)
returns true if Arg1 is a power of two.

Algebra::IsPrime(<Integer, Short, Long> Arg1)
returns true if the number is prime and false if its not (deterministic Miller-Rabin).

Algebra::Isqrt(<Integral> Arg1)
returns the integer square root rounded down.

Algebra::Lcm(<Integral> Arg1, <Integral> Arg2)
returns the least common multiple. Arguments must be positive.

Algebra::Log(Complex<T> Arg1)
returns the principal complex logarithm.

Algebra::ModAdd(<Integral> Arg1, <Integral> Arg2, <Integral> Mod)
returns (Arg1 + Arg2) mod Mod without overflow.

Algebra::ModDiv(<Integral> Arg1, <Integral> Arg2, <Integral> Mod)
returns Arg1 / Arg2 mod Mod. Arg2 must be invertible.

Algebra::ModInverse(<Integral> Arg1, <Integral> Mod)
returns the inverse of Arg1 modulo Mod, or 0 with an error if it does not exist.

Algebra::ModMul(<Integral> Arg1, <Integral> Arg2, <Integral> Mod)
returns (Arg1 * Arg2) mod Mod without overflow.

Algebra::ModPow(<Integral> Base, <Integral> Exponent, <Integral> Mod)
returns Base^Exponent mod Mod.

Algebra::ModSub(<Integral> Arg1, <Integral> Arg2, <Integral> Mod)
returns (Arg1 - Arg2) mod Mod.

Algebra::Modulo(<Integral> Arg1, <Integral> Mod)
returns Arg1 mod Mod, always in [0, Mod).

Algebra::NextPowerOfTwo(<Integral> Arg1)
returns the smallest power of two greater than Arg1.

Algebra::PascalRow(<Integral> N)
returns the N-th row of Pascal's triangle.

Algebra::Permutations(<Integral> N, <Integral> K)
returns the number of ordered selections of K from N.

Algebra::Pow(Complex<T> Base, Complex<T> Exponent)
returns Base to the power Exponent.

Algebra::PrevPowerOfTwo(<Integral> Arg1)
returns the biggest power of two lower than Arg1.

Algebra::PrimeFactors(<Integer, Short, Long> Arg1)
returns the distinct prime factors in ascending order.

Algebra::SafeModMul(<Integral> Arg1, <Integral> Arg2, <Integral> Mod)
same as ModMul.

Algebra::SafeModPow(<Integral> Base, <Integral> Exponent, <Integral> Mod)
same as ModPow, but uses Montgomery multiplication when Mod is odd.

Algebra::Sin(Complex<T> Arg1)
returns the complex sine.

Algebra::Sqrt(Complex<T> Arg1)
returns the principal complex square root.

---

# Linear (`Linear/Linear.h`)

## Objects

### Matrix<T> (`Matrix.h`)
Dense matrix of any number type, fields `height`, `width`, `values`. Supports `+`, `-`, `*` with scalars and matrices, matrix times `vector<T>`, unary `-`, `==`, `!=` and stream output.
- `Matrix()` builds a 1x1 zero matrix.
- `Matrix(vector<vector<T>> Values)` builds from rows.
- `Matrix(int Height, int Width)` builds a zero matrix.
- `Matrix<T>::identity(int Size)` returns the identity matrix.
- `Matrix<T>::zero(int Height, int Width)` returns a zero matrix.
- `at(int Row, int Col)` or `(Row, Col)` returns a reference to the element.
- `column(int Col)` returns a column as a vector.
- `determinant()` returns the determinant (square matrices).
- `inverse()` returns the inverse. Errors on non-square and singular matrices.
- `isSquare()` returns true if height equals width.
- `power(Long Exponent)` returns the matrix to the power Exponent (negative uses the inverse).
- `row(int Row)` returns a row as a vector.
- `solve(Matrix Right)` or `solve(vector<T> Right)` solves `this * X = Right`.
- `swapRows(int Row1, int Row2)` swaps two rows.
- `trace()` returns the sum of the diagonal.
- `transpose()` returns the transposed matrix.

---

# Geometry (`Geometry/Geometry.h`)

All geometry is 2D and uses Double. Every shape supports `==`, `!=` (with `GeometryEpsilon`) and translation with `+`, `-` by a Vector2 where listed in the object.

## Objects

### AABB (`AABB.h`)
Axis aligned box with fields `min`, `max`.
- `AABB(Point A, Point B)` builds the box containing both points.
- `AABB::fromCenter(Point Center, Vector2 HalfSize)` builds from center and half size.
- `AABB::fromPoints(vector<Point> Points)` builds the box around all points.
- `area()`, `perimeter()`, `width()`, `height()`, `size()`, `center()` return the measures.
- `closestPoint(Point P)` returns the closest point of the box.
- `contains(Point P)` or `contains(AABB Other)` tests containment.
- `corners()` returns the 4 corners.
- `distance(Point P)` returns the distance to the box (0 inside).
- `expanded(Double Amount)` returns the box grown by Amount on every side.
- `expandToInclude(Point P)` grows the box to include P.
- `intersection(AABB Other)` returns the overlapping box.
- `merged(AABB Other)` returns the box containing both.
- `overlaps(AABB Other)` tests overlap.

### Arc (`Arc.h`)
Part of a circle, fields `center`, `radius`, `startAngle`, `sweep` (positive = counter clockwise).
- `Arc(Point Center, Double Radius, <Double, Degree> StartAngle, <Double, Degree> Sweep)` builds the arc.
- `Arc::fromThreePoints(Point A, Point B, Point C)` builds the arc from A through B to C.
- `bounds()` returns the bounding AABB.
- `chord()` returns the Segment between the ends.
- `circle()` returns the full Circle.
- `closestPoint(Point P)` returns the closest point on the arc.
- `contains(Point P, Double Tol)` tests if P lies on the arc.
- `containsAngle(Double Radians)` tests if the angle is inside the sweep.
- `distance(Point P)` returns the distance to the arc.
- `endAngle()`, `endPoint()`, `startPoint()`, `midPoint()` return the ends.
- `length()` returns the arc length.
- `pointAt(Double Time)` returns the point at Time in [0, 1] along the arc.
- `rotate(Double Radians)` or `rotate(Point Pivot, Double Radians)` rotates the arc.

### Circle (`Circle.h`)
Fields `center`, `radius`.
- `Circle(Point Center, Double Radius)` builds the circle.
- `Circle::circumscribed(Point A, Point B, Point C)` returns the circle through three points.
- `Circle::fromDiameter(Point A, Point B)` returns the circle with AB as diameter.
- `area()`, `circumference()`, `diameter()` return the measures.
- `bounds()` returns the bounding AABB.
- `closestPoint(Point P)` returns the closest point of the outline.
- `contains(Point P)` tests if P is inside or on the circle.
- `distance(Point P)` returns the distance to the disk (0 inside).
- `onBoundary(Point P, Double Tol)` tests if P is on the outline.
- `pointAt(Double Radians)` returns the point of the outline at the angle.

### Ellipse (`Ellipse.h`)
Fields `center`, `radiusX`, `radiusY`, `rotation` (radians).
- `Ellipse(Point Center, Double RadiusX, Double RadiusY, <Double, Degree> Rotation)` builds the ellipse.
- `area()`, `circumference()` (approximation), `eccentricity()` return the measures.
- `axisX()`, `axisY()` return the unit axes.
- `bounds()` returns the bounding AABB.
- `closestBoundaryPoint(Point P)` returns the closest point of the outline.
- `closestPoint(Point P)` returns the closest point of the filled ellipse.
- `contains(Point P)` tests if P is inside.
- `distance(Point P)` returns the distance to the filled ellipse.
- `foci()` returns the two foci.
- `fromLocal(Point P)` / `toLocal(Point P)` convert between world and ellipse coordinates.
- `pointAt(Double Radians)` returns the outline point at the parameter angle.
- `rotate(Double Radians)` or `rotate(Point Pivot, Double Radians)` rotates the ellipse.

### Line (`Line.h`)
Infinite line, fields `origin`, `direction`.
- `Line(Point A, Point B)` or `Line(Point Origin, Vector2 Direction)` builds the line.
- `angle()` returns the direction angle.
- `at(Double Time)` returns `origin + direction * Time`.
- `closestPoint(Point P)` returns the closest point on the line.
- `contains(Point P, Double Tol)` tests if P is on the line.
- `distance(Point P)` returns the distance to the line.
- `isParallel(Line Other, Double Tol)` tests parallelism.
- `isValid()` tests that the direction is not zero.
- `normal()` returns the unit normal.
- `parameterOf(Point P)` returns the Time of the closest point.
- `rotate(<Double, Degree> Angle)` or `rotate(Point Pivot, <Double, Degree> Angle)` rotates the line.
- `signedDistance(Point P)` returns the distance, positive on the left.

### Point (`Point.h`)
Position, fields `x`, `y`. `Point + Vector2`, `Point - Vector2` give a Point, `Point - Point` gives a Vector2, `*` and `/` by Double, `<` lexicographic.
- `Point(Double X, Double Y)` builds a point.
- `approxEquals(Point Other, Double Tol)` compares with tolerance.
- `coordinates()` returns `pair<Double, Double>`.
- `distance(Point Other)`, `distanceSquared(Point Other)` return the distance.
- `rotate(Point Pivot, <Double, Degree> Angle)` rotates around Pivot.
- `toVector()` converts to Vector2.

### Polygon (`Polygon.h`)
Convex or concave polygon, field `vertices`. Can be built from a vertex list, Triangle, AABB or Rectangle.
- `area()`, `perimeter()`, `signedArea()`, `centroid()` return the measures.
- `bounds()` returns the bounding AABB.
- `closestBoundaryPoint(Point P)`, `closestPoint(Point P)` return the closest point of the outline / of the filled polygon.
- `contains(Point P)` tests if P is inside or on the boundary.
- `distance(Point P)` returns the distance to the filled polygon.
- `edge(int Index)`, `vertex(int Index)`, `size()` access the parts.
- `fan()` returns a triangle fan (convex polygons only).
- `isConvex()`, `isCounterClockwise()`, `isSimple()`, `isValid()` classify the polygon.
- `makeCounterClockwise()`, `reverse()` change the vertex order.
- `onBoundary(Point P, Double Tol)` tests if P is on the outline.
- `rotate(Point Pivot, <Double, Degree> Angle)`, `scale(Point Pivot, Double Factor)` transform in place.

### Ray (`Ray.h`)
Half line, fields `origin`, `direction`.
- `Ray(Point Origin, Vector2 Direction)` builds the ray.
- `at(Double Time)` returns the point at Time >= 0.
- `closestPoint(Point P)`, `distance(Point P)`, `contains(Point P, Double Tol)` as for Line but on the half line.
- `rotate(<Double, Degree> Angle)` or `rotate(Point Pivot, <Double, Degree> Angle)` rotates the ray.
- `toLine()` returns the full Line.

### Rectangle (`Rectangle.h`)
Oriented rectangle, fields `center`, `width`, `height`, `rotation` (radians).
- `Rectangle(Point Center, Double Width, Double Height, <Double, Degree> Rotation)` builds it.
- `Rectangle::fromAABB(AABB Box)` converts a box.
- `area()`, `perimeter()`, `diagonal()` return the measures.
- `axisX()`, `axisY()` return the unit axes.
- `bounds()` returns the bounding AABB.
- `closestPoint(Point P)`, `distance(Point P)`, `contains(Point P)` work on the filled rectangle.
- `corners()`, `edges()` return the 4 corners / segments.
- `fromLocal(Point P)` / `toLocal(Point P)` convert between world and rectangle coordinates.
- `rotate(<Double, Degree> Angle)` or `rotate(Point Pivot, Double Radians)` rotates it.

### Sector (`Sector.h`)
Pie slice, fields `center`, `radius`, `startAngle`, `sweep`.
- `Sector(Point Center, Double Radius, <Double, Degree> StartAngle, <Double, Degree> Sweep)` builds it.
- `area()`, `arcLength()`, `perimeter()`, `centroid()` return the measures.
- `arc()`, `circle()` return the outer Arc / Circle.
- `bounds()` returns the bounding AABB.
- `closestPoint(Point P)`, `distance(Point P)`, `contains(Point P)` work on the filled sector.
- `rotate(Double Radians)` or `rotate(Point Pivot, Double Radians)` rotates it.

### Segment (`Segment.h`)
Fields `a`, `b`.
- `Segment(Point A, Point B)` builds it.
- `at(Double Time)` returns the point at Time in [0, 1].
- `center()`, `direction()`, `length()`, `lengthSquared()`, `normal()` return the measures.
- `closestPoint(Point P)`, `distance(Point P)`, `contains(Point P, Double Tol)` test against a point.
- `rotate(<Double, Degree> Angle)` (around `a`) or `rotate(Point Pivot, <Double, Degree> Angle)` rotates it.
- `toLine()`, `toRay()` convert it.

### Transform2D (`Transform2D.h`)
Affine transform, fields `a, b, c, d, tx, ty`. `A * B` applies B first.
- `Transform2D::fromMatrix(Matrix<Double> M)` reads a 3x3 matrix.
- `Transform2D::identity()` returns the identity.
- `Transform2D::rotation(Double Radians)` or `rotation(Double Radians, Point Pivot)` returns a rotation.
- `Transform2D::scaling(Double ScaleX, Double ScaleY)` or `scaling(ScaleX, ScaleY, Point Pivot)` returns a scaling.
- `Transform2D::shear(Double ShearX, Double ShearY)` returns a shear.
- `Transform2D::translation(Vector2 Offset)` returns a translation.
- `apply(Point P)` / `apply(Vector2 V)` transforms a point / a vector (no translation).
- `determinant()` returns the determinant.
- `inverse()` returns the inverse transform.
- `rotated(Double Radians)`, `scaled(Double X, Double Y)`, `translated(Vector2 Offset)` return the transform with an extra step applied after it.
- `toMatrix()` returns the 3x3 matrix.

### Triangle (`Triangle.h`)
Fields `a`, `b`, `c`.
- `Triangle(Point A, Point B, Point C)` builds it.
- `angles()` returns the 3 angles.
- `area()`, `signedArea()`, `perimeter()`, `inradius()` return the measures.
- `barycentric(Point P)` returns the barycentric coordinates of P.
- `bounds()` returns the bounding AABB.
- `centroid()`, `circumcenter()`, `incenter()`, `orthocenter()` return the centers.
- `circumcircle()`, `incircle()` return the circles.
- `closestPoint(Point P)`, `distance(Point P)`, `contains(Point P)` work on the filled triangle.
- `edges()` returns the 3 segments.
- `isCounterClockwise()`, `isDegenerate()` classify it.
- `rotate(Point Pivot, <Double, Degree> Angle)` rotates it.

### Vector2 (`Vector2.h`)
Direction or offset, fields `x`, `y`. Supports `+`, `-`, `*` and `/` by Double, unary `-`, compound assignment and stream operators.
- `Vector2(Double X, Double Y)` builds it.
- `Vector2::fromAngle(<Double, Degree> Angle)` returns the unit vector at the angle.
- `angle()` returns the angle from the x axis.
- `angleBetween(Vector2 Other)` returns the signed angle to Other.
- `approxEquals(Vector2 Other, Double Tol)`, `isZero(Double Tol)` compare with tolerance.
- `clampedLength(Double MaxLength)` returns the vector with its length limited.
- `cross(Vector2 Other)`, `dot(Vector2 Other)` return the products.
- `distance(Vector2 Other)`, `distanceSquared(Vector2 Other)` return the distance of the end points.
- `length()`, `lengthSquared()` return the length.
- `normalize()` normalizes in place. `normalized()` returns the unit vector.
- `perpendicular()` returns the vector rotated 90 degrees counter clockwise.
- `project(Vector2 Onto)`, `reject(Vector2 From)`, `reflect(Vector2 Normal)` return the projection, the rest and the reflection.
- `rotate(<Double, Degree> Angle)` rotates in place. `rotated(<Double, Degree> Angle)` returns the rotated vector.
- `scaledTo(Double NewLength)` returns the vector with the given length.

## Types

Geometry::Direction
enum with values `Collinear`, `Clockwise`, `CounterClockwise`, returned by `Orientation`.

## Functions

Geometry::Abs(Vector2 Arg1)
returns the vector with absolute components.

Geometry::Collinear(Point A, Point B, Point C)
returns true if the three points lie on one line.

Geometry::Cross(Vector2 A, Vector2 B)
returns the 2D cross product `A.x*B.y - A.y*B.x`.

Geometry::Distance(<Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector> Arg1, <same list> Arg2)
returns the shortest distance between the shapes, 0 if filled shapes overlap. Supported pairs: Point with any shape; Line/Ray/Segment with each other, with Circle, and with AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes (AABB, Rectangle, Triangle, Polygon) with each other.

Geometry::Dot(Vector2 A, Vector2 B)
returns the dot product.

Geometry::Intersection(<Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc> Arg1, <same list> Arg2)
returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.

Geometry::Intersects(<Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector> Arg1, <same list> Arg2)
returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.

Geometry::LeftOf(Point A, Point B, Point C)
returns true if C is on the left of the directed line A to B.

Geometry::Max(Vector2 A, Vector2 B)
returns the component-wise maximum.

Geometry::Midpoint(Point A, Point B)
returns the point halfway between A and B.

Geometry::Min(Vector2 A, Vector2 B)
returns the component-wise minimum.

Geometry::Normalized(Vector2 Arg1)
returns the unit vector.

Geometry::OppositeSide(Point A, Point B, Point C, Point D)
returns true if C and D are on opposite sides of the line AB.

Geometry::Orientation(Point A, Point B, Point C)
returns the `Direction` of the turn A to B to C.

Geometry::RightOf(Point A, Point B, Point C)
returns true if C is on the right of the directed line A to B.

Geometry::Rotate(<Line, Ray, Segment> Arg1, <Double, Degree> Angle)
returns the shape rotated around its origin (for Segment: around `a`).

Geometry::RotateOrigin(<Point, Line, Ray, Segment> Arg1, Point Origin, <Double, Degree> Angle)
returns the shape rotated around Origin.

Geometry::Rotated(Vector2 Arg1, <Double, Degree> Angle)
returns the rotated vector.

Geometry::SameSide(Point A, Point B, Point C, Point D)
returns true if C and D are strictly on the same side of the line AB.

Geometry::Sign(Vector2 Arg1)
returns the vector of signs of the components.

---

# Algorithms (`Algorithms/Algorithms.h`)

Holds `AngularSort.h`, `ConvexHull.h`, `Triangulation.h` and `Decomposition.h`. Polygon algorithms expect simple polygons (no self-intersection, no holes), in either vertex order unless stated.

## Functions

Algorithms::AngularSort(Point Origin, vector<Point> Vertices)
returns the vertices sorted clockwise by angle around Origin, starting from straight up. Points at the same angle are ordered nearest first. The returned points keep their original coordinates. Runs in O(N log N).

Algorithms::AngularSort(Polygon Input)
returns the vertices of the polygon sorted like the previous overload, around the centroid of the polygon.

Algorithms::InPlaceAngularSort(Polygon& Input)
sorts the vertices of the polygon in place, around its centroid.

Algorithms::ConvexHull(<vector<Point>, Polygon> Arg1)
returns the convex hull as a clockwise Polygon. Angular sort around the mean of the points, then one stack scan, O(N log N). Points lying on a hull edge are dropped. Fewer than 3 points are returned as they are, and collinear input gives the two extreme points.

Algorithms::Decompose(<vector<Point>, Polygon> Arg1)
returns `vector<Polygon>` of counter clockwise convex pieces covering the polygon. Triangulates and then merges neighbouring pieces while they stay convex (Hertel-Mehlhorn), so the number of pieces is at most 4 times the minimum. Pieces may contain 180 degree vertices.

Algorithms::Triangulate(<vector<Point>, Polygon> Arg1)
returns `vector<Triangle>` of counter clockwise triangles covering the polygon (ear clipping, O(N^2) worst case). Errors on polygons that are not simple and returns the triangles found so far.

Algorithms::TriangulateIndices(vector<Point>& Vertices)
returns `vector<array<int, 3>>` of vertex index triples for a counter clockwise vertex list. Used by `Triangulate` and `Decompose`.
