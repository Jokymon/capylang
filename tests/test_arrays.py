import subprocess

import pytest
import tools


# Initialise, read and write

@pytest.mark.parametrize(
    "element_type, first, second",
    [
        ("u8", "0u8", "255u8"),
        ("u16", "0u16", "65535u16"),
        ("u32", "0u32", "4294967295u32"),
        ("u64", "0u64", "18446744073709551615u64"),
        ("s8", "-128s8", "127s8"),
        ("s16", "-32768s16", "32767s16"),
        ("s32", "-2147483648s32", "2147483647s32"),
        ("s64", "-9223372036854775808s64", "9223372036854775807s64"),
        ("bool", "false", "true"),
        ("char", "'A'", r"'\u{1f642}'"),
        ("pointer", "allocate [1u32]", "allocate [2u32]"),
    ],
)
def test_initialise_read_and_write(element_type, first, second):
    exit_code, _ = tools.run_test_code(f"""
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {{
    // 1. Create two initial values and the array.
    let first = {first};
    let second = {second};
    let values = allocate [first, second];
    let index = 1u32;

    // 2. Read and check both initial values.
    if values[0u32] != first {{ proc_exit(1u32); }}
    if values[index] != second {{ proc_exit(2u32); }}
    if len(values) != 2u32 {{ proc_exit(5u32); }}

    // 3. Write new values by swapping the two elements.
    values[0u32] = second;
    values[index] = first;

    // 4. Read again and check the changes.
    if values[0u32] != second {{ proc_exit(3u32); }}
    if values[index] != first {{ proc_exit(4u32); }}
    proc_exit(0u32);
}}
""")
    assert exit_code == 0, f"{element_type}: check {exit_code} failed"


# Runtime-length array arguments

def test_runtime_array_arguments_and_forwarding():
    exit_code, _ = tools.run_test_code("""
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

fn length(values: *[]u32) -> u32 {
    len(values)
}
fn forward(values: *[]u32) -> u32 {
    length(values)
}

@export
fn _start() {
    let small = allocate [1u32, 2u32, 3u32];
    let big = allocate [1u32, 2u32, 3u32, 4u32, 5u32];

    // Pass both arrays directly.
    if length(small) != 3u32 { proc_exit(1u32); }
    if length(big) != 5u32 { proc_exit(2u32); }

    // Forward both arrays to another function.
    if forward(small) != 3u32 { proc_exit(3u32); }
    if forward(big) != 5u32 { proc_exit(4u32); }

    proc_exit(0u32);
}
""")
    assert exit_code == 0


@pytest.mark.parametrize(
    "element_type, first, second",
    [
        ("u8", "0u8", "255u8"),
        ("u32", "0u32", "4294967295u32"),
        ("u64", "0u64", "18446744073709551615u64"),
        ("bool", "false", "true"),
        ("char", "'A'", r"'\u{1f642}'"),
    ],
)
def test_runtime_array_read_and_write(element_type, first, second):
    exit_code, _ = tools.run_test_code(f"""
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

fn read(values: *[]{element_type}, index: u32) -> {element_type} {{
    values[index]
}}

fn write(values: *[]{element_type}, index: u32, value: {element_type}) {{
    values[index] = value;
}}

@export
fn _start() {{
    let fixed = allocate [{first}, {second}];
    let local: *[]{element_type} = fixed;
    let index = 1u32;

    // 1. Read the initial values through a function and a local fat pointer.
    if read(fixed, 0u32) != {first} {{ proc_exit(1u32); }}
    if local[index] != {second} {{ proc_exit(2u32); }}

    // 2. Write through a function and read the changed element locally.
    write(local, 0u32, {second});
    if local[0u32] != {second} {{ proc_exit(3u32); }}

    // 3. Write locally and check that both pointers see the changes.
    local[index] = {first};
    local[0u32] = {first};
    if read(local, index) != {first} {{ proc_exit(4u32); }}
    if fixed[index] != {first} {{ proc_exit(5u32); }}
    if fixed[0u32] != {first} {{ proc_exit(6u32); }}
    proc_exit(0u32);
}}
""")
    assert exit_code == 0


# Local runtime-length arrays

def test_local_runtime_array_initialisation_and_len():
    exit_code, _ = tools.run_test_code("""
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

fn local_length(values: *[]u32) -> u32 {
    let local: *[]u32 = values;
    len(local)
}

@export
fn _start() {
    // 1. Initialise a local fat pointer directly.
    let numbers: *[]u32 = allocate [1u32, 2u32, 3u32];
    if len(numbers) != 3u32 { proc_exit(1u32); }

    // 2. Initialise a local fat pointer from a fixed array pointer.
    let fixed = allocate [4u32, 5u32];
    let from_fixed: *[]u32 = fixed;
    if len(from_fixed) != 2u32 { proc_exit(2u32); }

    // 3. Copy a function parameter into a local fat pointer.
    if local_length(numbers) != 3u32 { proc_exit(3u32); }
    proc_exit(0u32);
}
""")
    assert exit_code == 0


def test_runtime_array_reassignment_updates_address_and_length():
    exit_code, _ = tools.run_test_code("""
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    // 1. Assign a shorter array. The copied fat pointer keeps the old array.
    let mut values: *[]u32 = allocate [1u32, 2u32, 3u32];
    let old = values;
    values = allocate [7u32, 8u32];
    if len(values) != 2u32 { proc_exit(1u32); }
    if values[1u32] != 8u32 { proc_exit(2u32); }
    if len(old) != 3u32 { proc_exit(3u32); }
    if old[0u32] != 1u32 { proc_exit(4u32); }

    // 2. Assign another fat pointer with a longer array.
    let other: *[]u32 = allocate [6u32, 7u32, 8u32, 9u32];
    values = other;
    if len(values) != 4u32 { proc_exit(5u32); }
    if values[3u32] != 9u32 { proc_exit(6u32); }

    // Both fat pointers now refer to the same elements.
    values[0u32] = 99u32;
    if other[0u32] != 99u32 { proc_exit(7u32); }

    // 3. Declare a fat pointer and assign an array later.
    let mut delayed: *[]u32;
    delayed = allocate [4u32, 5u32];
    if len(delayed) != 2u32 { proc_exit(8u32); }
    if delayed[0u32] != 4u32 { proc_exit(9u32); }
    proc_exit(0u32);
}
""")
    assert exit_code == 0


# Array length

def test_len_in_functions_and_loops():
    exit_code, _ = tools.run_test_code("""
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

fn sum(values: *[3]u32) -> u32 {
    let mut total = 0u32;
    let mut i = 0u32;
    while i < len(values) {
        total = total + values[i];
        i = i + 1u32;
    }
    total
}

@export
fn _start() {
    let small = allocate [10u32, 20u32, 30u32];
    let big = allocate [1u64, 2u64, 3u64, 4u64, 5u64];
    let count = len(small);
    if count != 3u32 { proc_exit(1u32); }
    if len(big) != 5u32 { proc_exit(2u32); }
    proc_exit(sum(small));
}
""")
    assert exit_code == 60


def test_len_evaluates_array_initialisation_once():
    exit_code, _ = tools.run_test_code("""
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;
global mut calls: u32 = 0u32;
fn next() -> u32 {
    calls = calls + 1u32;
    calls
}

@export
fn _start() {
    let count = len(allocate [next(), next()]);
    if count != 2u32 { proc_exit(1u32); }
    if calls != 2u32 { proc_exit(2u32); }
    proc_exit(0u32);
}
""")
    assert exit_code == 0


# Invalid indices

@pytest.mark.no_compile_matrix
@pytest.mark.parametrize("backend", ["wat", "wasm"])
@pytest.mark.parametrize(
    "array_type, use_local",
    [("*[2]u32", False), ("*[]u32", False), ("*[]u32", True)],
    ids=["fixed-parameter", "runtime-parameter", "runtime-local"],
)
@pytest.mark.parametrize("index", [2, 4294967295])
@pytest.mark.parametrize(
    "access",
    ["let value = values[index];", "values[index] = 99u32;"],
    ids=["read", "write"],
)
def test_invalid_index_traps(tmp_path, backend, array_type, use_local, index, access):
    local_declaration = ""
    if use_local:
        local_declaration = "let mut local: *[]u32 = allocate [1u32, 2u32, 3u32, 4u32]; local = values;"
        access = access.replace("values", "local")
    source = tmp_path / "array.capy"
    source.write_text(f"""
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

fn check(values: {array_type}, index: u32) {{
    {local_declaration}
    {access}
}}

@export
fn _start() {{
    let values = allocate [10u32, 20u32];
    let index = {index}u32;
    check(values, index);
    proc_exit(0u32);
}}
""", encoding="utf-8")
    artifact = tmp_path / f"array.{backend}"

    # Use a WASI path so the test also works with Windows host paths.
    compiled = subprocess.run(
        ["wasmtime", "run", "--dir", f"{tmp_path}::/tests", "build/capylang.wasm",
         "-i", "/tests/array.capy", "-o", f"/tests/{artifact.name}"],
        capture_output=True, text=True, timeout=30,
    )
    assert compiled.returncode == 0, compiled.stderr

    # The invalid access must trigger a trap at runtime.
    result = subprocess.run(
        ["wasmtime", "run", str(artifact)],
        capture_output=True, text=True, timeout=30,
    )
    assert result.returncode != 0
    assert "unreachable" in result.stderr
