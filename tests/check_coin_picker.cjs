/* Run with Node.js. The real inline page script handles loading, validation and saving.
 * Only DOM controls, jQuery requests and the ticker's persisted JSON are simulated. */
const assert = require("node:assert/strict")
const fs = require("node:fs")
const path = require("node:path")
const vm = require("node:vm")

const html = fs.readFileSync(path.join(__dirname, "../source/html/settings.html"), "utf8")
const script = html.match(/<script type="text\/javascript">([\s\S]*?)<\/script>/)[1]
const bitcoin = { id: "bitcoin", symbol: "btc", name: "Bitcoin" }
const orange = { id: "f7931a", symbol: "bitcoin", name: "F7931A" }
const cat = { id: "batcat", symbol: "btc", name: "batcat" }
const rare = { id: "sea-salt", symbol: "salt", name: "Salt & Sea #1" }
const first = { id: "moon-first", symbol: "moon", name: "Same Name" }
const second = { id: "moon-second", symbol: "moon", name: "Same Name" }
const catalog = Object.freeze([orange, cat, rare, first, second, bitcoin].map(Object.freeze))
const stored = coin => ({ ...coin, symbol: coin.symbol.toUpperCase() })

function fixture(mode, coins) {
    return {
        saved: {
            mode, coins: coins.map(stored),
            currencies: [{ currency: "EUR", symbol: "€" }, { currency: "USD", symbol: "$" }],
            second_currency_show: 1, chart_period: mode === 3 ? 4 : 2, swap_interval: 0,
            chart_style: 0, number_format: 3, small_decimal_number: 0,
            currency_symbol_position: 0, heartbeat: true
        },
        writes: 0
    }
}

function openPage(device, coins = catalog) {
    let tab = "#nav-1"
    const controls = new Map()
    const radios = new Map()
    for (const match of html.matchAll(/<[a-zA-Z][^<>]*?\bid="([^"]+)"[^<>]*>/g)) {
        const tag = match[0]
        const id = match[1]
        const el = { value: "", text: "" }
        controls.set("#" + id, el)
        if (/type="radio"/.test(tag)) {
            const group = tag.match(/name="([^"]+)"/)[1]
            Object.defineProperty(el, "checked", {
                get() { return radios.get(group) === id },
                set(value) { if (value) radios.set(group, id) }
            })
        }
    }
    const document = {}
    function $(selector) {
        if (selector === document) return { ready() {} }
        const nav = selector.match(/^#nav-tab a\[href="([^"]+)"\]$/)
        if (nav) return { tab() { tab = nav[1] } }
        const el = controls.get(selector)
        assert.ok(el, "Missing page control " + selector)
        return {
            0: el,
            val(value) {
                if (arguments.length === 0) return el.value
                el.value = value
                return this
            },
            valEvent: $.fn.valEvent,
            trigger() { return this },
            prop(name, value) { el[name] = value },
            css() {},
            hasClass(value) { return selector === tab && value === "active" },
            text(value) { el.text = value },
            modal() {}
        }
    }
    $.fn = {}
    const response = { fail() { return this }, always(callback) { callback(); return this } }
    $.get = (address, callback) => {
        const url = new URL(address, "http://ticker.local")
        switch (url.pathname) {
            case "/settings.json": callback(structuredClone(device.saved)); break
            case "/api/v3/coins/list": callback(coins); break
            case "/api/v3/coins/markets": callback([orange, bitcoin, rare]); break
            case "/api/v3/search/trending": callback({ coins: [cat, orange].map(item => ({ item })) }); break
            case "/action/set":
                device.saved = JSON.parse(url.searchParams.get("json"))
                device.writes++
                callback(structuredClone(device.saved))
                break
            default: assert.fail("Unexpected request " + address)
        }
        return response
    }
    const page = vm.createContext({ $, document, console: { log() {} }, setTimeout() {} })
    vm.runInContext(script, page, { filename: "settings.html" })
    page.getSettings()
    return { page, $, controls }
}

const field = (mode, index) => mode === 1 ? "#coin0" : "#coin" + index + (mode === 2 ? "-2" : "-n")

// An unchanged Bitcoin, an intentional colliding token and sparse optional slots round-trip.
for (const [mode, coins] of [[1, [bitcoin]], [2, [orange, bitcoin]], [3, [bitcoin, cat, orange, rare]]]) {
    const device = fixture(mode, coins)
    const { page, $ } = openPage(device)
    coins.forEach((coin, i) => assert.equal($(field(mode, i)).val(), coin.id))
    page.getAllCoins()
    page.clickApply()
    assert.equal(device.writes, 1)
    assert.deepEqual(device.saved.coins, coins.map(stored))
    assert.equal(device.saved.currencies[0].currency, "EUR")
    const reopened = openPage(device)
    coins.forEach((coin, i) => assert.equal(reopened.$(field(mode, i)).val(), coin.id))
    reopened.page.clickApply() // An unchanged saved ID also works before the online catalog loads.
    assert.equal(device.writes, 2)
    assert.deepEqual(device.saved.coins, coins.map(stored))
}

const device = fixture(3, [orange])
const { page, $, controls } = openPage(device)
const error = () => controls.get("#error_text").text
$("#coin0-n").val("BTC")
page.clickApply()
assert.equal(device.writes, 0)
assert.match(error(), /loading/i)
page.getAllCoins()
for (const [entry, expected] of [["  bItCoIn ", bitcoin], ["bTc", bitcoin], ["F7931A", orange],
                                 ["BatCat", cat], ["salt", rare], ["Salt & Sea #1", rare]]) {
    $("#coin0-n").val(entry)
    const before = device.writes
    page.clickApply()
    assert.equal(device.writes, before + 1)
    assert.deepEqual(device.saved.coins, [stored(expected)])
    assert.equal($("#coin0-n").val(), expected.id)
}
for (const entry of ["moon", "Same Name", "missing", ""]) {
    $("#coin0-n").val(entry)
    const before = device.writes
    page.clickApply()
    assert.equal(device.writes, before)
    if (entry === "moon" || entry === "Same Name") {
        assert.match(error(), /exact CoinGecko ID.*moon-first, moon-second/)
    } else assert.match(error(), /unknown coin|enter a coin/i)
}
$("#coin0-n").val("MOON-SECOND")
$("#coin9-n").val("F7931A")
page.clickApply()
assert.deepEqual(device.saved.coins, [stored(second), stored(orange)])
page.loadTop10()
assert.deepEqual([0, 1, 2].map(i => $(field(3, i)).val()), [orange.id, bitcoin.id, rare.id])
page.loadTrending()
page.clickApply()
assert.deepEqual(device.saved.coins, [stored(cat), stored(orange)])

const delisted = { id: "old-coin", symbol: "old", name: "Archived coin" }
const historical = fixture(1, [delisted])
const legacy = openPage(historical)
legacy.page.getAllCoins()
legacy.page.clickApply()
assert.deepEqual(historical.saved.coins, [stored(delisted)])

const btcId = { id: "btc", symbol: "other", name: "Exact ID fixture" }
const priority = fixture(1, [rare])
const exact = openPage(priority, [...catalog, btcId].reverse())
exact.page.getAllCoins()
exact.$("#coin0").val("BTC")
exact.page.clickApply()
assert.deepEqual(priority.saved.coins, [stored(btcId)])

const dual = fixture(2, [bitcoin, orange])
const required = openPage(dual)
required.page.getAllCoins()
required.$("#coin1-2").val("")
required.page.clickApply()
assert.equal(dual.writes, 0)
assert.match(required.controls.get("#error_text").text, /coin 2/)

assert.equal(catalog[0].symbol, "bitcoin")
assert.equal(catalog.at(-1).symbol, "btc")
console.log("PASS: coin ID selection, BTC collision, ambiguous names/symbols, preserved choices in all three modes, saved-ID fallback, Top 10/Trending, and HTTP JSON round trips")
