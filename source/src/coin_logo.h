#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#ifdef ARDUINO_ARCH_ESP8266
#include <pgmspace.h>
#endif

namespace whalelogo {

inline char upperAscii(char c) {
    return c >= 'a' && c <= 'z' ? char(c - 'a' + 'A') : c;
}

inline char catalogByte(const char* p) {
#ifdef ARDUINO_ARCH_ESP8266
    return static_cast<char>(pgm_read_byte(p));
#else
    return *p;
#endif
}

// The disk only names icons by symbol. Tie each known asset to its CoinGecko
// ID as well. Ambiguous symbols and unverified legacy assets get a monogram.
// Associations were checked against the numeric CoinGecko image IDs in the
// upstream artwork lists. Keep this table in program flash on the ESP8266.
inline bool bitmapPath(const char* id, const char* symbol, char (&path)[24]) {
    path[0] = '\0';
    if (!id || !*id || !symbol || !*symbol) return false;
    static const char entries[]
#ifdef ARDUINO_ARCH_ESP8266
        PROGMEM
#endif
        =
        "1INCH:1inch\0"
        "AAVE:aave\0"
        "ADA:cardano\0"
        "ALGO:algorand\0"
        "ALPHA:alpha-finance\0"
        "AMP:amp-token\0"
        "ANKR:ankr\0"
        "AR:arweave\0"
        "ATOM:cosmos\0"
        "AUDIO:audius\0"
        "AVAX:avalanche-2\0"
        "AXS:axie-infinity\0"
        "BAT:basic-attention-token\0"
        "BCH:bitcoin-cash\0"
        "BNB:binancecoin\0"
        "BNT:bancor\0"
        "BSV:bitcoin-cash-sv\0"
        "BTC:bitcoin\0"
        "BUSD:binance-usd\0"
        "C98:coin98\0"
        "CAKE:pancakeswap-token\0"
        "CDAI:cdai\0"
        "CEL:celsius-degree-token\0"
        "CELO:celo\0"
        "CETH:compound-ether\0"
        "CHR:chromaway\0"
        "CHSB:swissborg\0"
        "CHZ:chiliz\0"
        "COMP:compound-governance-token\0"
        "CRO:crypto-com-chain\0"
        "CRV:curve-dao-token\0"
        "CTSI:cartesi\0"
        "CUSDC:compound-usd-coin\0"
        "DAG:constellation-labs\0"
        "DAI:dai\0"
        "DASH:dash\0"
        "DCR:decred\0"
        "DENT:dent\0"
        "DOGE:dogecoin\0"
        "DOT:polkadot\0"
        "EGLD:elrond-erd-2\0"
        "ELON:dogelon-mars\0"
        "ENJ:enjincoin\0"
        "EOS:eos\0"
        "ETC:ethereum-classic\0"
        "ETH:ethereum\0"
        "FEI:fei-usd\0"
        "FET:fetch-ai\0"
        "FIL:filecoin\0"
        "FLOW:flow\0"
        "FTM:fantom\0"
        "FTT:ftx-token\0"
        "GLM:golem\0"
        "GNO:gnosis\0"
        "GRT:the-graph\0"
        "GT:gatechain-token\0"
        "HBAR:hedera-hashgraph\0"
        "HBTC:huobi-btc\0"
        "HNT:helium\0"
        "HOT:holotoken\0"
        "HT:huobi-token\0"
        "ICP:internet-computer\0"
        "ICX:icon\0"
        "IOST:iostoken\0"
        "IOTX:iotex\0"
        "KAVA:kava\0"
        "KCS:kucoin-shares\0"
        "KLAY:klay-token\0"
        "KSM:kusama\0"
        "LEO:leo-token\0"
        "LINK:chainlink\0"
        "LPT:livepeer\0"
        "LRC:loopring\0"
        "LTC:litecoin\0"
        "LUSD:liquity-usd\0"
        "MANA:decentraland\0"
        "MATIC:matic-network\0"
        "MINA:mina-protocol\0"
        "MIOTA:iota\0"
        "MKR:maker\0"
        "NANO:nano\0"
        "NEAR:near\0"
        "NEO:neo\0"
        "NEXO:nexo\0"
        "NXM:nxm\0"
        "OHM:olympus\0"
        "OKB:okb\0"
        "OMG:omisego\0"
        "OMI:ecomi\0"
        "ONE:harmony\0"
        "ONT:ontology\0"
        "OSMO:osmosis\0"
        "PERP:perpetual-protocol\0"
        "QNT:quant-network\0"
        "QTUM:qtum\0"
        "RAY:raydium\0"
        "RENBTC:renbtc\0"
        "RPL:rocket-pool\0"
        "RSR:reserve-rights-token\0"
        "RUNE:thorchain\0"
        "RVN:ravencoin\0"
        "SAND:the-sandbox\0"
        "SC:siacoin\0"
        "SHIB:shiba-inu\0"
        "SNX:havven\0"
        "SOL:solana\0"
        "SRM:serum\0"
        "STETH:staked-ether\0"
        "STX:blockstack\0"
        "SUSHI:sushi\0"
        "SXP:swipe\0"
        "TEL:telcoin\0"
        "TFUEL:theta-fuel\0"
        "THETA:theta-token\0"
        "TRIBE:tribe-2\0"
        "TRX:tron\0"
        "TUSD:true-usd\0"
        "UMA:uma\0"
        "UNI:uniswap\0"
        "USDC:usd-coin\0"
        "USDN:neutrino\0"
        "USDT:tether\0"
        "UST:terrausd\0"
        "VET:vechain\0"
        "WAVES:waves\0"
        "WBTC:wrapped-bitcoin\0"
        "WIN:wink\0"
        "WRX:wazirx\0"
        "XDC:xdce-crowd-sale\0"
        "XEM:nem\0"
        "XLM:stellar\0"
        "XMR:monero\0"
        "XRP:ripple\0"
        "XSUSHI:xsushi\0"
        "XTZ:tezos\0"
        "XVG:verge\0"
        "YFI:yearn-finance\0"
        "ZEC:zcash\0"
        "ZEN:zencash\0"
        "ZIL:zilliqa\0"
        "ZRX:0x\0";
    const char* next = entries;
    while (catalogByte(next)) {
        const char* entry = next;
        const char* candidate = symbol;
        while (catalogByte(next) != ':' && *candidate
                && catalogByte(next) == upperAscii(*candidate)) {
            ++candidate;
            ++next;
        }
        if (!*candidate && catalogByte(next) == ':') {
            const size_t symbolLength = next - entry;
            ++next;
            const char* coinId = id;
            while (*coinId && *coinId == catalogByte(next)) { ++coinId; ++next; }
            if (!*coinId && !catalogByte(next) && symbolLength + 6 <= sizeof(path)) {
                path[0] = '/';
                for (size_t i = 0; i < symbolLength; ++i) path[1 + i] = catalogByte(entry + i);
                memcpy(path + 1 + symbolLength, ".bmp", 5);
                return true;
            }
        }
        while (catalogByte(next)) ++next;
        ++next;
    }
    return false;
}

inline uint16_t u16(const uint8_t* p) {
    return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
}

inline uint32_t u32(const uint8_t* p) {
    return uint32_t(u16(p)) | (uint32_t(u16(p + 2)) << 16);
}

// Decode a small uncompressed 16-bit BMP. Never use a dimension from the
// file for allocating memory. Read storage sequentially; only sampled rows
// are sent to the display. Maximum stack scratch is under 300 bytes.
template<class File, class DrawRow>
bool drawBitmap(File& f, DrawRow drawRow) {
    uint8_t info[54];
    const size_t fileSize = f.size();
    if (fileSize < sizeof(info) || fileSize > 16384 || !f.seek(0)
            || f.read(info, sizeof(info)) != sizeof(info)) return false;
    const uint32_t offset = u32(info + 10);
    const uint32_t dib = u32(info + 14);
    const uint32_t width = u32(info + 18);
    const uint32_t storedHeight = u32(info + 22);
    const bool topDown = (storedHeight >> 31) != 0;
    const uint32_t height = topDown ? 0u - storedHeight : storedHeight;
    const uint32_t compression = u32(info + 30);
    if (u16(info) != 0x4d42 || u32(info + 2) != fileSize || u16(info + 26) != 1
            || u16(info + 28) != 16 || (compression != 0 && compression != 3)
            || (dib != 40 && dib != 52 && dib != 56 && dib != 108 && dib != 124)
            || !width || width > 64 || !height || height > 64) return false;

    const unsigned stride = (width * 2 + 3) & ~3u;
    const unsigned minOffset = 14 + dib + ((compression == 3 && dib == 40) ? 12 : 0);
    if (offset < minOffset || offset > 512 || offset + stride * height > fileSize) return false;
    if (compression == 3) {
        uint8_t masks[12];
        if (f.read(masks, sizeof(masks)) != sizeof(masks) || u32(masks) != 0xf800
                || u32(masks + 4) != 0x07e0 || u32(masks + 8) != 0x001f) return false;
    }
    if (!f.seek(offset)) return false;

    const int extent = width > height ? width : height;
    const int outW = (width * 36 + extent / 2) / extent;
    const int outH = (height * 36 + extent / 2) / extent;
    const int left = 12 + (36 - outW) / 2;
    const int top = 10 + (36 - outH) / 2;
    uint8_t row[128];
    uint16_t pixels[36];
    int dest = 0;
    for (unsigned source = 0; source < height; ++source) {
        if (f.read(row, stride) != stride) return false;
        // Centre-sample each output pixel; reuse input rows for small images.
        while (dest < outH) {
            const int y = topDown ? dest : outH - 1 - dest;
            const unsigned sampleY = ((2 * y + 1) * height) / (2 * outH);
            if ((topDown ? sampleY : height - 1 - sampleY) != source) break;
            for (int x = 0; x < outW; ++x) {
                const unsigned sample = ((2 * x + 1) * width) / (2 * outW);
                uint16_t color = u16(row + 2 * sample);
                if (compression == 0) { // BI_RGB defines RGB555, not RGB565.
                    color = ((color & 0x7fe0) << 1) | ((color >> 4) & 0x20) | (color & 0x1f);
                }
                pixels[x] = color;
            }
            drawRow(left, top + y, pixels, outW);
            ++dest;
        }
    }
    return dest == outH;
}
}
