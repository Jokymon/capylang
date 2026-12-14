# Test strategy

**Status**: Active

**Date**: 2025-06-20

## Summary

Testing of the compiler is a very important aspect for a stable development of the compiler from the very beginning.
Therefore it is important to have a testsuite which is easy and fast to run and easy to extend. The test cases should
focus on what matters most in the compiler - the language itself.

## Options

 * **Implementing tests in the language used for the compiler**. The current implementation language of Capylang is C++.
   Since a lot of compiler and language testing involves string operations and tooling automation (calling external
   tools), this would require a lot of C++-tool code.

   The advantage of this approach would be, that the amount of required languages would be kept lower. However to keep
   this advantage, the test would eventually need to migrated to Capylang.
 * **Implementing source code tests in Python**. Python is relatively easy to install, especially when using uv and is
   often already available on developers machines anyways. Python is also very platform independent and offers a lot of
   usefull tooling for text analysis, stdout/stderr capturing, running external applications etc. etc.

   The disadvantage is that apart from wasmtime (or any other WebAssembly runtime), a C++ compiler and CMake, there now
   is the need for yet an additional tooling combination of uv and Python.
 * **Implementing source code tests with a shell script language**. We already use some small helper shell scripts to
   simplify filesystem mounting when using a WebAssembly runtime to run the compiler. The most important being the
   `compile.ps1` and the `run.ps1` Powershell scripts. Since we already have such dependencies on shell scriptings, it
   would only be a small stretch to also use them for the testing harness.

   A disadvantage might be that shell scripts are much more operating system dependent. Even though Powershell is
   available for Linux and bash is available for Windows, both script environments are much more tied to their relative
   operating systems. Depending on the chosen script language, the scripts themselves can also become more complex and
   hard to read and maintain.

## Decision

For the main set of tests, the Python based approach with known good and bad source code cases is chosen. To simplify
setup and execution of these tests, the combination of `uv` and `pytest` is used. To keep the source code under test
closer to the Python test code, the source code is placed in the docstring of the test functions and automatically
extracted using a pytest fixture.

In some cases, the higher level Python-tests may not be focused enough. For these cases, tests in the implementation
language are to be used. For such unittests in C++ we use the "Catch2" unittest library.

### Consequences

 * Compiler development relies on a Python installation.
 * The capylang source code examples are embedded in Python code. This could makes access to a large collection of
   interesting code examples difficult. This is addressed with the tool `./tools/extract_samples.py` which gets all
   code samples embedded in the Python-tests and stores them in the `corpus` directory.