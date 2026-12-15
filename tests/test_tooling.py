import pytest
import sys
sys.path.append("./tools")
sys.path.append("./tools/grammar")  # for the Linux version :-(
import extract_samples
import verify_grammar


@pytest.mark.tooling
@pytest.mark.no_compile_matrix
def test_antlr_grammar_accepts_passing_test_snippets():
    extract_samples.main()

    cp = verify_grammar.generate_parser_files()
    assert cp==0, "Generating the parser tooling failed"

    (pass_count, file_count) = verify_grammar.parse_all_corpus(verbose=False)
    assert pass_count == file_count


@pytest.mark.tooling
@pytest.mark.no_compile_matrix
def test_antlr_grammar_recognizes_array_initialisations(tmp_path):
    assert verify_grammar.generate_parser_files() == 0
    cases = [
        ("allocate [1u32, 2u32, 3u32]", True),
        ("allocate [1u32 + 2u32, 3u32,]", True),
        ("allocate [allocate [1u32], allocate [2u32]]", True),
        ("allocate []", False),
        ("allocate [1u32 2u32]", False),
        ("allocate [1u32,, 2u32]", False),
    ]
    for index, (expression, accepted) in enumerate(cases):
        source = tmp_path / f"array-{index}.capy"
        source.write_text(f"fn sample() {{ let numbers = {expression}; }}", encoding="utf-8")
        assert verify_grammar.parse_file(source.as_posix()) is accepted


@pytest.mark.tooling
@pytest.mark.no_compile_matrix
@pytest.mark.parametrize("array_type", ["*[3]u32", "*[]u32"])
def test_antlr_grammar_recognizes_array_indexing(tmp_path, array_type):
    assert verify_grammar.generate_parser_files() == 0
    cases = [
        ("values[index]", True),
        ("values[1u32 + 2u32] * 3u32", True),
        ("values[0u32] = 42u32", True),
        ("person.age", True),
        ("people[0u32].age", False),
        ("holder.values[0u32]", False),
        ("values[0u32][1u32]", False),
        ("source()[0u32]", False),
        ("(values)[0u32]", False),
        ("values[]", False),
        ("values[1u32", False),
        ("values[1u32 2u32]", False),
    ]
    for index, (expression, accepted) in enumerate(cases):
        source = tmp_path / f"array-index-{index}.capy"
        source.write_text(f"fn sample(values: {array_type}) {{ {expression}; }}", encoding="utf-8")
        assert verify_grammar.parse_file(source.as_posix()) is accepted
