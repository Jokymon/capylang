import pytest
import tools


def pytest_generate_tests(metafunc):
    if "setup_compile_environment" not in metafunc.fixturenames:
        return
    if metafunc.definition.get_closest_marker("no_compile_matrix") is not None:
        return
    metafunc.parametrize(
        "setup_compile_environment",
        [tools.run_compile_wat, tools.run_compile_wasm],
        indirect=True,
        ids=["run_compile_wat", "run_compile_wasm"],
    )


@pytest.fixture(autouse=True)
def setup_compile_environment(request):
    compile_func = getattr(request, "param", None)
    if compile_func is not None:
        tools.set_compile_func(compile_func)
