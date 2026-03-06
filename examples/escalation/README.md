# Escalation Corpus

This corpus is intentionally ordered by language complexity.

- `level_00_basics`: literals, assignment, arithmetic.
- `level_01_control_flow`: `if`, `while`, `for`, `match`.
- `level_02_instances`: instance fields and methods.
- `level_03_generics`: generic instances and functions.
- `level_04_modules`: module/import layout across files.
- `level_05_comptime`: compile-time blocks and constants.
- `level_06_threads_channels`: thread/mutex/channel API surface.
- `level_07_nullable_pointers`: nullable and raw pointer interop.

Not every level is expected to pass today. The test pipeline tracks expected status
and supports `xfail` until the feature lands.
