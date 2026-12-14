# Capylang AoT launcher

This Rust project builds a native `capylang` executable containing both a
Wasmtime WASI Preview 1 runtime and an ahead-of-time compiled image of the
Capylang compiler.

Build `build/capylang.wasm` from the repository root first, then build the
launcher:

```shell
cargo build --release --manifest-path capylang-aot/Cargo.toml
```

The resulting executable is
`capylang-aot/target/release/capylang` (`capylang.exe` on Windows). It accepts
the same arguments as `capylang.wasm`:

```shell
capylang-aot/target/release/capylang -i examples/example.capy -o examples/example.wasm
```

The build script reads `build/capylang.wasm` by default. Set
`CAPYLANG_COMPILER_WASM` to use another module; relative paths are resolved
from this directory. The selected module is AoT-compiled for the build host and
embedded in the native executable, so it is not needed at runtime.

At runtime, the current directory is exposed read-write as both `.` and `/` in
the WASI guest. Run the executable from the repository root when sources use
absolute includes such as `/lib/wasi.capy`.

