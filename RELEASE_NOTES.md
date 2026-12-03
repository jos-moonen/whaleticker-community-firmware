# WhaleTicker 2.8.3 community firmware – fix for missing prices and stuck coin rotation

WhaleTicker 2.8.0 could show coin names without prices or charts, or appear stuck on a single coin, when it needed the backup price feed. The ticker contacted that feed over HTTP and could not follow its redirect. This release includes the 2.8.1 fix that connects directly over HTTPS, including after a restart. Custom proxy addresses are preserved.

## What you’ll see

- Select **Multiple Coins** and **Simple** to show the price, 24-hour change and chart together on a black background. A dot marks the latest chart point.
- Coins such as Ethereum and Solana use logos stored on the ticker. A coin without a matching, readable logo gets a coloured monogram.
- Each setup or update session has its own 12-character temporary Wi-Fi code. Scan the setup QR code to join the ticker’s network, or the update QR code to open its upload page on your home network.
- The English application update includes a corrected **Settings** page. The old picker could interpret **Bitcoin** as F7931A’s symbol (**BITCOIN**) or **BTC** as batcat’s symbol. The updated picker preserves the chosen CoinGecko ID. If your Bitcoin slot was already affected, select the entry with the ID `bitcoin` in that slot after updating and press **Apply**.

## Install the English edition

Use this update on a WhaleTicker with an ESP-12F (ESP8266), 4 MB of flash and a 240 × 240 ST7789 display. Keep a private USB backup of your device before updating.

Extract `WhaleTicker-v2.8.3-en-community.zip`. Open **Firmware Update** in your current interface, select `WhaleTicker-v2.8.3-en.bin` and keep power connected until the ticker restarts. If prompted to set up Wi-Fi, scan the setup QR code and select your home 2.4 GHz network. The About page should show **v2.8.3-en**.

The bundle includes installation instructions, SHA-256 checksums, the source archive and the licence. Gerd Mueller created the original WhaleTicker firmware. This independent community edition uses the GNU AGPL v3 licence. [Original WhaleTicker source](https://github.com/barn53/CoinThing/tree/bfddf3aa3ffeba26b7e3aa8e3dd42e613836f374)

## Verification

For **v2.8.3-en**, PC checks passed for the HTTPS fix and rotation, graphical price cards, local icons, portal QR codes, coin selection and the embedded Settings page. A second build produced a byte-identical firmware image. This English binary was installed over USB and verified over the ticker’s live network connection. After a one-time Wi-Fi setup using the display QR code, the owner confirmed that Bitcoin, CHILLGUY, GALA and Arbitrum rotated with prices, charts, English labels and black backgrounds. Saving the Bitcoin selection and reading it back from the ticker preserved the Bitcoin ID and all four coin settings.
