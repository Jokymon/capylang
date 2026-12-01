import pytest
import tools


# Check types and syntax once, independently of the output format.
pytestmark = pytest.mark.no_compile_matrix


@pytest.mark.parse_error
@pytest.mark.parametrize(
    "index, actual_type",
    [
        ("0u64", "u64"),
        ("0u8", "u8"),
        ("-1s32", "s32"),
        ("true", "bool"),
        ("index", "u64"),
        ("index + 1u64", "u64"),
    ],
)
def test_index_requires_u32(index, actual_type):
    exit_code, stderr = tools.compile_test_code(f"""
fn sample(values: *[3]u64, index: u64) {{
    let first = values[{index}];
}}
""", timeout=10)
    assert exit_code == 1
    assert f"Array index must have type 'u32', but has type '{actual_type}'" in stderr


@pytest.mark.parse_error
@pytest.mark.parametrize(
    "length, index",
    [(1, 1), (3, 3), (3, 4), (3, 4294967295)],
)
def test_constant_index_out_of_bounds(length, index):
    exit_code, stderr = tools.compile_test_code(f"""
fn sample(values: *[{length}]u32) -> u32 {{
    values[{index}u32]
}}
""", timeout=10)
    assert exit_code == 1
    assert f"Array index {index} is out of bounds for array of length {length}" in stderr


@pytest.mark.parse_error
@pytest.mark.parametrize(
    "statement",
    ["let first = numbers[3u32];", "numbers[3u32] = 10u32;"],
)
def test_inferred_array_checks_bounds(statement):
    exit_code, stderr = tools.compile_test_code(f"""
fn sample() {{
    let numbers = allocate [1u32, 2u32, 3u32];
    {statement}
}}
""", timeout=10)
    assert exit_code == 1
    assert "Array index 3 is out of bounds for array of length 3" in stderr


def test_default_element_type_is_s32():
    output = tools.compile_to_lir("""
fn sample() -> s32 {
    let numbers = allocate [1, 2, 3];
    numbers[0u32]
}
""")
    assert "assigned_type: *[3]s32" in output


@pytest.mark.parse_error
@pytest.mark.parametrize("value_type", ["u32", "*u32", "*Person"])
def test_only_array_pointers_can_be_indexed(value_type):
    exit_code, stderr = tools.compile_test_code(f"""
record Person {{ age: u32, }};
fn sample(value: {value_type}) {{
    let first = value[0u32];
}}
""", timeout=10)
    assert exit_code == 1
    assert "Array indexing requires a pointer to an array" in stderr


@pytest.mark.parse_error
def test_read_type_must_match_element_type():
    exit_code, stderr = tools.compile_test_code("""
fn sample() {
    let numbers = allocate [1u64, 2u64];
    let first: u32 = numbers[0u32];
}
""", timeout=10)
    assert exit_code == 1
    assert "Array access has type 'u64', but 'u32' is required" in stderr


@pytest.mark.parse_error
@pytest.mark.parametrize(
    "elements, message",
    [
        ("1u32, 2u64", "Cannot infer a common array element type"),
        ("no_value()", "Array elements must produce a value"),
    ],
)
def test_invalid_array_elements(elements, message):
    exit_code, stderr = tools.compile_test_code(f"""
fn no_value() {{ }}
fn sample() {{
    let numbers = allocate [{elements}];
}}
""", timeout=10)
    assert exit_code == 1
    assert message in stderr


@pytest.mark.parse_error
@pytest.mark.parametrize(
    "declared, elements, actual",
    [
        ("*[3]u32", "1u32, 2u32", "*[2]u32"),
        ("*[2]u32", "1u64, 2u64", "*[2]u64"),
        ("*[3]u64", "1u64 + 2u64, 3u64", "*[2]u64"),
    ],
)
def test_array_type_must_match_elements(declared, elements, actual):
    exit_code, stderr = tools.compile_test_code(f"""
fn sample() {{
    let numbers: {declared} = allocate [{elements}];
}}
""", timeout=10)
    assert exit_code == 1
    assert declared in stderr
    assert actual in stderr


@pytest.mark.parse_error
@pytest.mark.parametrize(
    "expression, message",
    [
        ("allocate []", "Array initialisation requires at least one element"),
        ("allocate [1u32 2u32]", "Expecting ',' or ']' after an array element"),
        ("allocate [1u32, 2u32", "Expecting a closing bracket ']' after the array elements"),
        ("allocate [, 1u32]", "Expecting an array element before ','"),
        ("allocate [1u32,, 2u32]", "Expecting an array element before ','"),
    ],
)
def test_invalid_array_syntax(expression, message):
    exit_code, stderr = tools.compile_test_code(f"""
fn sample() {{
    let numbers = {expression};
    let after: u32 = 7u32;
}}
""", timeout=10)
    assert exit_code == 1
    assert message in stderr


@pytest.mark.parse_error
def test_unclosed_array_reports_error():
    exit_code, stderr = tools.compile_test_code(
        "fn sample() { let numbers = allocate [1u32,", timeout=10
    )
    assert exit_code == 1
    assert "Expecting a closing bracket ']' after the array elements" in stderr


@pytest.mark.parametrize(
    "array_type, expected_type",
    [
        ("*[1]u8", "*[1]u8"),
        ("*[3]u32", "*[3]u32"),
        ("*[5]u64", "*[5]u64"),
        ("*[3u32]s64", "*[3]s64"),
        ("*[4294967295]u8", "*[4294967295]u8"),
    ],
)
def test_valid_array_types(array_type, expected_type):
    output = tools.compile_to_lir(f"""
fn echo(values: {array_type}) -> {array_type} {{
    values
}}
""")
    assert expected_type in output


@pytest.mark.parse_error
@pytest.mark.parametrize("actual_type", ["*[5]u32", "*[3]u64"])
def test_function_requires_matching_array_type(actual_type):
    source = f"""
fn accept(values: *[3]u32) {{ }}
fn caller(values: {actual_type}) {{ accept(values); }}
"""
    exit_code, stderr = tools.compile_test_code(source, timeout=10)
    assert exit_code == 1
    assert "expects signature (*[3]u32)" in stderr
    assert f"called with signature ({actual_type})" in stderr


@pytest.mark.parse_error
@pytest.mark.parametrize(
    "type_text, message",
    [
        ("[3]u32", "Array types require a pointer"),
        ("*[]u32", "Expecting a positive integer literal for the array length"),
        ("*[0]u32", "Array length must be greater than zero"),
        ("*[-1]u32", "Expecting a positive integer literal for the array length"),
        ("*[count]u32", "Expecting a positive integer literal for the array length"),
        ("*[4294967296]u32", "Array length exceeds the maximum value of u32"),
        ("*[3u64]u32", "Array length literal must be unsuffixed or use u32"),
        ("*[3wat]u32", "Array length literal must be unsuffixed or use u32"),
        ("*[3 u32", "Expecting a closing bracket ']' after the array length"),
        ("*[1 + 2]u32", "Expecting a closing bracket ']' after the array length"),
        ("*[3]", "Expecting an identifier for the type specification"),
        ("*[3]Unknown", "Unknown type specification: Unknown"),
    ],
)
def test_invalid_array_types(type_text, message):
    exit_code, stderr = tools.compile_test_code(f"fn accept(values: {type_text}) {{ }}", timeout=10)
    assert exit_code == 1
    assert message in stderr


def test_len_accepts_different_arrays_and_returns_u32():
    output = tools.compile_to_lir("""
fn sample(small: *[3]u32, big: *[5]u64) -> u32 {
    let first = len(small);
    let second = len(big);
    first + second + len(allocate [1u8, 2u8])
}
""")
    assert 'function_name: "len"' in output
    assert "stored_type: u32" in output


@pytest.mark.parse_error
@pytest.mark.parametrize(
    "argument, message",
    [
        ("", "len() expects exactly one argument"),
        ("values, values", "len() expects exactly one argument"),
        ("42u32", "len() requires a pointer to an array"),
        ("pointer", "len() requires a pointer to an array"),
    ],
)
def test_len_rejects_invalid_arguments(argument, message):
    exit_code, stderr = tools.compile_test_code(f"""
fn sample(values: *[3]u32, pointer: *u32) {{
    let count = len({argument});
}}
""", timeout=10)
    assert exit_code == 1
    assert message in stderr
