#pragma once
#include <stddef.h>
#include <stdint.h>

namespace portal {
constexpr size_t codeLength = 12;
using Code = char[codeLength + 1];

// Each character uses five random bits. The alphabet avoids I, O, 0 and 1
// and contains no Wi-Fi QR escaping characters.
template<typename FillRandom>
bool makeCode(Code& code, FillRandom fillRandom)
{
    static constexpr char alphabet[] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
    static_assert(sizeof(alphabet) == 33, "32 symbols required");
    uint8_t bytes[codeLength] = {};
    code[0] = 0;
    if (!fillRandom(bytes, sizeof(bytes))) return false;
    bool varied = false;
    for (size_t i = 0; i < codeLength; ++i) {
        const uint8_t index = bytes[i] & 31;
        varied |= index != (bytes[0] & 31);
        code[i] = alphabet[index];
    }
    code[codeLength] = 0;
    if (!varied) code[0] = 0; // Refuse a stuck entropy source.
    return varied;
}
} // namespace portal
