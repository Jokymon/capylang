# IR representation

**Status**: Active

**Date**: May 2026

## Summary

While initially the step from an AST to the WASM intermediate representation was perfectly
feasible and easy to implement, with time it became clear that some kind of intermediate
step will be required to cover more complex language constructs. An intermediate step or
an intermediate representation of the source code helps in creating a few simplified
lowering steps and in optimizing some higher level constructs.

## Options

 * **Three Address Code (TAC)**. This basic form of simplified expressions is often used in
   hobbyist compilers and in some more established projects. It is less strict than the
   single assignment requirement in SSA but still allows for easier register allocation than
   in AST.
 * **Single Static Assignment (SSA)**. This widely established representation is already
   used in many compilers and in a slightly varied form in the LLVM framework. It supports
   a wide range of optimizations and simplifies the register allocation step in compilers
   targetting hardware platforms.
 * **Administrative Normal Form (ANF)**, **Continuation Passing Style (CPS)**. These forms
   of intermediate representations were designed in particular for compilers of functional
   programming languages.
 * **Custom higher level IR**. We create our own dedicated intermediate represenation which
   can serve our specific use cases.

## Decision

We chose to implement an intermediate representation that we call "language intermediate
representation" or LIR in short. It is loosely inspired by the Rust MIR and based on the
existing AST nodes where sensible. Because we only target WebAssembly, we have no need
for any register allocation algorithms. Additionally the WebAssembly backend already gives
us structured control flow which we can use in our LIR instead of having to work with
more generalised control flow between blocks.

### Explicit Load and Store Operations

LIR introduces explicit `load` expressions and `store` statements. These can be
understood as IR-only operations that work on a `place` abstraction rather than
on source-level expressions alone.

A `place` can represent:

- A variable
- Field access
- Pointer dereference

This is meant to simplify backend lowering because the emitter can distinguish
read and write contexts directly instead of reconstructing them from general AST
expressions and LHS/RHS context in assignments.

### Record Initialization Lowering

Record initializers are simplified into a structure that contains:

- The record type
- The initialization expressions in field-definition order

### Type Definitions Outside LIR

Type definitions are not carried directly in LIR. Instead, LIR relies on the
symbol table as the source of truth for type information.

### Possible Future Changes

- After type inference, unresolved type variables could be removed so that LIR
  only carries fully reified types.
- Record field initializers may eventually need temporary values to preserve
  source evaluation order when field definition order differs from code order.

### Consequences

 * Translation to WebAssembly is easy or even easier than from SSA since we can already create
   a structure very close to the structured control flow provided by WebAssembly in our IR.
 * Many of the known and established algorithms for optimizations and transformations using
   SSA will not be easily available to us.
 * The single assignment nature of SSA allows for dedicated forms of checks like lifetime
   anaylsis or check for unused variables. Such checks might get more complex with LIR and
   might cause LIR to eventually morph into something like SSA over time.
 * Retargetting the compiler to a hardware platform like X86 or RISC will not be as easy
   because the step of register assignment is completely ignored in the chosen IR.