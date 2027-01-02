import gc
import inspect
import os
import pathlib
import re
import subprocess
import tempfile
import types

PROJECT_ROOT = (pathlib.Path(__file__).parent / "..").resolve()


_compile_func = None


def set_compile_func(compile_func):
    global _compile_func
    _compile_func = compile_func


def run_compile_wat(source_path, wat_path, wasm_path, cli_options=[]) -> tuple[int, str]:
    res = subprocess.run(
        [
            "wasmtime",
            "run",
            "--dir",
            source_path.parent.as_posix(),
            "--dir",
            f"{PROJECT_ROOT / 'lib'}::/lib",
            "./build/debug/capylang.wasm",
            "-i",
            source_path.as_posix(),
            "-o",
            wat_path.as_posix(),
        ] + cli_options,
        capture_output=True,
        check=False
    )
    if res.returncode != 0:
        return res.returncode, res.stderr.decode()
    res = subprocess.run(
        ["wasm-tools", "parse", wat_path.as_posix(), "-o", wasm_path.as_posix()],
        capture_output=True,
        check=False
    )
    return res.returncode, res.stderr.decode()


def run_compile_wasm(source_path, _wat_path, wasm_path, cli_options=[]) -> tuple[int, str]:
    res = subprocess.run(
        [
            "wasmtime",
            "run",
            "--dir",
            source_path.parent.as_posix(),
            "--dir",
            f"{PROJECT_ROOT / 'lib'}::/lib",
            "./build/debug/capylang.wasm",
            "-i",
            source_path.as_posix(),
            "-o",
            wasm_path.as_posix(),
        ] + cli_options,
        capture_output=True,
        check=False
    )
    if res.returncode != 0:
        return res.returncode, res.stderr.decode()
    return res.returncode, res.stderr.decode()


def run_compile_error(source_path, wat_path, timeout=None) -> tuple[int, str]:
    res = subprocess.run(
        [
            "wasmtime",
            "run",
            "--dir",
            source_path.parent.as_posix(),
            "./build/debug/capylang.wasm",
            "-i",
            source_path.as_posix(),
            "-o",
            wat_path.as_posix(),
        ],
        capture_output=True,
        timeout=timeout,
        check=False
    )
    return res.returncode, res.stderr.decode()


def run_wasmfile(wasm_path) -> tuple[int, str]:
    res = subprocess.run(
        ["wasmtime", "run", wasm_path.as_posix()],
        capture_output=True,
        check=False
    )
    return res.returncode, res.stdout.decode(encoding="utf-8").replace("\r\n", "\n")


def run_wast_script(wast_path) -> tuple[int, str]:
    res = subprocess.run(
        ["wasmtime", "wast", wast_path.as_posix()],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="utf-8",
        check=False,
    )
    return res.returncode, res.stdout


def run_test_code(source_code, options={}) -> tuple[int, str]:
    """Compiles the given source_code into a WASM module
    and run it in a WASM runtime. The returned values
    represent the exit code of the run code and the
    stdout for running it."""
    source_file = tempfile.NamedTemporaryFile(mode="w", encoding="utf-8",
                                              delete=False)
    source_file.write(source_code)
    source_file.close()

    source_file_path = pathlib.Path(source_file.name)
    wat_file_path = source_file_path.with_suffix(".wat")
    wasm_file_path = source_file_path.with_suffix(".wasm")

    assert _compile_func is not None
    cli_args = []
    if "memory" in options:
        cli_args += ["--memory", options["memory"]]
    if "mem-min-blocks" in options:
        cli_args += ["--mem-min-blocks", str(options["mem-min-blocks"])]
    if "mem-max-blocks" in options:
        cli_args += ["--mem-max-blocks", str(options["mem-max-blocks"])]
    exit_code, stderr = _compile_func(source_file_path, wat_file_path,
                                      wasm_file_path, cli_args)
    if exit_code != 0:
        raise ValueError("Compilation unexpectedly failed:\n" + stderr)
    exit_code, stdout = run_wasmfile(wasm_file_path)

    os.remove(source_file.name)
    if os.path.exists(wat_file_path):
        os.remove(wat_file_path)
    if os.path.exists(wasm_file_path):
        os.remove(wasm_file_path)

    return exit_code, stdout


def run_with_wast_script(
    source_code, wast_script, wast_preamble="", options={},
) -> tuple[int, str]:
    """Run WAST assertions against the compiled module and return status and output."""
    assert _compile_func is not None
    cli_args = []
    if "memory" in options:
        cli_args += ["--memory", options["memory"]]
    if "mem-min-blocks" in options:
        cli_args += ["--mem-min-blocks", str(options["mem-min-blocks"])]
    if "mem-max-blocks" in options:
        cli_args += ["--mem-max-blocks", str(options["mem-max-blocks"])]

    with tempfile.TemporaryDirectory() as directory:
        source_path = pathlib.Path(directory) / "test.capy"
        wat_path = source_path.with_suffix(".wat")
        wasm_path = source_path.with_suffix(".wasm")
        wast_path = source_path.with_suffix(".wast")
        source_path.write_text(source_code, encoding="utf-8")

        exit_code, stderr = _compile_func(source_path, wat_path, wasm_path, cli_args)
        if exit_code != 0:
            raise ValueError("Compilation unexpectedly failed:\n" + stderr)

        # A WAST binary module embeds its bytes as hexadecimal string escapes.
        wasm_bytes = "".join(f"\\{byte:02x}" for byte in wasm_path.read_bytes())
        wast_path.write_text(
            f'{wast_preamble}\n(module binary "{wasm_bytes}")\n{wast_script}\n',
            encoding="utf-8",
        )
        return run_wast_script(wast_path)


def compile_test_code(source_code, timeout=None) -> tuple[int, str]:
    """Compiles the given source_code into a WASM module
    The returned values represent the exit code of the
    compile execution including the run code and the
    stderr."""
    source_file = tempfile.NamedTemporaryFile(mode="w", encoding="utf-8",
                                              delete=False)
    source_file.write(source_code)
    source_file.close()

    source_file_path = pathlib.Path(source_file.name)
    wat_file_path = source_file_path.with_suffix(".wat")

    exit_code, stderr = run_compile_error(source_file_path, wat_file_path, timeout)

    os.remove(source_file.name)
    if os.path.exists(wat_file_path):
        os.remove(wat_file_path)

    return exit_code, stderr


def compile_to_wat(source_code) -> str:
    """Compiles the given source_code to WAT and returns the generated text."""
    source_file = tempfile.NamedTemporaryFile(mode="w", encoding="utf-8",
                                              delete=False)
    source_file.write(source_code)
    source_file.close()

    source_file_path = pathlib.Path(source_file.name)
    wat_file_path = source_file_path.with_suffix(".wat")

    exit_code, stderr = run_compile_error(source_file_path, wat_file_path)
    if exit_code != 0:
        raise ValueError("Compilation unexpectedly failed:\n" + stderr)

    wat = wat_file_path.read_text(encoding="utf-8")

    os.remove(source_file.name)
    if os.path.exists(wat_file_path):
        os.remove(wat_file_path)

    return wat


def compile_to_lir(source_code) -> str:
    """Dump the LIR before emission, so emitter fallbacks cannot hide unknown types."""
    with tempfile.TemporaryDirectory() as directory:
        source_path = pathlib.Path(directory) / "test.capy"
        source_path.write_text(source_code, encoding="utf-8")
        # Use a stable guest path instead of exposing host-specific paths to WASI.
        res = subprocess.run(
            [
                "wasmtime", "run", "--dir", f"{directory}::/tests",
                "./build/debug/capylang.wasm", "-i", "/tests/test.capy",
                "--dump-lir",
            ],
            capture_output=True,
            text=True,
            timeout=30,
            check=False
        )
        assert res.returncode == 0, "LIR generation failed:\n" + res.stderr
        return res.stdout


def normalize_filename_from_output(stdxxx):
    def cleanupline(s):
        # Normalize both Windows and Unix paths to keep assertions stable.
        return re.sub(r"^.*?(?=:\d+:\d+: )", "filename", s)

    print(stdxxx)
    lines = stdxxx.split("\n")
    lines = map(cleanupline, lines)
    return "\n".join(lines)


def get_doc_str():
    # trailing f_back is needed, so that we first leave this
    # helper function and go into the function we are actually
    # interested in
    # This code is mostly taken from
    # https://stackoverflow.com/a/4506081/4553852
    frame = inspect.currentframe().f_back
    code = frame.f_code
    funcs = []
    for func in gc.get_referrers(code):
        if isinstance(func, types.FunctionType) and \
          getattr(func, "__code__", None) is code:
            if funcs:
                return None
            funcs.append(func)
    return funcs[0].__doc__ if funcs else None
