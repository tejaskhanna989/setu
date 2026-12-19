/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_AIR_PERMUTATION_FIXTURE_H
#define SETU_AIR_PERMUTATION_FIXTURE_H

/* Authored AIR-shaped IR, never Apple output. Unknown buffer input retains
 * each supported permutation independently; storing both avoids cancellation.
 * i8 byte swap has no valid LLVM contract and is deliberately not emitted.
 * Base alignment is four bytes, including every i64 scalar/vector access. */
#define SETU_AIR_REVERSE_BODY(type, suffix, alignment) \
   "%input = load " type ", ptr addrspace(1) %out, align " alignment "\n" \
   "%reverse = call " type " @llvm.bitreverse." suffix "(" type " %input)\n" \
   "store " type " %reverse, ptr addrspace(1) %out, align " alignment "\n"
#define SETU_AIR_SWAP_BODY(type, suffix, alignment) \
   "%swap = call " type " @llvm.bswap." suffix "(" type " %input)\n" \
   "%p = getelementptr i8, ptr addrspace(1) %out, i64 32\n" \
   "store " type " %swap, ptr addrspace(1) %p, align " alignment "\n"
#define SETU_AIR_REVERSE_DECL(type, suffix) \
   "declare " type " @llvm.bitreverse." suffix "(" type ")\n"
#define SETU_AIR_SWAP_DECL(type, suffix) \
   "declare " type " @llvm.bswap." suffix "(" type ")\n"

static const struct {
   const char *name, *body, *declarations;
} setu_air_permutation_fixtures[] = {
   {"integer-permutation8", SETU_AIR_REVERSE_BODY("i8", "i8", "1") "ret void\n",
      SETU_AIR_REVERSE_DECL("i8", "i8")},
   {"integer-permutation16", SETU_AIR_REVERSE_BODY("i16", "i16", "2")
      SETU_AIR_SWAP_BODY("i16", "i16", "2") "ret void\n",
      SETU_AIR_REVERSE_DECL("i16", "i16") SETU_AIR_SWAP_DECL("i16", "i16")},
   {"integer-permutation32", SETU_AIR_REVERSE_BODY("i32", "i32", "4")
      SETU_AIR_SWAP_BODY("i32", "i32", "4") "ret void\n",
      SETU_AIR_REVERSE_DECL("i32", "i32") SETU_AIR_SWAP_DECL("i32", "i32")},
   {"integer-permutation64", SETU_AIR_REVERSE_BODY("i64", "i64", "4")
      SETU_AIR_SWAP_BODY("i64", "i64", "4") "ret void\n",
      SETU_AIR_REVERSE_DECL("i64", "i64") SETU_AIR_SWAP_DECL("i64", "i64")},
   {"integer-permutation8x2", SETU_AIR_REVERSE_BODY("<2 x i8>", "v2i8", "1") "ret void\n",
      SETU_AIR_REVERSE_DECL("<2 x i8>", "v2i8")},
   {"integer-permutation16x3", SETU_AIR_REVERSE_BODY("<3 x i16>", "v3i16", "2")
      SETU_AIR_SWAP_BODY("<3 x i16>", "v3i16", "2") "ret void\n",
      SETU_AIR_REVERSE_DECL("<3 x i16>", "v3i16") SETU_AIR_SWAP_DECL("<3 x i16>", "v3i16")},
   {"integer-permutation32x4", SETU_AIR_REVERSE_BODY("<4 x i32>", "v4i32", "4")
      SETU_AIR_SWAP_BODY("<4 x i32>", "v4i32", "4") "ret void\n",
      SETU_AIR_REVERSE_DECL("<4 x i32>", "v4i32") SETU_AIR_SWAP_DECL("<4 x i32>", "v4i32")},
   {"integer-permutation64x3", SETU_AIR_REVERSE_BODY("<3 x i64>", "v3i64", "4")
      SETU_AIR_SWAP_BODY("<3 x i64>", "v3i64", "4") "ret void\n",
      SETU_AIR_REVERSE_DECL("<3 x i64>", "v3i64") SETU_AIR_SWAP_DECL("<3 x i64>", "v3i64")},
};

#undef SETU_AIR_REVERSE_BODY
#undef SETU_AIR_SWAP_BODY
#undef SETU_AIR_REVERSE_DECL
#undef SETU_AIR_SWAP_DECL
#endif
