#pragma once
#include <qrcode.h>

// 240 px square display; four white modules on each side facilitate scanning.
// Version 2-L fits a local IPv4 update URL, version 3-L the Wi-Fi payload.
template<unsigned Version, class TFT>
bool drawTickerQR(TFT& tft, const char* text, unsigned top)
{
    static_assert(Version == 2 || Version == 3, "Unsupported screen QR version");
    constexpr unsigned maxBytes = Version == 2 ? 32 : 53;
    unsigned length = 0;
    while (length <= maxBytes && text[length]) ++length;
    if (!length || length > maxBytes) return false;

    constexpr unsigned modules = 17 + 4 * Version;
    constexpr unsigned scale = 5;
    constexpr unsigned quiet = 4;
    constexpr unsigned size = (modules + 2 * quiet) * scale;
    constexpr unsigned left = (240 - size) / 2;
    if (top > 240 - size) return false;

    QRCode qr;
    uint8_t bits[(modules * modules + 7) / 8];
    if (qrcode_initText(&qr, bits, Version, ECC_LOW, text) != 0) return false;
    tft.fillRect(left, top, size, size, 0xffff);
    for (unsigned y = 0; y < modules; ++y) {
        for (unsigned x = 0; x < modules; ++x) {
            if (qrcode_getModule(&qr, x, y))
                tft.fillRect(left + (x + quiet) * scale, top + (y + quiet) * scale, scale, scale, 0);
        }
    }
    return true;
}
