# CipherColecoVision shared core interface

The C++17 shared library exposes the declarations in [`core/include`](../core/include), notably [`colecovision.h`](../core/include/colecovision.h). ## Integration

The frontend and tests link against this library. See the [build guide](BUILD_AND_VALIDATION.md) for shared-core and headless build targets.

## Interface stability
 This is a C++ interface, not a stable C ABI. ABI compatibility across releases is not guaranteed.
