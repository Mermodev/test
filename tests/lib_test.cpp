#include "../source/lib/Math/Math.h"
#include <array>

void Title(string Name){
  cout << "\n==================== " << Name << " ====================\n";
}

void Section(string Name){
  cout << "\n--- " << Name << " ---\n";
}

void PrintPoint(string Label, Point P){
  cout << Label << " = (" << P.x << ", " << P.y << ")\n";
}

void PrintVector(string Label, Vector2 V){
  cout << Label << " = (" << V.x << ", " << V.y << ")\n";
}

void CoreRounding(){
  Section("Rounding and clamping");
  cout << "Floor(-2.5) = " << Floor(Double(-2.5)) << ", Ceil(-2.5) = " << Ceil(Double(-2.5)) << '\n';
  cout << "Round(2.5) = " << Round(Double(2.5)) << ", Round(-2.5) = " << Round(Double(-2.5)) << '\n';
  cout << "Trunc(-2.7) = " << Trunc(Double(-2.7)) << ", Fract(3.25) = " << Fract(Double(3.25)) << '\n';
  cout << "Sign(-9) = " << Sign(-9) << ", Abs(-4) = " << Abs(-4) << '\n';
  cout << "Min(3, 8) = " << Min(3, 8) << ", Max(3.5, 2.0) = " << Max(3.5, 2.0) << '\n';
  cout << "Saturate(1.7) = " << Saturate(1.7) << '\n';
  cout << "Clamp(-3, 0, 10) = " << Clamp(-3, 0, 10) << '\n';
}

void CoreInterpolation(){
  Section("Interpolation and easing");
  cout << "InverseLerp(0, 200, 50) = " << InverseLerp(0.0, 200.0, 50.0) << '\n';
  cout << "Remap(7, 0, 10, 100, 200) = " << Remap(7.0, 0.0, 10.0, 100.0, 200.0) << '\n';
  cout << "MoveTowards(0, 10, 3) = " << MoveTowards(0.0, 10.0, 3.0) << '\n';
  cout << "MoveTowards(9, 10, 3) = " << MoveTowards(9.0, 10.0, 3.0) << '\n';
  for (int I = 0; I <= 4; I++){
    double T = I / 4.0;
    cout << "t=" << T << "  smooth=" << SmoothStep(T) << "  smoother=" << SmootherStep(T) << '\n';
  }
}

void CoreModulo(){
  Section("Wrapping and modulo");
  cout << "FloorMod(-7, 3) = " << FloorMod(-7.0, 3.0) << '\n';
  cout << "Wrap(370, 0, 360) = " << Wrap(370.0, 0.0, 360.0) << '\n';
  cout << "Wrap(-10, 0, 360) = " << Wrap(-10.0, 0.0, 360.0) << '\n';
  cout << "ReduceAngle(4*Pi) = " << ReduceAngle(4.0 * Pi) << '\n';
  cout << "WrapAngleTwoPi(-HalfPi) = " << WrapAngleTwoPi(-HalfPi) << '\n';
}

void CoreFloatChecks(){
  Section("Float checks");
  double Third = 1.0 / 3.0;
  cout << "Equal(0.1 + 0.2, 0.3) = " << Equal(Double(0.1 + 0.2), Double(0.3)) << '\n';
  cout << "IsZero(1e-12) = " << IsZero(Double(1e-12)) << '\n';
  cout << "IsFinite(1/3) = " << IsFinite(Double(Third)) << '\n';
  cout << "IsInfinite(Infinity) = " << IsInfinite(Infinity) << '\n';
  cout << "Greater(0.3, 0.1 + 0.2) = " << Greater(Double(0.3), Double(0.1 + 0.2)) << '\n';
  cout << "TolerantSign(1e-12) = " << TolerantSign(1e-12) << '\n';
}

void CoreTrig(){
  Section("Trigonometry with degrees");
  cout << "Sin(30 deg) = " << Sin(MakeDegree(30)) << '\n';
  cout << "Cos(60 deg) = " << Cos(MakeDegree(60)) << '\n';
  cout << "Tan(45 deg) = " << Tan(MakeDegree(45)) << '\n';
  cout << "Asin(0.5) in degrees = " << RadToDeg * Asin(0.5) << '\n';
  Degree Quarter = FromRadians(HalfPi);
  cout << "FromRadians(HalfPi) numeric = " << Quarter.numeric << " degrees\n";
  cout << "Atan2(1, -1) = " << Atan2(1.0, -1.0) << " rad\n";
  cout << "Hypot(3, 4) = " << Hypot(3.0, 4.0) << '\n';
}

void CoreLogs(){
  Section("Exponentials and logarithms");
  cout << "Exp(1) = " << Exp(1.0) << '\n';
  cout << "Log(E) = " << Log(E) << '\n';
  cout << "Log10(1000) = " << Log10(1000.0) << '\n';
  cout << "Log2(1024) = " << Log2(1024.0) << '\n';
  cout << "Pow(2.0, 0.5) = " << Pow(2.0, 0.5) << '\n';
  cout << "Cube(3) = " << Cube(3) << ", Square(1.5) = " << Square(1.5) << '\n';
}

void CoreConstants(){
  Section("Constants");
  cout << "Pi = " << Pi << '\n';
  cout << "Phi (golden ratio) = " << Phi << '\n';
  cout << "Sqrt2 = " << Sqrt2 << ", Sqrt3 = " << Sqrt3 << '\n';
  cout << "DegToRad * 180 = " << DegToRad * 180.0 << '\n';
}

void CoreChecked(){
  Section("Checked integer types");
  Short S(300);
  Integer I(100000);
  cout << "Short 300 * 2 = " << S * Short(2) << '\n';
  cout << "Integer 100000 * 3 = " << I * Integer(3) << '\n';
  cout << "Integer::max = " << Integer::max << '\n';
  cout << "Integer::bitLength = " << Integer::bitLength << '\n';
  cout << "Integer 7 * 1.5 = " << Integer(7) * 1.5 << '\n';
  cout << "Integer 17 % 5 = " << Integer(17) % Integer(5) << '\n';
  cout << "Integer 12 & 10 = " << (Integer(12) & Integer(10)) << '\n';
  cout << "Integer 2147483647 + 1 (logs overflow):\n";
  Integer Over = Integer(2147483647) + Integer(1);
  cout << "returned " << Over << '\n';
}

void CoreRandom(){
  Section("Random values");
  Random Gen(2024);
  vector<Integer> Deck;
  for (int I = 1; I <= 6; I++){
    Deck.push_back(Integer(I));
  }
  Gen.shuffle(Deck);
  cout << "Shuffled deck: ";
  for (int I = 0; I < (int)Deck.size(); I++){
    cout << Deck[I] << ' ';
  }
  cout << '\n';
  vector<string> Names;
  Names.push_back("red");
  Names.push_back("green");
  Names.push_back("blue");
  cout << "Random pick: " << Gen.pick(Names) << '\n';
  Double Unit = Gen.nextUnit();
  cout << "nextUnit in [0,1): " << (Unit >= 0.0 && Unit < 1.0) << '\n';
  cout << "chance(0.5) sample: " << Gen.chance(0.5) << '\n';
  cout << "nextBool sample: " << Gen.nextBool() << '\n';
}

void RandomDistribution(){
  Section("Weighted and normal sampling");
  Random Gen(7);
  vector<Double> Weights;
  Weights.push_back(Double(1.0));
  Weights.push_back(Double(0.0));
  Weights.push_back(Double(9.0));
  int Picked[3] = {0, 0, 0};
  for (int I = 0; I < 1000; I++){
    int Index = Gen.weightedIndex(Weights);
    if (Index >= 0){
      Picked[Index]++;
    }
  }
  cout << "Weights 1 : 0 : 9 over 1000 draws -> "
       << Picked[0] << ' ' << Picked[1] << ' ' << Picked[2] << '\n';
  Double Sum = 0.0;
  int Count = 2000;
  for (int I = 0; I < Count; I++){
    Sum = Sum + Gen.normal(Double(0.0), Double(1.0));
  }
  cout << "Mean of 2000 normal(0,1) samples: " << Sum / Double(Count) << '\n';
}

void TypesDemo(){
  Section("Number types side by side");
  Float F(1.5f);
  Double D(2.25);
  cout << "Float 1.5 * Double 2.25 = " << F * D << '\n';
  cout << "Double 2.25 root 2 = " << D.root(2) << '\n';
  cout << "Double 2.0 pow 10 = " << Double(2.0).pow(10) << '\n';
  cout << "Double raw = " << D.raw() << '\n';
  Short Small(-5);
  cout << "Short -5 less than 3: " << (Small < Short(3)) << '\n';
}

void CoreSection(){
  Title("CORE");
  CoreRounding();
  CoreInterpolation();
  CoreModulo();
  CoreFloatChecks();
  CoreTrig();
  CoreLogs();
  CoreConstants();
  CoreChecked();
  CoreRandom();
  RandomDistribution();
  TypesDemo();
}

void AlgebraIntegers(){
  Section("Integer theory");
  cout << "IsEven(14) = " << IsEven(Integer(14)) << ", IsOdd(14) = " << IsOdd(Integer(14)) << '\n';
  cout << "BitCount(255) = " << BitCount(Integer(255)) << '\n';
  cout << "IsPowerOfTwo(64) = " << IsPowerOfTwo(Integer(64)) << '\n';
  cout << "NextPowerOfTwo(100) = " << NextPowerOfTwo(Integer(100)) << '\n';
  cout << "PrevPowerOfTwo(100) = " << PrevPowerOfTwo(Integer(100)) << '\n';
  cout << "Isqrt(1000) = " << Isqrt(Integer(1000)) << '\n';
  cout << "Gcd(0, 9) = " << Gcd(Integer(0), Integer(9)) << '\n';
  cout << "Lcm(21, 6) = " << Lcm(Integer(21), Integer(6)) << '\n';
  cout << "Modulo(-7, 3) = " << Modulo(Integer(-7), Integer(3)) << '\n';
}

void AlgebraPrimes(){
  Section("Primes");
  cout << "IsPrime(1) = " << IsPrime(Integer(1)) << ", IsPrime(2) = " << IsPrime(Integer(2)) << '\n';
  cout << "IsPrime(1000000007) = " << IsPrime(Integer(1000000007)) << '\n';
  vector<Integer> Distinct = PrimeFactors(Integer(360));
  cout << "PrimeFactors(360): ";
  for (int I = 0; I < (int)Distinct.size(); I++){
    cout << Distinct[I] << ' ';
  }
  cout << '\n';
  vector<Integer> Full = Factorize(Integer(1001));
  cout << "Factorize(1001): ";
  for (int I = 0; I < (int)Full.size(); I++){
    cout << Full[I] << ' ';
  }
  cout << '\n';
  Integer Divisor = FindFactor(Integer(8051));
  cout << "FindFactor(8051) found " << Divisor << " (8051 = 83 * 97)\n";
}

void AlgebraCombinatorics(){
  Section("Combinatorics");
  cout << "Factorial(12) = " << Factorial(Integer(12)) << '\n';
  cout << "Permutations(6, 3) = " << Permutations(Integer(6), Integer(3)) << '\n';
  cout << "Binomial(52, 5) = " << Binomial(Integer(52), Integer(5)) << '\n';
  cout << "BinomialMod(100, 50, 1000003) = " << BinomialMod(Integer(100), Integer(50), Integer(1000003)) << '\n';
  cout << "FactorialMod(20, 1000003) = " << FactorialMod(Integer(20), Integer(1000003)) << '\n';
  cout << "Catalan(10) = " << Catalan(Integer(10)) << '\n';
  vector<Integer> Row = PascalRow(Integer(6));
  cout << "Pascal row 6: ";
  for (int I = 0; I < (int)Row.size(); I++){
    cout << Row[I] << ' ';
  }
  cout << '\n';
}

void AlgebraModular(){
  Section("Modular arithmetic");
  Integer Mod(1000000007);
  cout << "ModAdd(999999999, 5) = " << ModAdd(Integer(999999999), Integer(5), Mod) << '\n';
  cout << "ModSub(3, 10) = " << ModSub(Integer(3), Integer(10), Mod) << '\n';
  cout << "ModMul(123456, 654321) = " << ModMul(Integer(123456), Integer(654321), Mod) << '\n';
  cout << "ModPow(3, 200) = " << ModPow(Integer(3), Integer(200), Mod) << '\n';
  cout << "SafeModPow(3, 200) = " << SafeModPow(Integer(3), Integer(200), Mod) << '\n';
  cout << "ModInverse(3) = " << ModInverse(Integer(3), Mod) << '\n';
  cout << "ModDiv(10, 4) = " << ModDiv(Integer(10), Integer(4), Mod) << '\n';
  cout << "FibonacciMod(1000000, 97) = " << FibonacciMod(Long(1000000), Long(97)) << '\n';
}

void AlgebraFibonacci(){
  Section("Fibonacci sequence");
  cout << "First 12 Fibonacci numbers: ";
  for (int I = 0; I < 12; I++){
    cout << Fibonacci(Long(I)) << ' ';
  }
  cout << '\n';
  cout << "Fibonacci(-1) = " << Fibonacci(Long(-1)) << '\n';
}

void AlgebraFractions(){
  Section("Exact fractions");
  Fraction<Integer> A(3, 4), B(5, 6);
  cout << "3/4 + 5/6 = " << A + B << '\n';
  cout << "3/4 * 5/6 = " << A * B << '\n';
  cout << "3/4 / 5/6 = " << A / B << '\n';
  cout << "(3/4)^3 = " << A.pow(3) << '\n';
  cout << "reciprocal of 3/4 = " << A.reciprocal() << '\n';
  cout << "floor(7/2) = " << Fraction<Integer>(7, 2).floor() << ", ceil(7/2) = " << Fraction<Integer>(7, 2).ceil() << '\n';
  Fraction<Integer> Approx = Fraction<Integer>::approximate(3.14159265, Integer(100));
  cout << "approximate(pi, max denominator 100) = " << Approx << '\n';
  cout << "toDouble of 5/6 = " << B.toDouble() << '\n';
  cout << "Fraction 6/-8 reduced = " << Fraction<Integer>(6, -8) << '\n';
}

void AlgebraComplex(){
  Section("Complex numbers");
  Complex<Double> Z(3.0, 4.0);
  Complex<Double> W(1.0, -2.0);
  cout << "z + w = " << Z + W << '\n';
  cout << "z * w = " << Z * W << '\n';
  cout << "conjugate(z) = " << Z.conjugate() << '\n';
  cout << "|z| = " << Abs(Z) << ", norm(z) = " << Z.norm() << '\n';
  cout << "arg(z) = " << Z.arg() << " rad\n";
  Complex<Double> Unit = Complex<Double>::polar(1.0, HalfPi);
  cout << "polar(1, HalfPi) = " << Unit << '\n';
  Complex<Double> SquareRoot = Sqrt(Complex<Double>(-4.0, 0.0));
  cout << "sqrt(-4) = " << SquareRoot << '\n';
}

void AlgebraPolynomial(){
  Section("Polynomials");
  Polynomial P({1.0, -3.0, 2.0});
  Polynomial Q({0.0, 1.0});
  cout << "P(2) = " << P.evaluate(2.0) << ", degree = " << P.getDegree() << '\n';
  cout << "P * 3 at x=1 = " << (P * 3.0).evaluate(1.0) << '\n';
  cout << "(P * Q) at x=2 = " << (P * Q).evaluate(2.0) << '\n';
  cout << "(P + Q) at x=2 = " << (P + Q).evaluate(2.0) << '\n';
  Polynomial Fit = Polynomial::interpolate({0.0, 1.0, 2.0}, {1.0, 3.0, 7.0});
  cout << "Fit through (0,1), (1,3), (2,7) at x=5 = " << Fit.evaluate(5.0) << '\n';
  cout << "Coefficient of x^2 = " << Fit.getCoefficient(2) << '\n';
  cout << "Plot of P on [-1, 4]:\n";
  P.plot(cout, -1.0, 4.0, -2.0, 6.0, 30, 8);
}

void AlgebraSection(){
  Title("ALGEBRA");
  AlgebraIntegers();
  AlgebraPrimes();
  AlgebraCombinatorics();
  AlgebraModular();
  AlgebraFibonacci();
  AlgebraFractions();
  AlgebraComplex();
  AlgebraPolynomial();
}

void LinearBasics(){
  Section("Building matrices");
  Matrix<Double> A({{1.0, 2.0, 3.0}, {0.0, 1.0, 4.0}, {5.0, 6.0, 0.0}});
  cout << "A:\n" << A << '\n';
  cout << "Height = " << A.height << ", Width = " << A.width << '\n';
  cout << "Is square: " << A.isSquare() << '\n';
  cout << "Element (1, 2) = " << A.at(1, 2) << '\n';
  cout << "Transpose:\n" << A.transpose() << '\n';
  cout << "Trace = " << A.trace() << '\n';
  cout << "Identity 3:\n" << Matrix<Double>::identity(3) << '\n';
  cout << "Zero 2x2:\n" << Matrix<Double>::zero(2, 2) << '\n';
}

void LinearArithmetic(){
  Section("Matrix arithmetic");
  Matrix<Double> A({{1.0, 2.0}, {3.0, 4.0}});
  Matrix<Double> B({{0.0, 1.0}, {1.0, 0.0}});
  cout << "A + B:\n" << A + B << '\n';
  cout << "A - B:\n" << A - B << '\n';
  cout << "A * B:\n" << A * B << '\n';
  cout << "A * 2:\n" << A * 2.0 << '\n';
  cout << "-A:\n" << -A << '\n';
  cout << "A == A: " << (A == A) << ", A != B: " << (A != B) << '\n';
  vector<Double> V = A * vector<Double>{1.0, 1.0};
  cout << "A * (1, 1) = (" << V[0] << ", " << V[1] << ")\n";
  vector<Double> FirstRow = A.row(0);
  cout << "Row 0 of A = (" << FirstRow[0] << ", " << FirstRow[1] << ")\n";
  vector<Double> SecondColumn = A.column(1);
  cout << "Column 1 of A = (" << SecondColumn[0] << ", " << SecondColumn[1] << ")\n";
}

void LinearSolving(){
  Section("Determinant, inverse and solving");
  Matrix<Double> M({{4.0, 7.0}, {2.0, 6.0}});
  cout << "Determinant = " << M.determinant() << '\n';
  cout << "Inverse:\n" << M.inverse() << '\n';
  cout << "M * inverse(M):\n" << M * M.inverse() << '\n';
  Matrix<Double> System({{2.0, 1.0, -1.0}, {-3.0, -1.0, 2.0}, {-2.0, 1.0, 2.0}});
  vector<Double> Answer = System.solve(vector<Double>{8.0, -11.0, -3.0});
  cout << "3x3 system solution: x=" << Answer[0] << " y=" << Answer[1] << " z=" << Answer[2] << '\n';
  cout << "Determinant of 3x3 = " << System.determinant() << '\n';
}

void LinearPowers(){
  Section("Powers and swaps");
  Matrix<Double> Fib({{1.0, 1.0}, {1.0, 0.0}});
  cout << "Fib matrix ^ 10:\n" << Fib.power(10) << '\n';
  cout << "Fib matrix ^ -1:\n" << Fib.power(-1) << '\n';
  Matrix<Double> Swap({{1.0, 2.0}, {3.0, 4.0}});
  Swap.swapRows(0, 1);
  cout << "After swapping rows:\n" << Swap << '\n';
}

void LinearSection(){
  Title("LINEAR");
  LinearBasics();
  LinearArithmetic();
  LinearSolving();
  LinearPowers();
}

void GeometryPoints(){
  Section("Points and vectors");
  Point A(1.0, 2.0);
  Point B(4.0, 6.0);
  PrintPoint("A", A);
  PrintPoint("B", B);
  cout << "Distance A-B = " << A.distance(B) << '\n';
  cout << "Squared distance = " << A.distanceSquared(B) << '\n';
  Point Mid = Midpoint(A, B);
  PrintPoint("Midpoint", Mid);
  Point Turned = A;
  Turned.rotate(Point(0.0, 0.0), MakeDegree(90));
  PrintPoint("A rotated 90 deg around origin", Turned);
  Vector2 Offset = B - A;
  PrintVector("B - A", Offset);
  PrintPoint("A + offset", A + Offset);
  cout << "A < B (lexicographic): " << (A < B) << '\n';
}

void GeometryVectors(){
  Section("Vector operations");
  Vector2 U(3.0, 4.0);
  Vector2 V(-4.0, 3.0);
  cout << "Length of U = " << U.length() << '\n';
  cout << "Dot(U, V) = " << U.dot(V) << '\n';
  cout << "Cross(U, V) = " << U.cross(V) << '\n';
  PrintVector("Normalized U", U.normalized());
  PrintVector("Perpendicular of U", U.perpendicular());
  PrintVector("U rotated 90 deg", U.rotated(MakeDegree(90)));
  PrintVector("Reflect U on x axis normal", U.reflect(Vector2(0.0, 1.0)));
  PrintVector("Projection of U onto x axis", U.project(Vector2(1.0, 0.0)));
  PrintVector("U scaled to length 10", U.scaledTo(10.0));
  cout << "Angle of fromAngle(45 deg) = " << Vector2::fromAngle(MakeDegree(45)).angle() << " rad\n";
  cout << "Angle between U and V = " << U.angleBetween(V) << " rad\n";
}

void GeometryLines(){
  Section("Lines, rays and segments");
  Line L(Point(0.0, 0.0), Point(4.0, 4.0));
  cout << "Line y = x, distance from (0, 4) = " << L.distance(Point(0.0, 4.0)) << '\n';
  cout << "Signed distance of (0, 4) = " << L.signedDistance(Point(0.0, 4.0)) << '\n';
  cout << "Line contains (2, 2): " << L.contains(Point(2.0, 2.0), 1e-9) << '\n';
  Line Horizontal(Point(0.0, 3.0), Point(1.0, 3.0));
  cout << "Parallel to y = 3? " << L.isParallel(Horizontal, 1e-9) << '\n';
  Ray R(Point(0.0, 0.0), Vector2(1.0, 0.0));
  cout << "Ray contains (5, 0): " << R.contains(Point(5.0, 0.0), 1e-9) << '\n';
  cout << "Ray contains (-5, 0): " << R.contains(Point(-5.0, 0.0), 1e-9) << '\n';
  Segment S(Point(0.0, 0.0), Point(10.0, 0.0));
  cout << "Segment length = " << S.length() << '\n';
  PrintPoint("Segment at t=0.3", S.at(0.3));
  PrintPoint("Closest point on segment to (4, 7)", S.closestPoint(Point(4.0, 7.0)));
  cout << "Distance from (4, 7) to segment = " << S.distance(Point(4.0, 7.0)) << '\n';
}

void GeometryCircles(){
  Section("Circles and arcs");
  Circle C(Point(0.0, 0.0), 5.0);
  cout << "Circumference = " << C.circumference() << '\n';
  cout << "Contains (3, 3): " << C.contains(Point(3.0, 3.0)) << '\n';
  Circle Through = Circle::circumscribed(Point(0.0, 0.0), Point(4.0, 0.0), Point(0.0, 4.0));
  cout << "Circle through (0,0), (4,0), (0,4): center ("
       << Through.center.x << ", " << Through.center.y << "), radius " << Through.radius << '\n';
  Arc Quarter(Point(0.0, 0.0), 2.0, MakeDegree(0), MakeDegree(90));
  cout << "Quarter arc length = " << Quarter.length() << '\n';
  PrintPoint("Quarter arc end point", Quarter.endPoint());
  Arc ThreePoint = Arc::fromThreePoints(Point(1.0, 0.0), Point(0.0, 1.0), Point(-1.0, 0.0));
  cout << "Arc through 3 points sweep (radians) = " << ThreePoint.sweep << '\n';
}

void GeometryBoxes(){
  Section("Boxes and rectangles");
  AABB Box(Point(0.0, 0.0), Point(4.0, 3.0));
  cout << "AABB area = " << Box.area() << ", perimeter = " << Box.perimeter() << '\n';
  PrintPoint("AABB center", Box.center());
  cout << "Contains (2, 1): " << Box.contains(Point(2.0, 1.0)) << '\n';
  cout << "Distance from (7, 3) to box = " << Box.distance(Point(7.0, 3.0)) << '\n';
  AABB Other(Point(3.0, 2.0), Point(6.0, 6.0));
  cout << "Boxes overlap: " << Box.overlaps(Other) << '\n';
  AABB Merged = Box.merged(Other);
  cout << "Merged box area = " << Merged.area() << '\n';
  Rectangle Tilted(Point(0.0, 0.0), 4.0, 2.0, MakeDegree(45));
  cout << "Tilted rectangle area = " << Tilted.area() << '\n';
  cout << "Tilted contains origin: " << Tilted.contains(Point(0.0, 0.0)) << '\n';
  cout << "Tilted contains (5, 5): " << Tilted.contains(Point(5.0, 5.0)) << '\n';
}

void GeometryTriangles(){
  Section("Triangles");
  Triangle T(Point(0.0, 0.0), Point(6.0, 0.0), Point(0.0, 8.0));
  cout << "Area = " << T.area() << ", perimeter = " << T.perimeter() << '\n';
  PrintPoint("Centroid", T.centroid());
  PrintPoint("Circumcenter", T.circumcenter());
  PrintPoint("Incenter", T.incenter());
  PrintPoint("Orthocenter", T.orthocenter());
  cout << "Inradius = " << T.inradius() << '\n';
  array<Double, 3> Angles = T.angles();
  cout << "Angles in degrees: ";
  for (int I = 0; I < (int)Angles.size(); I++){
    cout << RadToDeg * Angles[I] << ' ';
  }
  cout << '\n';
  cout << "Contains (1, 1): " << T.contains(Point(1.0, 1.0)) << '\n';
  cout << "Counter clockwise: " << T.isCounterClockwise() << '\n';
}

void GeometryPolygons(){
  Section("Polygons");
  Polygon L({Point(0.0, 0.0), Point(4.0, 0.0), Point(4.0, 1.0), Point(1.0, 1.0), Point(1.0, 4.0), Point(0.0, 4.0)});
  cout << "L-shape area = " << L.area() << ", perimeter = " << L.perimeter() << '\n';
  cout << "L-shape convex? " << L.isConvex() << ", simple? " << L.isSimple() << '\n';
  cout << "Contains (3, 0.5): " << L.contains(Point(3.0, 0.5)) << '\n';
  cout << "Contains (3, 3): " << L.contains(Point(3.0, 3.0)) << '\n';
  PrintPoint("L-shape centroid", L.centroid());
  Polygon Square({Point(0.0, 0.0), Point(2.0, 0.0), Point(2.0, 2.0), Point(0.0, 2.0)});
  cout << "Square area = " << Square.area() << '\n';
  Square.scale(Point(0.0, 0.0), 3.0);
  cout << "After scale by 3, area = " << Square.area() << '\n';
  Square.rotate(Point(0.0, 0.0), MakeDegree(30));
  cout << "After rotating 30 deg, area = " << Square.area() << '\n';
}

void GeometryTransforms(){
  Section("Transforms");
  Transform2D Move = Transform2D::translation(Vector2(5.0, 0.0));
  Transform2D Turn = Transform2D::rotation(HalfPi);
  Transform2D Grow = Transform2D::scaling(2.0, 2.0);
  Point P(1.0, 0.0);
  PrintPoint("P", P);
  PrintPoint("P moved by (5,0)", Move.apply(P));
  PrintPoint("P rotated 90 deg", Turn.apply(P));
  PrintPoint("P scaled by 2", Grow.apply(P));
  Transform2D Combined = Move * Turn * Grow;
  PrintPoint("Scale, then rotate, then move", Combined.apply(P));
  PrintPoint("Undo combined transform", Combined.inverse().apply(Combined.apply(P)));
  cout << "Determinant of scale 2 = " << Grow.determinant() << '\n';
}

void GeometryDistanceAndIntersection(){
  Section("Distance and intersection");
  Circle C(Point(0.0, 0.0), 5.0);
  Line Cut(Point(-10.0, 3.0), Point(10.0, 3.0));
  vector<Point> Hits = Intersection(Cut, C);
  cout << "Line y = 3 meets circle r = 5 at " << Hits.size() << " points\n";
  for (int I = 0; I < (int)Hits.size(); I++){
    PrintPoint("  hit", Hits[I]);
  }
  Segment Wall(Point(-2.0, -2.0), Point(2.0, 2.0));
  Segment Fence(Point(-2.0, 2.0), Point(2.0, -2.0));
  vector<Point> Crossing = Intersection(Wall, Fence);
  cout << "Two diagonals cross at " << Crossing.size() << " point(s)\n";
  PrintPoint("  crossing", Crossing[0]);
  cout << "Segments intersect? " << Intersects(Wall, Fence) << '\n';
  Segment Far(Point(10.0, 10.0), Point(12.0, 12.0));
  cout << "Far segment intersects wall? " << Intersects(Wall, Far) << '\n';
  cout << "Distance wall to far segment = " << Distance(Wall, Far) << '\n';
  Polygon Box({Point(0.0, 0.0), Point(2.0, 0.0), Point(2.0, 2.0), Point(0.0, 2.0)});
  cout << "Point (1, 1) inside box? " << Intersects(Point(1.0, 1.0), Box) << '\n';
  cout << "Distance from circle to box = " << Distance(C, Box) << '\n';
}

void GeometryOrientation(){
  Section("Orientation tests");
  Point A(0.0, 0.0);
  Point B(4.0, 0.0);
  Point Above(2.0, 3.0);
  Point Below(2.0, -3.0);
  Point OnLine(8.0, 0.0);
  cout << "Above is left of A->B: " << LeftOf(A, B, Above) << '\n';
  cout << "Below is right of A->B: " << RightOf(A, B, Below) << '\n';
  cout << "Collinear (0,0), (4,0), (8,0): " << Collinear(A, B, OnLine) << '\n';
  cout << "Above and below on opposite sides: " << OppositeSide(A, B, Above, Below) << '\n';
  cout << "Above and above on same side: " << SameSide(A, B, Above, Above) << '\n';
}

void GeometryAlgorithms(){
  Section("Hulls, triangulation and decomposition");
  vector<Point> Cloud;
  Cloud.push_back(Point(0.0, 0.0));
  Cloud.push_back(Point(4.0, 0.0));
  Cloud.push_back(Point(4.0, 4.0));
  Cloud.push_back(Point(0.0, 4.0));
  Cloud.push_back(Point(2.0, 2.0));
  Cloud.push_back(Point(2.0, 0.0));
  Polygon Hull = ConvexHull(Cloud);
  cout << "Hull of 6 points has " << Hull.size() << " vertices, area " << Hull.area() << '\n';
  Polygon Star({Point(0.0, 0.0), Point(2.0, 1.0), Point(4.0, 0.0), Point(3.0, 2.0),
                Point(4.0, 4.0), Point(2.0, 3.0), Point(0.0, 4.0), Point(1.0, 2.0)});
  vector<Triangle> Pieces = Triangulate(Star);
  Double Total = 0.0;
  for (int I = 0; I < (int)Pieces.size(); I++){
    Total = Total + Pieces[I].area();
  }
  cout << "Star split into " << Pieces.size() << " triangles, areas sum to " << Total
       << " (star area " << Star.area() << ")\n";
  vector<Polygon> Convex = Decompose(Star);
  cout << "Star split into " << Convex.size() << " convex pieces\n";
  vector<Point> Sorted = AngularSort(Point(2.0, 2.0), Cloud);
  PrintPoint("First point after angular sort around (2,2)", Sorted[0]);
}

void GeometryShapesMisc(){
  Section("Ellipses and sectors");
  Ellipse E(Point(0.0, 0.0), 5.0, 3.0, MakeDegree(0));
  cout << "Ellipse area = " << E.area() << ", eccentricity = " << E.eccentricity() << '\n';
  cout << "Ellipse contains (4, 0): " << E.contains(Point(4.0, 0.0)) << '\n';
  Sector Slice(Point(0.0, 0.0), 6.0, MakeDegree(0), MakeDegree(60));
  cout << "Sector area = " << Slice.area() << ", arc length = " << Slice.arcLength() << '\n';
  PrintVector("Unit vector at 60 deg", Vector2::fromAngle(MakeDegree(60)));
}

void GeometrySection(){
  Title("GEOMETRY");
  GeometryPoints();
  GeometryVectors();
  GeometryLines();
  GeometryCircles();
  GeometryBoxes();
  GeometryTriangles();
  GeometryPolygons();
  GeometryTransforms();
  GeometryDistanceAndIntersection();
  GeometryOrientation();
  GeometryAlgorithms();
  GeometryShapesMisc();
}

void Finale(){
  Title("SUMMARY");
  cout << "Core: numbers, trig, checked types, random\n";
  cout << "Algebra: primes, combinatorics, modular math, fractions, complex, polynomials\n";
  cout << "Linear: matrices, solving, powers\n";
  cout << "Geometry: points, lines, circles, boxes, polygons, transforms, algorithms\n";
}

int main(){
  cout << boolalpha;
  cout << "Math library tour\n";
  CoreSection();
  AlgebraSection();
  LinearSection();
  GeometrySection();
  Finale();
  return 0;
}
