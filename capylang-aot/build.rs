use std::env;
use std::error::Error;
use std::fs;
use std::path::{Path, PathBuf};
use wasmtime::Engine;

const COMPILER_WASM_ENV: &str = "CAPYLANG_COMPILER_WASM";

fn main() -> Result<(), Box<dyn Error>> {
    println!("cargo::rerun-if-env-changed={COMPILER_WASM_ENV}");

    let manifest_dir = PathBuf::from(env::var_os("CARGO_MANIFEST_DIR").unwrap());
    let compiler_wasm = compiler_wasm_path(&manifest_dir);
    println!("cargo::rerun-if-changed={}", compiler_wasm.display());

    if !compiler_wasm.is_file() {
        return Err(format!(
            "Capylang compiler module not found at '{}'. Build it first or set {COMPILER_WASM_ENV}.",
            compiler_wasm.display()
        )
        .into());
    }

    let wasm = fs::read(&compiler_wasm)?;
    let cwasm = Engine::default().precompile_module(&wasm)?;
    let output = PathBuf::from(env::var_os("OUT_DIR").unwrap()).join("capylang.cwasm");
    fs::write(output, cwasm)?;

    Ok(())
}

fn compiler_wasm_path(manifest_dir: &Path) -> PathBuf {
    let configured = env::var_os(COMPILER_WASM_ENV)
        .map(PathBuf::from)
        .unwrap_or_else(|| PathBuf::from("../build/capylang.wasm"));

    if configured.is_absolute() {
        configured
    } else {
        manifest_dir.join(configured)
    }
}
