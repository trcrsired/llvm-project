// RUN: %clang -std=c++26 -fherbceptions -fno-exceptions -S -fdiscard-value-names -emit-llvm -o - %s | FileCheck %s
// RUN: %clang -std=c++26 -fherbceptions -fno-exceptions -S -o %t %s

// A throws function's direct return slot is sized for max(T, E) and typed as
// the union representation, not as T. NRVO locals still have type T, so field
// accesses must use T's record layout. Laying them out with the union's type
// gives out-of-range field indices when T has more fields than the union
// (and crashes the backend).

struct S {
  int a;
  int b;
  int c;
};

// CHECK-LABEL: define {{.*}} @_Z1fDri(
// CHECK:         alloca { ptr, i64 }, align 8
// CHECK:         getelementptr inbounds nuw i8, ptr %2, i64 0
// CHECK:         getelementptr inbounds nuw i8, ptr %2, i64 4
// CHECK:         getelementptr inbounds nuw i8, ptr %2, i64 8
// CHECK:         ret { { ptr, i64 }, i1 }
S f(int x) throws {
  S v{x, x + 1, 2};
  v.a = x + 2;
  return v;
}
