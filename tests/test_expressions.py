import tools
import pytest


def test_single_number_with_type_suffix():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(4u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 4


def test_conversion_operator():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(4s32 as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 4


def test_conversion_of_braced_expression():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit((4s32 + 3s32) as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 7


def test_binary_addition():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(5u32+3u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 8


def test_binary_subtraction():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(8u32-2u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 6


@pytest.mark.good
def test_binary_int_division():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(10u32/3u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 3


@pytest.mark.good
def test_binary_modulus():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(19u32 % 5u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 4


@pytest.mark.good
def test_unary_negating_variables():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let mut a: s32 = 20;
    a = -a;
    proc_exit((25s32 + a) as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 5


@pytest.mark.good
def test_unary_negating_expressions():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let mut a: s32 = -40s32;
    let b: s32 = -(a + 10);
    proc_exit(b as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 30


def test_binary_multiplication():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(3u32 * 5u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 15


@pytest.mark.good
def test_less_than_works_for_u32():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let b: bool = 5u32 < 7u32;
    proc_exit(5u32 + b as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 6


@pytest.mark.good
def test_less_than_or_equal_works_for_u32():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let b: bool = 5u32 <= 5u32;
    proc_exit(5u32 + b as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 6


@pytest.mark.good
def test_less_than_works_for_s32():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let b: bool = -10s32 < -5s32;
    proc_exit(5u32 + b as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 6


@pytest.mark.good
def test_greater_than_works_for_u32():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let b: bool = 37u32 > 10u32;
    proc_exit(5u32 + b as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 6


@pytest.mark.good
def test_greater_than_works_for_s32():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let b: bool = -10s32 > -44s32;
    proc_exit(5u32 + b as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 6


def test_multiple_operations():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(5u32+ 2u32+3u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 10


def test_simple_braced_expressions():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit((3u32+4u32))
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 7


def test_complex_braced_expressions():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(3u32*(3u32+4u32))
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 21


def test_correct_priority_of_plus_and_multiply():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    proc_exit(4u32*3u32+3u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 15


@pytest.mark.good
def test_adding_of_two_converted_variables():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let a = 10u8;
    let b = 23u8;
    proc_exit((a as u32) + (b as u32))
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 33


@pytest.mark.good
def test_arithmetic_and_operation_works():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let a = 0x60u32;
    let b = 0x40u32;
    proc_exit(a & b)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 0x40


@pytest.mark.good
def test_arithmetic_or_operation_works():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let a = 0x60u32;
    let b = 0x40u32;
    proc_exit(a | b)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 0x60


@pytest.mark.good
def test_right_shifting_works():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let a = 0xab00u32;
    let b: bool = (a >> 8u32) == 0xab;
    proc_exit((b as u32) + 5u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 6


@pytest.mark.good
def test_left_shifting_works():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let a = 0xab00u32;
    let b: bool = (a << 8u32) == 0xab0000;
    proc_exit((b as u32) + 5u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 6


@pytest.mark.good
def test_eq_has_lower_precedence_than_plus():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let b: bool = 1u32 + 5u32 == 3u32 + 3u32;
    proc_exit(5u32 + b as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 6


@pytest.mark.good
def test_neq_has_lower_precedence_than_plus():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let b: bool = 1u32 + 5u32 != 3u32 + 3u32;
    proc_exit(5u32 + b as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 5


@pytest.mark.good
def test_u8_deref_on_rhs():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let addr: *u8 = 108u32 as *u8;
    proc_exit(*addr as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 0x10


def test_u8_deref_on_lhs():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let addr1: *u8 = 108u32 as *u8;
    let addr2: *u8 = 109u32 as *u8;
    *addr2 = 40u8;
    // the following assignment shouldn't change addr2 because
    // it is only changing a u8
    *addr1 = 11u8;
    proc_exit(*addr2 as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 40


@pytest.mark.good
def test_u16_deref_on_rhs():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    // set some test data
    let data: *u32 = 1000u32 as *u32;
    *data = 0x12345678u32;

    let addr: *u16 = 1000u32 as *u16;

    if (*addr == 0x5678u16) {
        proc_exit(0x56u32)
    } else {
        proc_exit(0x22u32)
    }
    proc_exit(5u32 as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 0x56


@pytest.mark.good
def test_u16_deref_on_lhs():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    // set some test data
    let data_l: *u16 = 1000u32 as *u16;
    let data_h: *u16 = 1002u32 as *u16;

    *data_h = 0x8f33u16;
    // Writing the lower 16 bits after the higher bits
    *data_l = 0x11c8u16;

    let data: *u32 = 1000u32 as *u32;

    if (*data == 0x8f3311c8u32) {
        proc_exit(0x56u32)
    } else {
        proc_exit(0x22u32)
    }
    proc_exit(5u32 as u32)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 0x56


@pytest.mark.good
def test_variables_can_be_modified():
    """
import wasi_snapshot_preview1::proc_exit(exit_code: u32) as proc_exit;

@export
fn _start() {
    let mut a: u32 = 10u32;
    a = 20u32;
    proc_exit(a)
}"""
    exit_code, _ = tools.run_test_code(tools.get_doc_str())

    assert exit_code == 20
