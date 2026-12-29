const $ = (id) => document.getElementById(id);
const money = (cents) => "$" + (cents / 100).toFixed(2);
const LEVELS = 8, SAMPLES = 160;
const orders = new Map();
const bots = [];
const trades = [];
const actions = [];
const prices = [];
const hits = new Map();
let engine, book, last = 10000, mood = 0.5, paused = false, owed = 0, before = 0;
let held = 0, cash = 0, mineChanged = true, tradesChanged = true, actionsChanged = true;

const rows = (id) => Array.from({ length: LEVELS }, () => {
    const row = document.createElement("button");
    row.className = "row num";
    row.innerHTML = '<b></b><span></span><span class="bar"><i></i><span></span></span>';
    row.onclick = () => { if (row.dataset.price) { $("price").value = (row.dataset.price / 100).toFixed(2); $("tlimit").checked = true; formChanged(); } };
    $(id).append(row);
    return row;
});
const askRows = rows("asks").reverse(), bidRows = rows("bids");
askRows.concat(bidRows).forEach((row, i) => row.firstChild.className = i < LEVELS ? "sell" : "buy");

function submit(buy, price, quantity, mine) {
    const answer = price ? book.addLimit(buy, price, quantity) : book.addMarket(buy, quantity);
    if (!answer) return null;
    let left = quantity;
    for (const t of answer.trades) {
        left -= t.quantity;
        const id = buy ? t.sellId : t.buyId;
        const waiting = orders.get(id);
        waiting.left -= t.quantity;
        if (waiting.mine) fill(waiting.buy, t);
        if (mine) fill(buy, t);
        if (waiting.mine || mine) mineChanged = true;
        if (waiting.left === 0) orders.delete(id);
        trades.unshift({ price: t.price, quantity: t.quantity, buy, mine: mine || waiting.mine });
        hits.set(t.price, performance.now());
        last = t.price;
        prices.push(last);
    }
    if (answer.trades.length) {
        tradesChanged = true;
        trades.length = Math.min(trades.length, 18);
        if (prices.length > SAMPLES) prices.splice(0, prices.length - SAMPLES);
    }
    if (price && left > 0) {
        orders.set(answer.id, { buy, price, left, quantity, mine });
        if (mine) mineChanged = true; else bots.push(answer.id);
    }
    log({ buy, price, quantity, left, mine });
    if (!mine && rate() > 60) return null;
    const kind = price ? `${buy ? "buy" : "sell"} ${quantity} at ${money(price)}` : `${buy ? "buy" : "sell"} ${quantity} at the market price`;
    const filled = quantity - left;
    const outcome = filled === 0 ? (price ? "No match, so it waits in the book." : "Nothing to trade with, so it is dropped.")
        : `Traded ${filled} with ${answer.trades.length} waiting order${answer.trades.length > 1 ? "s" : ""}` + (left === 0 ? "." : price ? `, and ${left} wait in the book.` : `, and ${left} are dropped.`);
    $("event").textContent = `${mine ? "You" : "Bot"}: ${kind}. ${outcome}`;
    return { filled, left, outcome };
}
function fill(buy, t) {
    held += buy ? t.quantity : -t.quantity;
    cash += (buy ? -1 : 1) * t.quantity * t.price;
}
function log(action) {
    actions.unshift(action);
    if (actions.length > 12) actions.pop();
    actionsChanged = true;
}
function describe(a) {
    if (a.cancelled) return "cancelled";
    const filled = a.quantity - a.left;
    if (a.left === 0) return "traded";
    if (!a.price) return filled ? `traded ${filled}, rest dropped` : "dropped";
    return filled ? `traded ${filled}, ${a.left} wait` : "waits";
}
function cancel(id) {
    const order = orders.get(id);
    if (order) log({ buy: order.buy, price: order.price, quantity: order.left, mine: order.mine, cancelled: true });
    if (book.cancel(id)) orders.delete(id);
    mineChanged = true;
}
function cancelBot() {
    while (bots.length) {
        const i = Math.floor(Math.random() * bots.length);
        const id = bots[i], order = orders.get(id);
        bots[i] = bots[bots.length - 1];
        bots.pop();
        if (!order || order.mine) continue;
        cancel(id);
        if (rate() <= 60) $("event").textContent = `Bot: cancels its order to ${order.buy ? "buy" : "sell"} ${order.left} at ${money(order.price)}.`;
        return;
    }
}
function middle() {
    if (book.bestBuy) {
        const buy = book.bestBuy(), sell = book.bestSell();
        return buy && sell ? (buy + sell) / 2 : last;
    }
    const sell = book.levels(false, 1)[0], buy = book.levels(true, 1)[0];
    return sell && buy ? (sell.price + buy.price) / 2 : last;
}
function botTurn() {
    const center = middle();
    mood += (Math.random() - 0.5) * 0.02 + (0.5 - mood) * 0.005;
    const roll = Math.random(), buy = Math.random() < mood;
    if (bots.length > 260 || (roll < 0.3 && bots.length > 90)) return cancelBot();
    const quantity = 10 * Math.ceil(-Math.log(1 - Math.random()) * 6);
    if (roll < 0.4) { submit(buy, 0, quantity, false); return; }
    const distance = 1 - Math.log(1 - Math.random()) * 4 - (Math.random() < 0.15 ? 4 : 0);
    const lean = (mood - 0.5) * 30;
    submit(buy, Math.round(center + lean + (buy ? -distance : distance)), quantity, false);
}

function drawSide(rowList, levels, most, now, own) {
    rowList.forEach((row, i) => {
        const level = levels[i], [price, shares, bar] = row.children;
        row.dataset.price = level ? level.price : "";
        price.textContent = level ? money(level.price) : "";
        shares.textContent = level ? level.quantity : "";
        bar.firstChild.style.width = level ? 100 * level.quantity / most * 0.8 + "%" : 0;
        bar.lastChild.textContent = level && own.has(level.price) ? "you" : "";
        row.classList.toggle("hit", !!level && now - (hits.get(level.price) ?? -1e9) < 260);
    });
}
function render(now) {
    const asks = book.levels(false, LEVELS), bids = book.levels(true, LEVELS);
    const most = Math.max(1, ...asks.concat(bids).map((l) => l.quantity));
    const ownBuys = new Set(), ownSells = new Set();
    for (const o of orders.values()) if (o.mine) (o.buy ? ownBuys : ownSells).add(o.price);
    drawSide(askRows, asks, most, now, ownSells);
    drawSide(bidRows, bids, most, now, ownBuys);
    if (hits.size > 400) hits.clear();
    $("gap").textContent = asks[0] && bids[0] ? money(asks[0].price - bids[0].price) : "–";
    $("last").textContent = money(last);
    const profit = (cash + held * last) / 100;
    $("held").textContent = held.toLocaleString();
    $("pnl").textContent = (profit < 0 ? "-$" : "$") + Math.abs(profit).toLocaleString(undefined, { minimumFractionDigits: 2, maximumFractionDigits: 2 });
    if (tradesChanged) {
        tradesChanged = false;
        $("trades").innerHTML = trades.map((t) => `<li class="${t.mine ? "me" : ""}"><span class="${t.buy ? "buy" : "sell"}">${money(t.price)}</span><span>${t.quantity}${t.mine ? " (you)" : ""}</span></li>`).join("");
        const low = Math.min(...prices), high = Math.max(...prices), width = $("line").clientWidth;
        const points = prices.map((p, i) => `${(i / Math.max(1, prices.length - 1) * (width - 4) + 2).toFixed(1)},${(50 - (p - low) / Math.max(1, high - low) * 44).toFixed(1)}`);
        $("line").innerHTML = `<polyline points="${points.join(" ")}" fill="none" stroke="#fff" stroke-width="2" stroke-linejoin="round"/>`;
    }
    if (actionsChanged) {
        actionsChanged = false;
        $("actions").innerHTML = actions.map((a) => `<li class="${a.mine ? "me" : ""}"><span><span class="${a.buy ? "buy" : "sell"}">${a.buy ? "Buy" : "Sell"}</span> ${a.quantity} ${a.price ? "at " + money(a.price) : "at market"}${a.mine ? " (you)" : ""}</span><span class="${describe(a).startsWith("traded") ? "" : "dim"}">${describe(a)}</span></li>`).join("");
    }
    if (mineChanged) {
        mineChanged = false;
        const own = [...orders].filter(([, o]) => o.mine);
        $("mine").innerHTML = own.length ? own.map(([id, o]) => `<li><span><span class="${o.buy ? "buy" : "sell"}">${o.buy ? "Buy" : "Sell"}</span> ${o.left} of ${o.quantity} at ${money(o.price)}</span><button data-id="${id}">Cancel</button></li>`).join("")
            : '<li class="dim">None yet. A limit order that doesn\'t trade right away shows up here.</li>';
    }
}
let ordersPerSecond = 6, done = 0, countedAt = 0;
function rate() { return ordersPerSecond; }
function frame(now) {
    const seconds = Math.min(0.1, (now - before) / 1000);
    before = now;
    if (!paused) {
        owed += seconds * rate();
        const stopAt = performance.now() + 12;
        while (owed >= 1) {
            for (let i = 0; i < 100 && owed >= 1; i++) { botTurn(); owed--; done++; }
            if (performance.now() > stopAt) owed = 0;
        }
    }
    if (now - countedAt > 500) {
        if (rate() > 60 && !paused) $("event").textContent = `Handling ${(Math.round(done / (now - countedAt) * 100) * 10).toLocaleString()} orders per second.`;
        done = 0;
        countedAt = now;
    }
    render(now);
    requestAnimationFrame(frame);
}
function speedChanged() {
    const r = ordersPerSecond = 0.5 * Math.pow(600000, $("speed").value / 100);
    $("rate").textContent = (r < 10 ? r.toFixed(1) : Math.round(r).toLocaleString()) + " orders/s";
}
function formChanged() {
    $("price").disabled = $("tmarket").checked;
    $("send").textContent = `Place ${$("sbuy").checked ? "buy" : "sell"} order`;
}
$("speed").addEventListener("input", speedChanged);
$("form").addEventListener("change", formChanged);
$("pause").onclick = () => { paused = !paused; $("pause").textContent = paused ? "Resume" : "Pause"; };
$("step").onclick = () => { if (!book) return; paused = true; $("pause").textContent = "Resume"; botTurn(); };
$("mine").addEventListener("click", (e) => { if (e.target.dataset.id) cancel(Number(e.target.dataset.id)); });
$("form").addEventListener("submit", (e) => {
    e.preventDefault();
    if (!book) return;
    const quantity = Number($("qty").value), price = $("tmarket").checked ? 0 : Math.round(Number($("price").value) * 100);
    if (!Number.isInteger(quantity) || quantity < 1 || quantity > 100000) { $("msg").textContent = "Shares must be a whole number from 1 to 100,000."; return; }
    if (!$("tmarket").checked && !(price >= 1 && price <= 20000)) { $("msg").textContent = "Price must be from $0.01 to $200.00."; return; }
    $("msg").textContent = submit($("sbuy").checked, price, quantity, true).outcome;
});
speedChanged();
formChanged();
createEngine().then((loaded) => {
    engine = loaded;
    book = new engine.WebBook();
    for (let i = 0; i < 700; i++) botTurn();
    hits.clear();
    const best = book.levels(true, 1)[0];
    if (best && $("price").value === "100.00") $("price").value = (best.price / 100).toFixed(2);
    before = performance.now();
    requestAnimationFrame(frame);
}).catch((error) => { $("event").textContent = "The engine couldn't load in this browser: " + error.message; });