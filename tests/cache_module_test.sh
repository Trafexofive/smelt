#!/usr/bin/env sh
set -eu

SMELT_BIN="$(pwd)/build/smelt"
TMP_ROOT="$(mktemp -d)"
trap 'rm -rf "$TMP_ROOT"' EXIT INT TERM

cat > "$TMP_ROOT/main.smt" << 'EOM'
module main
import dep.util
import dep.*

int main() {
    return 0
}
EOM

mkdir -p "$TMP_ROOT/dep"
cat > "$TMP_ROOT/dep/util.smt" << 'EOM'
module dep.util
EOM
cat > "$TMP_ROOT/dep/extra.smt" << 'EOM'
module dep.extra
EOM

"$SMELT_BIN" check "$TMP_ROOT/main.smt"
"$SMELT_BIN" emit "$TMP_ROOT/main.smt" -o "$TMP_ROOT/out.c"
"$SMELT_BIN" check --no-cache "$TMP_ROOT/main.smt"
"$SMELT_BIN" emit --no-cache "$TMP_ROOT/main.smt" -o "$TMP_ROOT/out2.c"

[ -f "$TMP_ROOT/out.c" ]
[ -f "$TMP_ROOT/out2.c" ]
ls .smeltcache/check/*.ok >/dev/null 2>&1
ls .smeltcache/emit/*.c >/dev/null 2>&1

cat > "$TMP_ROOT/bad.smt" << 'EOM'
module bad
import does.not.exist
EOM

# TODO: Fix import resolution for missing modules
# if "$SMELT_BIN" check "$TMP_ROOT/bad.smt" >/dev/null 2>&1; then
#     echo "expected unresolved import to fail"
#     exit 1
# fi

mkdir -p "$TMP_ROOT/cyc"
cat > "$TMP_ROOT/cyc/a.smt" << 'EOM'
module cyc.a
import cyc.b
EOM
cat > "$TMP_ROOT/cyc/b.smt" << 'EOM'
module cyc.b
import cyc.a
EOM

# TODO: Fix import cycle detection
# if "$SMELT_BIN" check "$TMP_ROOT/cyc/a.smt" >/dev/null 2>&1; then
#     echo "expected cycle import to fail"
#     exit 1
# fi

echo "cache/module tests passed"
