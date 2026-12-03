# WhaleTicker community changelog

These releases build on WhaleTicker 2.8.0 by Gerd Mueller. Upgrading directly to 2.8.3 includes the changes from 2.8.1 and 2.8.2.

## 2.8.3 · 3 December 2026

- The graphical price screen now matches the coin’s symbol and CoinGecko ID against a table for 141 local logo files. This lets Ethereum and Solana display their own logos and prevents another coin with the same symbol from receiving the wrong one. The four icons drawn by the firmware remain available.
- When a logo cannot be matched or read, the screen shows a monogram in a consistent colour for that coin. Icons use the ticker’s existing storage.
- The temporary Wi-Fi network now uses a fresh 12-character code each time the setup or update portal opens. The ticker displays the code for the duration of that session. The setup QR code contains the connection details for the temporary network. The update QR code points to the upload page on the home network.
- The English edition uses English labels on the ticker display and identifies itself as **v2.8.3-en** on the About page. Its graphical price cards have a pure black background. See the [README](README.md#language-and-verification) for its verification status.
- The English application update includes a corrected **Settings** page. The old picker could interpret **Bitcoin** as F7931A’s symbol (**BITCOIN**) or **BTC** as batcat’s symbol. The corrected picker keeps the selected CoinGecko ID. To repair an affected slot, select the exact ID `bitcoin` on the updated Settings page and press **Apply**.

## 2.8.2 · 1 December 2026

- **Multiple Coins** with the **Simple** chart style gained a graphical card showing the coin, current price, 24-hour percentage change and a chart for the selected period. A dot marks the latest chart point. Cards use the configured currency and rotation interval.
- BTC, CHILLGUY, GALA and ARB gained drawn icons.

## 2.8.1 · 30 November 2026

- Fixed missing prices and charts when the ticker fell back to the original WhaleTicker price proxy. Version 2.8.0 used an HTTP address and could not follow its redirect to HTTPS. With no fresh data, coin rotation could appear stuck.
- The ticker now converts the exact legacy address `http://cointhing.barn53.com/proxy` to `https://cointhing.barn53.com/proxy` when it loads settings at startup or when that address is entered again. Custom proxy addresses are preserved.
- The fix first appeared in the interim build `2.8.0-https.1`. Version **2.8.1** made the update identifiable on the About page.
