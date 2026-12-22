#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# llvm-config stand-in for Meson's config-tool lookup when building lavapipe
# against Setu's static, freestanding LLVM archive.
set -eu

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="${SETU_REPO_ROOT:-$(cd "$SCRIPT_DIR/../../.." && pwd)}"

LLVM_VERSION="${SETU_LLVM_VERSION:-23.1.4}"
LLVM_LIBDIR="${SETU_LLVM_LIBDIR:-$REPO_ROOT/target/gpu/nvk}"
LLVM_COMPAT_INC="${SETU_LLVM_COMPAT_INC:-$REPO_ROOT/crates/setu-driver-gpu/src/compat/llvm/include}"
LLVM_SOURCE_INC="${SETU_LLVM_SOURCE_INC:-$REPO_ROOT/third_party/llvm/llvm/include}"
LLVM_GEN_INC="${SETU_LLVM_GEN_INC:-$REPO_ROOT/target/gpu/llvm/generated}"
LLVM_PREFIX="${SETU_LLVM_PREFIX:-$REPO_ROOT/target/gpu/llvm}"

COMPONENTS="amdgpu bitwriter engine mcdisassembler core executionengine scalaropts transformutils instcombine native mcjit support binaryformat bitreader irreader analysis codegen mc mcaparser target targetparser x86 x86codegen x86desc x86info x86disassembler x86asmparser runtimedyld jitlink orcjit ipo passes"

out=""
append() {
    if [ -n "$out" ]; then
        out="$out $1"
    else
        out="$1"
    fi
}

if [ $# -eq 0 ]; then
    echo "llvm-config: missing arguments" >&2
    exit 1
fi

for arg in "$@"; do
    case "$arg" in
        --version)
            append "$LLVM_VERSION"
            ;;
        --prefix)
            append "$LLVM_PREFIX"
            ;;
        --bindir)
            append "$SCRIPT_DIR"
            ;;
        --libdir)
            append "$LLVM_LIBDIR"
            ;;
        --includedir)
            append "$LLVM_SOURCE_INC"
            ;;
        --components)
            append "$COMPONENTS"
            ;;
        --shared-mode)
            append "static"
            ;;
        --has-rtti)
            append "NO"
            ;;
        --cppflags)
            append "-I$LLVM_COMPAT_INC -I$LLVM_GEN_INC -I$LLVM_SOURCE_INC -D__STDC_CONSTANT_MACROS -D__STDC_FORMAT_MACROS -D__STDC_LIMIT_MACROS"
            ;;
        --cxxflags)
            append "-I$LLVM_COMPAT_INC -I$LLVM_GEN_INC -I$LLVM_SOURCE_INC -D__STDC_CONSTANT_MACROS -D__STDC_FORMAT_MACROS -D__STDC_LIMIT_MACROS -std=c++17 -fno-exceptions -fno-rtti"
            ;;
        --cflags)
            append "-I$LLVM_COMPAT_INC -I$LLVM_GEN_INC -I$LLVM_SOURCE_INC -D__STDC_CONSTANT_MACROS -D__STDC_FORMAT_MACROS -D__STDC_LIMIT_MACROS"
            ;;
        --ldflags)
            append "-L$LLVM_LIBDIR"
            ;;
        --libs)
            append "-lsetu-llvm"
            ;;
        --libfiles)
            append "$LLVM_LIBDIR/libsetu-llvm.a"
            ;;
        --system-libs)
            append "-lm"
            ;;
        --link-static|--link-shared)
            ;;
        -*)
            echo "llvm-config: unknown option $arg" >&2
            exit 1
            ;;
        *)
            # Component name passed after --libs/--libfiles: all components are
            # bundled into libsetu-llvm.a.
            ;;
    esac
done

printf '%s\n' "$out"
