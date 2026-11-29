#ifndef OSTF_OSTFP_UNICODE15_HPP
#define OSTF_OSTFP_UNICODE15_HPP

#include <string>
#include <string_view>

namespace ostf {

/// Unicode 15 NFC validator and collision key for the OSTFP reader.
std::string ostfpUnicode15PathKey(std::string_view path);

} // namespace ostf
#endif
