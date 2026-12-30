# Support for externref type

**Status**: Active

**Date**: 28.12.2026

## Summary

Webassembly supports an opaque type called `externref` which allows for support of values
which are only known externally to the Webassembly runtime and are internally treated as
some form of handle.

With its charta of living in the Webassembly ecosystem, it makes sense to also support
this special type in Capylang. One application could for example be interfacing with
Javascript where an `externref` would represent an HTML DOM element that can be passed
into WebAssembly, passed between Capylang functions and ultimately returned again.

## Options

 * Introduce a new simple primitive type `externref` which maps directly onto the corresponding WebAssembly type.
 * Add new concept of generic types like a `externref<HtmlEntity>` which would allow for differentiation of external
   references in a more type-safe way inside Capylang. The downsides for this would be that this introduces the
   concept of generic types just for external references and that the type-safety would still not be guaranteed at
   the interfaces.
 * Find a way to generalize the `externref` type in Capylang so that we could work around the WebAssembly
   limitations. This might allow for pointers to external references and arrays of them. However it is unclear
   whether that is possible without too much overhead and also if that is even necessary.

## Decision

For the moment we keep the `externref` type a simple builtin primitive type. The type comes with the following
limitations that are due to WebAssembly's limitation of this type:

 * *No mathematical operations* are allowed between an `externref` and any other type.
 * `externref` *can't be cast* into any other data type.
 * `externref` *can't be used in structured types* such as in a pointer type, as array
   element type or as record field. This may in some cases be more limiting than necessary
   but is partly due to the limitation that `externref` may not be stored in linear memory.
 * Values of type `externref` can *only be stored in local and global variables* and *can
   be passed to functions as arguments or returned from them*.