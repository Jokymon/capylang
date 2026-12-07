# Generated identifier names

**Status**: Active

**Date**: 7.12.2026

## Summary

Some Capylang values are flattened into multiple WebAssembly values during lowering. For
example, a string global is represented by separate pointer and size globals, and record
arguments and local variables are represented by separate WebAssembly locals for their
fields.

The compiler currently identifies these generated values by deriving textual names from
the source identifier and the field index. Using an underscore as the separator caused
generated names such as `value_0` to collide with valid source identifiers of the same
name. Since the WebAssembly IR resolves globals and locals through maps keyed by these
textual names, such a collision can silently make an operation refer to the wrong value.

This decision records an immediate naming convention that prevents source identifiers
from colliding with flattened fields. It is intended as a quick safety fix for the current
implementation rather than as a technically well-founded long-term representation of
symbol identity.

## Options

 * **Use a separator that is unavailable in source identifiers**. WebAssembly identifiers
   permit characters that Capylang identifiers do not. A flattened field can therefore be
   named `value.0` instead of `value_0`. This is a small change and makes collisions with
   source identifiers impossible as long as the two identifier grammars retain this
   difference. It still uses textual names as semantic identity and requires all producers
   and consumers of a generated name to follow the same convention.
 * **Reserve a prefix or apply unique name mangling**. Generated identifiers could use a
   compiler-reserved prefix and include a unique symbol number, for example
   `$capy.global.42.0`. This can support readable output while avoiding collisions, provided
   user names are escaped or the generated namespace is otherwise guaranteed to be
   inaccessible. It adds a mangling scheme that must be specified and maintained.
 * **Detect collisions and choose another textual name**. The WebAssembly IR could check
   whether a generated name already exists and add a unique suffix when necessary. This
   prevents duplicate names, but every later reference must retain the selected name rather
   than reconstructing it. It therefore starts to require stable handles in addition to
   textual names.
 * **Use stable internal symbol identifiers and structured generated identities**. Source
   declarations can be referenced by a `SymbolId`, while a flattened field can be represented
   as a combination such as `(SymbolId, field index)`. Textual names would then be generated
   only for diagnostics, WAT output, and debug information. This directly models the
   relationship between a value and its fields and prevents naming collisions by design,
   but requires a broader refactoring of the lowering and WebAssembly IR.
 * **Resolve references directly to WebAssembly indices or backend handles**. WebAssembly
   binaries reference locals and globals by numeric index. Lowering could retain typed
   handles that are resolved to final indices, leaving names as optional display metadata.
   This removes textual lookup from code generation, but requires careful handling while
   functions and modules are still being constructed.

## Decision

For the current implementation, flattened field names use a period between the source
identifier and the field index. For example, field zero of `value` is named `value.0`.
Periods are valid in WebAssembly text identifiers but are not valid within Capylang source
identifiers, so a user declaration cannot produce the same name.

The naming operation is centralized in `flattened_field_name` and is used consistently for
record arguments, record locals, and flattened globals. Tests cover collisions between a
record named `value` and source identifiers named `value_0` in both the argument and local
namespaces. The existing global-string test covers the corresponding global namespace
collision.

This is explicitly an interim decision. Textual names should not remain the authoritative
identity of values in the long term. Stable internal identifiers or backend handles are the
preferred direction when the relevant lowering and WebAssembly IR are revisited.

### Consequences

 * Generated flattened fields no longer collide with currently valid Capylang identifiers.
 * WAT output remains readable because generated names retain their source name and field
   index.
 * Name construction must continue to go through the shared helper; reconstructing names
   independently could reintroduce inconsistencies.
 * The convention depends on periods remaining unavailable in Capylang identifiers and
   available in the target's textual identifier syntax.
 * Compiler-generated values can still collide with one another if future lowering passes
   generate the same base name and field path. The separator does not provide globally
   unique identity.
 * A future move to stable IDs or backend handles will require replacing name-keyed lookup
   in the WebAssembly IR, but should not require changing source-language semantics.
