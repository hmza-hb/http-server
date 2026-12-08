#include <cstddef>
#include <cstdint>
#include <string>

#include "common/limits.hpp"
#include "http/parser.hpp"

// NOLINTNEXTLINE(readability-identifier-naming) — libFuzzer requires this symbol name.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    if (data == nullptr || size == 0 || size > osweb::kMaxHeaderBytes) {
        return 0;
    }
    const std::string raw(reinterpret_cast<const char*>(data), size);
    (void)osweb::parse_request(raw);

    std::string path = raw;
    (void)osweb::percent_decode_path(&path);
    return 0;
}