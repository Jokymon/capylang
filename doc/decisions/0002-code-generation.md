# Code generation

**Status**: Active

**Date**: June 2025

## Summary

The main focus of exploration of the Capylang compiler is the frontend and the intermediate representation(s). To
generate usable WebAssembly artifacts however we do need a backend as well. For this part of the compiler we have
multiple options which are mainly split into writing our own backend and using one of the existing backends. 

## Options

 * **Writing our own backend**. This requires more effort, especially in the beginning. Additionally this prevents
   (or at least makes more difficult the) access to backend-focused optimizations which are already available in both
   Binaryen and LLVM.

   The advantages are that our own implementation gives us the freedom to more easily migrate it later to Capylang 
   and to also explore options for optimizations and other experiments in the backend.
 * **Using LLVM**. LLVM is an established compiler framework with support for various backends including WebAssembly.
   The project provides a lot of community documentation, example projects and discussions. The abilities are well
   studied and the project itself is well maintained and documented. The framework is battle proven and used in 
   production.

   One of the disadvantages is that LLVM introduces some complexity due to the more general purpose nature of the 
   project. LLVM uses a more generic intermediate representation because it targets various very different platforms.
   Also the code for LLVM alone is much bigger than anything foreseably done in Capylang any time soon. To practically
   integrate LLVM into this compiler, we would probably have to adapt LLVMs build infrastructure.
 * **Using Binaryen**. Binaryen is a C++ library with C-bindings focused on a WebAssembly intermediate representation
   and support for WASM binary and WAT text generation. It already supports a big set of optimizations on the WASM IR
   and is therefore used in various production ready WASM tools such as `wasm-tools`.

   Although not as pronounced as LLVM, Binaryen shares many of the downsides of LLVM. The larger code base and 
   complexity make it less attractive in the short term and the implementation language of C++ might cause problems
   later when considering self-hosting.

## Decision

For the time being we stick with our own implementation of a backend. The much higher effort for our own implementation 
is accepted and the prospect of being able to more easily get the compiler self-hosted is considered the bigger
advantage and reward in the long term.

At the time of decision, the available C++/Emscripten compiler didn't support exceptions and at least Binaryen required
a WASI backend with thread support.

### Consequences

 * Needs maintenance work when wanting to introduce new WebAssembly instructions or features, for example from new
   spec versions.
 * Any kind of compile-time optimization in the backend would need to be implemented ourselves. One workaround for any
   urgent optimization needs is the use of `wasm-tools` though.