/*
 * Reef colorimeter card for Home Assistant (Lovelace).
 *
 * Reaction timers, measurement, choice between tests of the same colour and
 * last result of a reef colorimeter (ESPHome device), with its trend and the
 * dose the dosing pumps propose from it (yes or no before anything is set on
 * a pump). The card talks to the
 * device through the actions that the firmware registers in Home Assistant
 * (esphome.<device>_get_state, _measure, _timer_start...): it works from
 * anywhere Home Assistant does, the browser never calls the device itself.
 *
 *   type: custom:reef-colorimeter-card
 *   device: reef_colorimeter            # name of the ESPHome device, with underscores
 *   entity: sensor.reef_colorimeter_status   # optional: refreshes the card at once
 *   url: http://192.168.1.50            # optional: link to the page of the device
 *   title: Colorimeter                  # optional
 *
 * Station and calibration are done on the page of the device (they need to
 * draw on a picture).
 */
const VERSION = "0.4.0";

const TEXT = {
  en: {
    power_off: "Power off", power_off_ask: "Put the device to sleep? Only its button wakes it up.", timers_lost: "Running timers will be lost.",
    asleep: "The device is asleep. Press its button to wake it up.", maybe_asleep: "The device does not answer. If it is asleep, press its button.",
    power_off_failed: "Power off failed: is the firmware of the device up to date?",
    title: "Reef colorimeter", unavailable: "The device does not answer.", no_test: "No calibrated test yet: open the page of the device.",
    auto: "Automatic (by colour)", measure: "Measure", measuring: "Measuring…", start: "Start", cancel: "Cancel", dismiss: "Dismiss",
    ready: "ready", which: "This colour fits several tests. Which one is it?", drop: "Drop", sent: "sent to Home Assistant",
    queued: "waiting for Home Assistant", not_sent: "not sent", waiting: "{n} value(s) waiting for Home Assistant", send: "Send now",
    page: "Page of the device", sled_open: "The sled is open.", ask_minutes: "Reaction time of this test, in minutes?", ago: "{t} ago", station: "Set up the station on the page of the device first.",
    by_timer: "recognised thanks to its timer", by_colour: "recognised by its colour", by_user: "chosen", by_fixed: "", by_closest: "closest chart",
    up: "rising", down: "falling", stable: "stable", against: "against {v}", local: "values kept by the device", asking: "Home Assistant is working out the dose…",
    no_answer: "No answer from reeftank about the dose", dose: "Dose", per_day: "a day", limited: "change capped by the pump", apply: "Apply", not_now: "Not now",
    apply_after: "Apply after all", retry: "Try again", declined: "Left pending: nothing was changed on the pump.", applying: "Applying…", applied: "Dose applied on the pump.",
    confirmed: "Current dose confirmed: nothing to change.", suspect: "This value does not fit the history: test again. The dose is not changed.",
    stale: "This proposal is outdated (a newer test, or the dose was changed meanwhile). Nothing was applied.", failed: "The dose was not applied",
    unknown: "The pump of this proposal is no longer known to Home Assistant. Nothing was applied.",
  },
  fr: {
    power_off: "Mettre en veille", power_off_ask: "Mettre le boîtier en veille ? Seul son bouton le réveille.", timers_lost: "Les minuteries en cours seront perdues.",
    asleep: "Le boîtier est en veille. Appuyez sur son bouton pour le réveiller.", maybe_asleep: "Le boîtier ne répond pas. S'il est en veille, appuyez sur son bouton.",
    power_off_failed: "Mise en veille impossible : le firmware du boîtier est-il à jour ?",
    title: "Colorimètre récifal", unavailable: "Le boîtier ne répond pas.", no_test: "Aucun test étalonné : ouvrez la page du boîtier.",
    auto: "Automatique (à la couleur)", measure: "Mesurer", measuring: "Mesure…", start: "Lancer", cancel: "Annuler", dismiss: "Retirer",
    ready: "prêt", which: "Cette couleur correspond à plusieurs tests. Lequel est-ce ?", drop: "Abandonner", sent: "envoyé à Home Assistant",
    queued: "en attente de Home Assistant", not_sent: "non envoyé", waiting: "{n} valeur(s) en attente de Home Assistant", send: "Envoyer",
    page: "Page du boîtier", sled_open: "Le tiroir est ouvert.", ask_minutes: "Temps de réaction de ce test, en minutes ?", ago: "il y a {t}", station: "Configurez d'abord le poste sur la page du boîtier.",
    by_timer: "reconnu grâce à la minuterie", by_colour: "reconnu à la couleur", by_user: "choisi", by_fixed: "", by_closest: "nuancier le plus proche",
    up: "en hausse", down: "en baisse", stable: "stable", against: "par rapport à {v}", local: "valeurs gardées par le boîtier", asking: "Home Assistant calcule la dose…",
    no_answer: "Pas de réponse de reeftank sur la dose", dose: "Dose", per_day: "par jour", limited: "variation plafonnée par la pompe", apply: "Appliquer", not_now: "Pas maintenant",
    apply_after: "Appliquer quand même", retry: "Réessayer", declined: "Laissée en attente : rien n'a été changé sur la pompe.", applying: "Application en cours…", applied: "Dose appliquée sur la pompe.",
    confirmed: "Dose actuelle confirmée : rien à changer.", suspect: "Cette valeur ne colle pas avec l'historique : refaites le test. La dose n'est pas modifiée.",
    stale: "Cette proposition n'est plus d'actualité (test plus récent, ou dose changée entre-temps). Rien n'a été appliqué.", failed: "La dose n'a pas été appliquée",
    unknown: "La pompe de cette proposition n'est plus connue de Home Assistant. Rien n'a été appliqué.",
  },
};

const mmss = (s) => {
  s = Math.max(0, Math.round(s));
  return `${Math.floor(s / 60)}:${String(s % 60).padStart(2, "0")}`;
};
const esc = (s) => String(s == null ? "" : s).replace(/[&<>"]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));

class ReefColorimeterCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this._state = null;
    this._stateAt = 0;
    this._error = false;
    this._failures = 0;     // refreshes without an answer, in a row
    this._sleepAt = 0;      // when this card put the device to sleep
    this._canSleep = false;
    this._sleepFailed = false;
    this._selected = "auto";
    this._busy = false;
  }

  static getStubConfig() {
    return { device: "reef_colorimeter" };
  }

  setConfig(config) {
    if (!config || !config.device) throw new Error("device is required: the name of the ESPHome device, with underscores");
    this._config = config;
    this._render();
  }

  getCardSize() {
    return 5;
  }

  set hass(hass) {
    const first = !this._hass;
    const before = this._config.entity && this._hass ? this._hass.states[this._config.entity] : undefined;
    this._hass = hass;
    const after = this._config.entity ? hass.states[this._config.entity] : undefined;
    // The status entity moved: something happened on the device
    if (first || (before && after && before.state !== after.state)) this._refresh();
  }

  connectedCallback() {
    this._poll = setInterval(() => {
      if (document.visibilityState === "visible") this._refresh();
    }, 3000);
    this._tick = setInterval(() => this._countdown(), 1000);
  }

  disconnectedCallback() {
    clearInterval(this._poll);
    clearInterval(this._tick);
  }

  _t(key, vars) {
    const lang = this._hass && String(this._hass.language || "en").startsWith("fr") ? "fr" : "en";
    let text = TEXT[lang][key] !== undefined ? TEXT[lang][key] : key;
    for (const [k, v] of Object.entries(vars || {})) text = text.replace(`{${k}}`, v);
    return text;
  }

  async _refresh() {
    if (!this._hass || this._refreshing) return;
    this._refreshing = true;
    try {
      const answer = await this._hass.callWS({
        type: "call_service",
        domain: "esphome",
        service: `${this._config.device}_get_state`,
        service_data: {},
        return_response: true,
      });
      this._failures = 0;
      // Just sent to sleep: it still answers for a second or two
      if (!this._sleepAt || Date.now() - this._sleepAt > 8000) {
        this._sleepAt = 0;
        this._state = answer.response || answer;
        this._canSleep = !!this._state.can_power_off;
        this._stateAt = Date.now();
        this._error = false;
      }
    } catch (e) {
      this._error = true;
      // Gone (asleep, or off the network): no buttons on an old state
      if (++this._failures >= 3) this._state = null;
    }
    this._refreshing = false;
    this._render();
  }

  async _call(action, data) {
    if (!this._hass) return;
    this._busy = true;
    this._render();
    try {
      await this._hass.callService("esphome", `${this._config.device}_${action}`, data || {});
    } catch (e) {
      this._error = true;
    }
    // A measurement lasts a few seconds, a pump answers within a few more:
    // wait for the device to be done
    for (let i = 0; i < 60; i++) {
      await new Promise((ok) => setTimeout(ok, i ? 700 : 250));
      await this._refresh();
      const st = this._state;
      if (!st || (st.state !== "measuring" && !(st.advice || []).some((a) => a.outcome === "applying"))) break;
    }
    this._busy = false;
    this._render();
  }

  async _powerOff() {
    const timers = this._state && (this._state.timers || []).length;
    if (!confirm(this._t("power_off_ask") + (timers ? "\n" + this._t("timers_lost") : ""))) return;
    this._sleepFailed = false;
    try {
      await this._hass.callService("esphome", `${this._config.device}_power_off`, {});
      this._sleepAt = Date.now();
      this._state = null;
    } catch (e) {
      this._sleepFailed = true;
    }
    this._render();
  }

  _left(timer) {
    return timer.remaining_s - (Date.now() - this._stateAt) / 1000;
  }

  _countdown() {
    const st = this._state;
    if (!st || !(st.timers || []).some((x) => !x.ready)) return;
    this.shadowRoot.querySelectorAll("[data-left]").forEach((el) => {
      const timer = st.timers.find((x) => x.test === el.dataset.left);
      if (!timer) return;
      const left = this._left(timer);
      // The end of a countdown changes the buttons: ask the device
      if (left <= 0) this._refresh();
      else el.textContent = mmss(left);
    });
  }

  _render() {
    if (!this._config) return;
    const st = this._state;
    const t = (k, v) => this._t(k, v);
    const title = this._config.title || t("title");
    let body = "";
    if (!st) {
      body = `<div class="note">${esc(this._sleepAt ? t("asleep") : this._error ? t(this._canSleep ? "maybe_asleep" : "unavailable") : "…")}</div>`;
    } else {
      const timers = {};
      (st.timers || []).forEach((x) => (timers[x.test] = x));
      const tests = (st.tests || []).filter((x) => x.calibrated);
      const measuring = st.state === "measuring" || this._busy;
      if (this._sleepFailed) body += `<div class="note err">${esc(t("power_off_failed"))}</div>`;
      if (st.sled === "open") body += `<div class="note">${esc(t("sled_open"))}</div>`;
      if (!st.station) body += `<div class="note warn">${esc(t("station"))}</div>`;
      else if (!tests.length) body += `<div class="note">${esc(t("no_test"))}</div>`;

      // Reaction timers
      if (tests.length) {
        body += `<table class="timers">` + tests.map((x) => {
          const tm = timers[x.id];
          const left = tm ? this._left(tm) : 0;
          const ready = tm && (tm.ready || left <= 0);
          const when = !tm ? (x.wait_s ? mmss(x.wait_s) : "—")
            : ready ? `<span class="badge ok">${esc(t("ready"))}</span>` : `<b data-left="${esc(x.id)}">${mmss(left)}</b>`;
          const timerBtn = tm
            ? `<button class="quiet" data-cancel="${esc(x.id)}">${esc(t(ready ? "dismiss" : "cancel"))}</button>`
            : `<button class="quiet" data-start="${esc(x.id)}" data-wait="${x.wait_s}">${esc(t("start"))}</button>`;
          const go = ready ? `<button data-measure="${esc(x.id)}" ${measuring ? "disabled" : ""}>${esc(t("measure"))}</button>` : "";
          return `<tr class="${ready ? "ready" : ""}"><td class="label">${esc(x.label)}</td><td class="name">${esc(x.name)}</td><td class="when">${when}</td><td class="act">${timerBtn}${go}</td></tr>`;
        }).join("") + `</table>`;
      }

      // Measurement
      if (tests.length) {
        if (this._selected !== "auto" && !tests.some((x) => x.id === this._selected)) this._selected = "auto";
        body += `<div class="row"><select id="test">
            <option value="auto">${esc(t("auto"))}</option>
            ${tests.map((x) => `<option value="${esc(x.id)}" ${x.id === this._selected ? "selected" : ""}>${esc(x.label)} · ${esc(x.name)}</option>`).join("")}
          </select><button id="go" ${measuring ? "disabled" : ""}>${esc(t(measuring ? "measuring" : "measure"))}</button></div>`;
      }

      // The colour fits several tests
      const cands = st.candidates || [];
      if (cands.length) {
        body += `<div class="note warn">${esc(t("which"))}</div><div class="row wrap">` +
          cands.map((c) => `<button data-choose="${esc(c.test)}">${esc(c.label)} · ${esc(c.value)} ${esc(c.unit)}</button>`).join("") +
          `<button class="quiet" id="drop">${esc(t("drop"))}</button></div>`;
      }

      if (st.error && !cands.length) body += `<div class="note err">${esc(st.error)}</div>`;

      // Last result
      const r = st.result;
      if (r) {
        const how = t("by_" + r.chosen_by);
        const sent = r.sent ? "✓ " + t("sent") : r.queued ? "⏳ " + t("queued") : t("not_sent") + (r.note ? ` (${r.note})` : "");
        const age = r.age_s != null ? t("ago", { t: mmss(r.age_s + (Date.now() - this._stateAt) / 1000) }) : "";
        body += `<div class="result"><div class="value">${esc(r.value)} <span class="unit">${esc(r.unit)}</span></div>
          <div class="meta"><span class="badge ${esc(r.status)}">${esc(r.status)}</span> <b>${esc(r.label)}</b> ${esc(r.name)}</div>
          <div class="meta mute">${esc([how, sent, age].filter(Boolean).join(" · "))}</div></div>`;
        if (r.status !== "error") body += this._advice(st, r);
      }

      if (st.queue) {
        body += `<div class="row"><span class="note warn grow">${esc(t("waiting", { n: st.queue }))}</span>${st.ha ? `<button class="quiet" id="send">${esc(t("send"))}</button>` : ""}</div>`;
      }
    }
    const link = this._config.url ? `<a href="${esc(this._config.url)}" target="_blank" rel="noopener" title="${esc(t("page"))}">⚙</a>` : "";
    // Only when the firmware has the deep sleep (package sleep or battery)
    const power = st && st.can_power_off
      ? `<button class="icon" id="power" title="${esc(t("power_off"))}" aria-label="${esc(t("power_off"))}" ${st.state === "measuring" || this._busy ? "disabled" : ""}>⏻</button>` : "";
    this.shadowRoot.innerHTML = `
      <style>
        ha-card { padding: 12px 16px 16px; }
        .head { display: flex; align-items: center; gap: 8px; font-size: 1.2em; font-weight: 500; margin-bottom: 8px; }
        .head .grow, .grow { flex: 1; }
        .head a { text-decoration: none; color: var(--secondary-text-color); font-size: 1.1em; }
        table.timers { width: 100%; border-collapse: collapse; margin-bottom: 10px; }
        table.timers td { padding: 6px 4px; border-bottom: 1px solid var(--divider-color, #ddd); vertical-align: middle; }
        td.label { font-weight: 700; white-space: nowrap; }
        td.name { color: var(--secondary-text-color); font-size: 0.9em; }
        td.when { white-space: nowrap; text-align: right; font-variant-numeric: tabular-nums; }
        td.act { text-align: right; white-space: nowrap; }
        tr.ready td { background: color-mix(in srgb, var(--success-color, #2e8b57) 12%, transparent); }
        .row { display: flex; gap: 8px; align-items: center; margin: 8px 0; }
        .row.wrap { flex-wrap: wrap; }
        select { flex: 1; min-width: 0; padding: 8px; border-radius: 8px; border: 1px solid var(--divider-color, #ccc);
                 background: var(--card-background-color, #fff); color: var(--primary-text-color); font: inherit; }
        button { padding: 8px 14px; border-radius: 8px; border: 1px solid var(--primary-color); background: var(--primary-color);
                 color: var(--text-primary-color, #fff); font: inherit; cursor: pointer; margin-left: 4px; }
        button.quiet { background: none; color: var(--primary-color); }
        button.icon { background: none; border: none; color: var(--secondary-text-color); padding: 0 4px; font-size: 1em; }
        button:disabled { opacity: 0.5; cursor: default; }
        .note { padding: 8px 10px; border-radius: 8px; background: var(--secondary-background-color, #f3f3f3); font-size: 0.95em; }
        .note.warn { background: color-mix(in srgb, var(--warning-color, #c98a00) 18%, transparent); }
        .note.err { background: color-mix(in srgb, var(--error-color, #c0392b) 18%, transparent); }
        .badge { display: inline-block; padding: 1px 8px; border-radius: 20px; font-size: 0.8em; color: #fff; background: var(--secondary-text-color); }
        .badge.ok { background: var(--success-color, #2e8b57); } .badge.warning { background: var(--warning-color, #c98a00); }
        .badge.error { background: var(--error-color, #c0392b); }
        .result { margin-top: 12px; }
        .value { font-size: 2.4em; font-weight: 700; line-height: 1.1; }
        .unit { font-size: 0.5em; font-weight: 400; color: var(--secondary-text-color); }
        .meta { margin-top: 4px; } .mute { color: var(--secondary-text-color); font-size: 0.9em; }
        .trend { margin-top: 8px; } .trend b { font-size: 1.1em; }
        .dose { margin-top: 10px; padding-top: 8px; border-top: 1px solid var(--divider-color, #ddd); }
        .doses { font-size: 1.4em; font-weight: 700; margin: 2px 0; } .doses .arrow { color: var(--secondary-text-color); font-weight: 400; }
        .note.good { background: color-mix(in srgb, var(--success-color, #2e8b57) 15%, transparent); }
        .row.end { justify-content: flex-end; }
      </style>
      <ha-card>
        <div class="head"><span class="grow">${esc(title)}</span>${link}${power}</div>
        ${body}
      </ha-card>`;
    this._bind();
  }

  // What the last value means: its trend and the dose each dosing pump
  // proposes from it. Yes sets the dose on the pump (through the device and
  // the reeftank integration); no changes nothing, the proposal stays pending.
  _advice(st, r) {
    const t = (k, v) => this._t(k, v);
    const lang = this._hass && this._hass.language ? this._hass.language : "en";
    const num = (v) => (+v).toLocaleString(lang, { maximumFractionDigits: 3 });
    let html = "";
    const tr = r.trend;
    if (tr) {
      const arrow = tr.direction === "up" ? "▲" : tr.direction === "down" ? "▼" : "＝";
      html += `<div class="trend">${arrow} <b>${esc((tr.delta > 0 ? "+" : "") + num(tr.delta))} ${esc(r.unit)}</b>
        <span class="mute">${esc(t(tr.direction))} · ${esc(t("against", { v: `${num(tr.previous)} ${r.unit}` }))}${tr.source === "device" ? " · " + esc(t("local")) : ""}</span></div>`;
    }
    for (const a of st.advice || []) {
      const who = `${a.device || a.source}${a.head ? " · #" + a.head : ""}${a.name ? " · " + a.name : ""}`;
      const unit = `${(a.unit || "mL/d").replace("/d", "")} ${t("per_day")}`;
      html += `<div class="dose"><div class="mute">${esc(who)}</div>`;
      if (a.status === "suspect") {
        html += `<div class="note warn">${esc(t("suspect"))} (${esc(num(a.current))} ${esc(unit)})</div>`;
      } else if (a.status === "confirmed" || a.outcome === "confirmed") {
        html += `<div class="note good">✓ ${esc(t("confirmed"))} (${esc(num(a.current))} ${esc(unit)})</div>`;
      } else {
        html += `<div class="doses">${esc(t("dose"))} ${esc(num(a.current))} <span class="arrow">→</span> ${esc(num(a.proposed))} <span class="unit">${esc(unit)}</span></div>`;
        if (a.limited) html += `<div class="mute">${esc(t("limited"))}</div>`;
        const yes = (label) => `<button data-dose="${esc(a.id)}" data-apply="1" ${this._busy ? "disabled" : ""}>${esc(t(label))}</button>`;
        if (!a.outcome) html += `<div class="row end">${yes("apply")}<button class="quiet" data-dose="${esc(a.id)}" data-apply="" ${this._busy ? "disabled" : ""}>${esc(t("not_now"))}</button></div>`;
        else if (a.outcome === "declined") html += `<div class="mute">${esc(t("declined"))}</div><div class="row end">${yes("apply_after")}</div>`;
        else if (a.outcome === "applying") html += `<div class="note warn">${esc(t("applying"))}</div>`;
        else if (a.outcome === "applied") html += `<div class="note good">✓ ${esc(t("applied"))}</div>`;
        else if (a.outcome === "stale" || a.outcome === "unknown") html += `<div class="note warn">${esc(t(a.outcome))}</div>`;
        else html += `<div class="note err">${esc(t("failed"))}${a.message ? " : " + esc(a.message) : ""}</div><div class="row end">${yes("retry")}</div>`;
      }
      html += `</div>`;
    }
    if (r.asking) html += `<div class="mute">${esc(t("asking"))}</div>`;
    else if (r.ha_note) html += `<div class="mute">${esc(t("no_answer"))} : ${esc(r.ha_note)}</div>`;
    return html;
  }

  _bind() {
    const root = this.shadowRoot;
    const on = (sel, fn) => root.querySelectorAll(sel).forEach((el) => el.addEventListener("click", () => fn(el)));
    const select = root.getElementById("test");
    if (select) select.addEventListener("change", () => (this._selected = select.value));
    on("#go", () => this._call("measure", { test: this._selected }));
    on("[data-measure]", (el) => this._call("measure", { test: el.dataset.measure }));
    on("[data-start]", (el) => {
      let seconds = 0;
      // No reaction time known for this test: ask for it
      if (!+el.dataset.wait) {
        const m = parseFloat((prompt(this._t("ask_minutes")) || "").replace(",", "."));
        if (!(m > 0)) return;
        seconds = Math.round(m * 60);
      }
      this._call("timer_start", { test: el.dataset.start, seconds });
    });
    on("[data-cancel]", (el) => this._call("timer_cancel", { test: el.dataset.cancel }));
    on("[data-choose]", (el) => this._call("choose", { test: el.dataset.choose }));
    on("#power", () => this._powerOff());
    on("#drop", () => this._call("discard"));
    on("#send", () => this._call("send_waiting"));
    on("[data-dose]", (el) => this._call("dose_answer", { advice: el.dataset.dose, apply: !!el.dataset.apply }));
  }
}

if (!customElements.get("reef-colorimeter-card")) {
  customElements.define("reef-colorimeter-card", ReefColorimeterCard);
  window.customCards = window.customCards || [];
  window.customCards.push({
    type: "reef-colorimeter-card",
    name: "Reef colorimeter",
    description: "Reaction timers, measurement and last result of a reef colorimeter",
  });
  console.info(`%c REEF-COLORIMETER-CARD %c ${VERSION} `, "background:#0b6fb8;color:#fff", "background:#ddd;color:#000");
}
