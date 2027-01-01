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
