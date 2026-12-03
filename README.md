# WhaleTicker 2.8.3 community firmware – fix for missing prices and stuck coin rotation

If your WhaleTicker shows coin names without prices or seems to stop rotating, it may be using the old backup price feed. The original 2.8.0 firmware requested that feed over HTTP and could not follow its redirect to HTTPS. This independent community release includes the 2.8.1 fix. The ticker connects directly over HTTPS when it needs the backup feed, including after a restart.

[Download the English firmware and installation bundle](https://github.com/jos-moonen/whaleticker-community-firmware/releases/tag/v2.8.3-en)

## Install on your WhaleTicker

This application update is for the WhaleTicker with an ESP-12F (ESP8266), 4 MB of flash and a 240 × 240 ST7789 colour display. It uses the fonts and images already stored on that model.

1. Check your model and make a full USB backup of your own ticker. Store the backup privately because it can contain your Wi-Fi settings.
2. Extract `WhaleTicker-v2.8.3-en-community.zip`. If you want to verify your download, compare the SHA-256 hash of the extracted firmware with the entry in `SHA256.txt`.
3. Open **Firmware Update** in your ticker’s existing interface. Follow the directions on its display to open the upload page.
4. Select `WhaleTicker-v2.8.3-en.bin` and leave the ticker connected to power until it restarts.
5. If the ticker displays a temporary **WT-…** Wi-Fi network and a setup QR code, scan the code with your phone. Select **Configure WiFi**, choose your own 2.4 GHz network and enter your home Wi-Fi password. The 12-character code on the display is for joining the ticker’s temporary network.
6. Open **About** and check for **v2.8.3-en**. Open the price display and confirm that your chosen coins show prices in your selected currency and rotate at the configured interval.

## If Bitcoin shows the wrong price

The old **Settings** page could save a different asset when you pressed **Apply**. Typing **Bitcoin** could match the symbol **BITCOIN** used by F7931A. Typing **BTC** could match batcat, which shares Bitcoin’s symbol.

The English application update includes a corrected Settings page that preserves each selection’s exact CoinGecko ID. If your Bitcoin slot was already affected, open **Settings** after the update, choose the entry with the ID `bitcoin` in that slot, and press **Apply**.

## Use the graphical price display

Select **Multiple Coins** and the **Simple** chart style. Each card shows the coin, its price, the 24-hour percentage change and a chart against a black background. A dot marks the latest point in the selected period.

![Four price cards rendered by the PC tests using sample prices](docs/price-cards.png)

Bitcoin, CHILLGUY, GALA and Arbitrum have drawn icons. For other supported coins, the ticker matches both the symbol and the CoinGecko ID to a logo on the device. If a matching image is missing or unreadable, a coloured monogram identifies the coin, such as **SU** for Sui. Both methods work without an extra network request.

Opening setup or firmware update generates a new 12-character Wi-Fi code for that session. The **setup QR code** joins your phone to the ticker’s temporary network. The **update QR code** opens the upload page on your home network.

## Build from source

Unpack `WhaleTicker-v2.8.3-en-source.zip` from the release bundle, or use the repository checkout. Run these commands from the directory containing `platformio.ini`.

```sh
python -m pip install platformio==6.2.0
python -m platformio run -e firmware_only
```

The first build downloads the framework and toolchain versions pinned in `platformio.ini`. The update image is written to `.pio/build/firmware_only/firmware.bin`.

## Run the PC tests

Install Zig and Node.js and ensure `node` is available on your command path. The Python tests also need Pillow and zxing-cpp. The visual tests read the upstream fonts and coin images from `source/data`. If that directory is missing, copy it from this revision of the [upstream display assets](https://github.com/barn53/CoinThing/tree/bfddf3aa3ffeba26b7e3aa8e3dd42e613836f374/source/data).

Run these commands from the same directory as the build. Replace `ZIG` with the full path to your Zig executable, using quotes if the path contains spaces.

```sh
python -m pip install Pillow zxing-cpp
python tests/regress_281.py . ZIG
python tests/check_cards.py . ZIG preview.png
python tests/check_bitmaps.py . ZIG logo-preview.png
python tests/test_portal.py source --compiler ZIG --zig
node tests/check_coin_picker.cjs
python tests/test_settings_page.py . --compiler ZIG --zig
```

The checks cover the HTTPS fix and coin rotation, rendered price cards, local logo decoding, portal QR codes, coin selection and serving the corrected Settings page from the application.

## Language and verification

This build uses English labels on the ticker display. A physical WhaleTicker running the preceding 2.8.3 build showed Ethereum’s logo and Sui’s monogram with euro prices and charts, accepted the temporary Wi-Fi code, and reconnected to the home network and the HTTPS price feed after restart.

For **v2.8.3-en**, PC checks passed for the HTTPS fix and rotation, graphical price cards, local icons, portal QR codes, coin selection and the embedded Settings page. A second build produced a byte-identical firmware image. This English binary was installed over USB and verified over the ticker’s live network connection. After a one-time Wi-Fi setup using the display QR code, the owner confirmed that Bitcoin, CHILLGUY, GALA and Arbitrum rotated with prices, charts, English labels and black backgrounds. Saving the Bitcoin selection and reading it back from the ticker preserved the Bitcoin ID and all four coin settings.

## Credits and licence

Gerd Mueller created WhaleTicker. This community firmware builds on [barn53/CoinThing at the original source revision](https://github.com/barn53/CoinThing/tree/bfddf3aa3ffeba26b7e3aa8e3dd42e613836f374).

The application and community changes are licensed under GNU AGPL version 3. Bundled libraries carry their original notices under `source/lib`, and `dependencies.json` records their revisions. This release modifies WiFiManager to support the temporary access code and uses Richard Moore’s MIT-licensed C QR encoder with a custom drawing routine. [Application licence](LICENSE) · [Version history](CHANGELOG.md)
