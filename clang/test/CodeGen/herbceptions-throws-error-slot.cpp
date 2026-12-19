// RUN: %clang -std=c++26 -fherbceptions -fno-exceptions -S -fdiscard-value-names -emit-llvm -o - %s | FileCheck %s
// RUN: %clang -std=c++26 -fherbceptions -fno-exceptions -S -o %t %s

// A throws function stages its error in a separate slot and moves it into the
// return location only in the epilogue. Writing the error into the return slot
// on the throw edge would clobber an NRVO object living there before the
// error edge's cleanups run its destructor.

struct Big {
  void *p;
  long long b, c, d;
  ~Big();
};

struct Small {
  void *p;
  long long b;
  ~Small();
};

// Indirect return: the error comes back in registers, and the destructor runs
// on the caller's sret object without that object having been overwritten.
// CHECK-LABEL: define {{.*}} @_Z1fDEiEb(ptr {{.*}}herbthrows_sret(%struct.Big)
// CHECK: %[[ES:.*]] = alloca i32, align 4, !coro.outside.frame
// CHECK: store i32 1, ptr %[[ES]]
// CHECK-NOT: store i32 1, ptr %0
// CHECK: call void @_ZN3BigD1Ev
// CHECK: ret { i32, i1 }
Big f(bool fail) return_failure{int} {
  Big v{nullptr, 2, 3, 4};
  if (fail)
    return_failure 1;
  return v;
}

// Direct return: cleanup destroys the NRVO object first, then the epilogue
// copies the staged error over the dead return slot.
// CHECK-LABEL: define {{.*}} @_Z1gDEiEb(
// CHECK: %[[ES2:.*]] = alloca i32, align 4, !coro.outside.frame
// CHECK: store i32 1, ptr %[[ES2]]
// CHECK: call void @_ZN5SmallD1Ev
// CHECK: call void @llvm.memcpy.p0.p0.i64(ptr {{.*}}, ptr {{.*}}%[[ES2]], i64 4
// CHECK: ret { %struct.Small, i1 }
Small g(bool fail) return_failure{int} {
  Small v{nullptr, 2};
  if (fail)
    return_failure 1;
  return v;
}
