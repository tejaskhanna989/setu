// SPDX-License-Identifier: GPL-2.0-or-later
// The image's libc++ has localization off, which removes these stream
// manipulators, and replaces string streams with text collectors. LLVM's
// AddressSanitizer unit still names them when it builds shadow-function
// names. This header is `-include`d by that one unit only; its manipulators
// contribute no text, so the names remain unique (decimal instead of padded
// hex), which is all the unit needs them for.
#ifndef SETU_GPU_MANIPULATORS_H
#define SETU_GPU_MANIPULATORS_H

#include <string>

#if defined(_LIBCPP_VERSION) && !_LIBCPP_HAS_LOCALIZATION
_LIBCPP_BEGIN_NAMESPACE_STD

struct __setu_format_ignored {};

inline string to_string(__setu_format_ignored) { return string(); }

inline __setu_format_ignored setw(int) { return {}; }
inline __setu_format_ignored setfill(char) { return {}; }
inline constexpr __setu_format_ignored hex{};

_LIBCPP_END_NAMESPACE_STD
#endif

#include <iomanip>
#include <sstream>

#endif
