import tools
import pytest


@pytest.mark.good
def test_roundtrip():
    """
import host::echo(v: externref) -> externref as echo;

@export
fn roundtrip(v: externref) -> externref {
    echo(v)
}"""
    wast_preamble = """
(module $host
  (func (export "echo") (param externref) (result externref)
    local.get 0))
(register "host" $host)
"""
    wast_script = """
(assert_return (invoke "roundtrip" (ref.extern 42)) (ref.extern 42))
(assert_return (invoke "roundtrip" (ref.null extern)) (ref.null extern))
"""
    exit_code, output = tools.run_with_wast_script(
        tools.get_doc_str(),
        wast_script,
        wast_preamble=wast_preamble,
    )

    assert exit_code == 0, output


@pytest.mark.parse_error
def test_externref_cant_be_pointer_in_arguments():
    """
@export
fn roundtrip(v: *externref) -> externref {
    *v
}"""
    exit_code, stderr = tools.compile_test_code(tools.get_doc_str())

    assert exit_code == 1
    assert (
        tools.normalize_filename_from_output(stderr)
        == "filename:3:14: externref can only be used as plain type\n"
    )


@pytest.mark.parse_error
def test_externref_cant_be_pointer_in_variables():
    """
@export
fn func() -> externref {
    let v: *externref = 0u32 as *externref;
    *v
}"""
    exit_code, stderr = tools.compile_test_code(tools.get_doc_str())

    assert exit_code == 1
    assert (
        tools.normalize_filename_from_output(stderr)
        == "filename:4:5: externref can only be used as plain type\n"
    )


@pytest.mark.parse_error
def test_externref_cant_be_pointer_as_return_type():
    """
@export
fn func() -> *externref {
    return 0u32 as *externref;
}"""
    exit_code, stderr = tools.compile_test_code(tools.get_doc_str())

    assert exit_code == 1
    # TODO: column should be position of the return type but we don't have that
    # information at the moment
    assert (
        tools.normalize_filename_from_output(stderr)
        == "filename:3:1: externref can only be used as plain type\n"
    )
