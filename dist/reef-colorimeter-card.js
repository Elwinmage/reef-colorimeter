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
 *
 * is enough: the card finds the colorimeters of Home Assistant by itself, and
 * offers a choice when there are several. All the options are optional:
 *
 *   device: reef_colorimeter            # name of the ESPHome device, with underscores
 *   entity: sensor.reef_colorimeter_status   # refreshes the card at once
 *   url: http://192.168.1.50            # link to the page of the device
 *   title: Colorimeter
 *
 * Station and calibration need to draw on a picture: the card opens these two
 * screens of the page of the device in a window. The page is read through Home
 * Assistant too (actions _page_request and _page_read), so this works away from
 * home and over HTTPS, where the browser could not open the device itself.
 */
// Version of the firmware it goes with, then a number raised at each change of
// the card: shown in the window of the page, to tell an old copy in the cache
const VERSION = "0.4.0-7";

const TEXT = {
  en: {
    power_off: "Power off", power_off_ask: "Put the device to sleep? Only its button wakes it up.", timers_lost: "Running timers will be lost.",
    asleep: "The device is asleep. Press its button to wake it up.", maybe_asleep: "The device does not answer. If it is asleep, press its button.",
    power_off_failed: "Power off failed: is the firmware of the device up to date?",
    setup: "Station and calibration", set_up: "Set up", calibrate: "Calibrate", close: "Close", loading: "Opening the page of the device…", no_answer_page: "The device did not answer",
    no_device: "No colorimeter found. Is it added to the ESPHome integration of Home Assistant?", device: "Colorimeter", detect: "Automatic (the first one found)",
    card_title: "Title (optional)",
    title: "Reef colorimeter", unavailable: "The device does not answer.", no_test: "No calibrated test yet.",
    auto: "Automatic (by colour)", measure: "Measure", measuring: "Measuring…", start: "Start", cancel: "Cancel", dismiss: "Dismiss",
    ready: "ready", which: "This colour fits several tests. Which one is it?", drop: "Drop", sent: "sent to Home Assistant",
    queued: "waiting for Home Assistant", not_sent: "not sent", waiting: "{n} value(s) waiting for Home Assistant", send: "Send now",
    page: "Page of the device", sled_open: "The sled is open.", ask_minutes: "Reaction time of this test, in minutes?", ago: "{t} ago", station: "Set up the station first: where the vial is, and the exposure.",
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
    setup: "Poste et étalonnage", set_up: "Configurer", calibrate: "Étalonner", close: "Fermer", loading: "Ouverture de la page du boîtier…", no_answer_page: "Le boîtier n'a pas répondu",
    no_device: "Aucun colorimètre trouvé. Est-il ajouté à l'intégration ESPHome de Home Assistant ?", device: "Colorimètre", detect: "Automatique (le premier trouvé)",
    card_title: "Titre (facultatif)",
    title: "Colorimètre récifal", unavailable: "Le boîtier ne répond pas.", no_test: "Aucun test étalonné pour l'instant.",
    auto: "Automatique (à la couleur)", measure: "Mesurer", measuring: "Mesure…", start: "Lancer", cancel: "Annuler", dismiss: "Retirer",
    ready: "prêt", which: "Cette couleur correspond à plusieurs tests. Lequel est-ce ?", drop: "Abandonner", sent: "envoyé à Home Assistant",
    queued: "en attente de Home Assistant", not_sent: "non envoyé", waiting: "{n} valeur(s) en attente de Home Assistant", send: "Envoyer",
    page: "Page du boîtier", sled_open: "Le tiroir est ouvert.", ask_minutes: "Temps de réaction de ce test, en minutes ?", ago: "il y a {t}", station: "Configurez d'abord le poste : place de la fiole et exposition.",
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

const translate = (hass, key, vars) => {
  const lang = hass && String(hass.language || "en").startsWith("fr") ? "fr" : "en";
  let text = TEXT[lang][key] !== undefined ? TEXT[lang][key] : key;
  for (const [k, v] of Object.entries(vars || {})) text = text.replace(`{${k}}`, v);
  return text;
};

const slug = (s) => String(s || "").normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().replace(/[^a-z0-9]+/g, "_").replace(/^_+|_+$/g, "");

// The colorimeters known to Home Assistant: [{ id, name, url, entity }].
// id is the prefix of their actions (esphome.<id>_get_state), which only the
// firmware of the colorimeter registers and which stays there while the device
// sleeps. The device registry adds the name given by the user, the address of
// the page and the status entity: the ESPHome integration registers the project
// of the firmware (elwinmage.reef-colorimeter) as manufacturer and model.
const findColorimeters = (hass) => {
  const actions = (hass && hass.services && hass.services.esphome) || {};
  const found = Object.keys(actions)
    .filter((a) => a.endsWith("_get_state"))
    .map((a) => a.slice(0, -"_get_state".length))
    .filter((id) => ["measure", "timer_start", "send_waiting"].every((x) => actions[`${id}_${x}`]))
    .sort()
    .map((id) => ({ id, device: null }));
  const devices = Object.values((hass && hass.devices) || {})
    .filter((d) => d && !d.via_device_id && d.manufacturer === "elwinmage" && d.model === "reef-colorimeter");
  const pair = (test) => {
    for (const c of found.filter((x) => !x.device)) {
      const fit = devices.filter((d) => test(c.id, d));
      if (fit.length === 1) c.device = devices.splice(devices.indexOf(fit[0]), 1)[0];
    }
  };
  // Ready-made images end their name with the MAC address; else the name; else the only one left
  pair((id, d) => (d.connections || []).some(([kind, mac]) => kind === "mac" && id.endsWith("_" + mac.replace(/:/g, "").slice(-6).toLowerCase())));
  pair((id, d) => slug(d.name) === id || slug(d.name_by_user) === id);
  if (found.filter((x) => !x.device).length === 1) pair(() => true);
  return found.map(({ id, device }) => {
    const entity = device && Object.values(hass.entities || {}).find((e) => e.device_id === device.id && /^sensor\..*_status$/.test(e.entity_id));
    const page = device && device.configuration_url;
    return {
      id,
      name: (device && (device.name_by_user || device.name)) || id.replace(/_/g, " "),
      url: page && /^https?:/.test(page) ? page : "",
      entity: entity ? entity.entity_id : "",
    };
  });
};

const pause = (ms) => new Promise((ok) => setTimeout(ok, ms));

// The requests of the page of the device, through Home Assistant: one at a time
class PageRelay {
  constructor(hass, device) {
    this.hass = hass;  // a function: the current hass
    this.device = device;
    this.queue = Promise.resolve();
    this.closed = false;
  }

  // Answers { code, type, bytes }; progress receives 0 to 1
  request(path, body, post, progress) {
    const job = this.queue.then(() => this._run(path, body || "", !!post, progress || (() => {})));
    this.queue = job.catch(() => {});
    return job;
  }

  async _run(path, body, post, progress) {
    const request = Math.random().toString(36).slice(2, 12);
    // A message to the device is limited to 32 KB
    const parts = body.match(/[\s\S]{1,8000}/g) || [""];
    for (let i = 0; i < parts.length; i++) {
      await this._action("page_request", { request, path, post, body: parts[i], last: i === parts.length - 1 });
    }
    const read = async (offset) => {
      const a = await this._read({ request, offset });
      return { a, piece: Uint8Array.from(atob(a.data || ""), (c) => c.charCodeAt(0)) };
    };
    const start = Date.now();
    // Pictures and exposure take a while: up to two minutes
    while (!this.closed && Date.now() - start < 120000) {
      const { a, piece } = await read(0);
      if (a.unknown) break;
      if (!a.done) {
        await pause(Date.now() - start < 2000 ? 150 : 500);
        continue;
      }
      // One piece at a time: ESPHome drops an answer while the one before is still being sent
      const pieces = [piece];
      let got = piece.length;
      while (got < a.size && !this.closed) {
        progress(got / a.size);
        const next = (await read(got)).piece;
        if (!next.length) break;
        pieces.push(next);
        got += next.length;
      }
      const bytes = new Blob(pieces, { type: a.type });
      if (bytes.size !== a.size) break;
      return { code: a.code, type: a.type, bytes };
    }
    throw new Error(`no answer: ${path}`);
  }

  // An answer can still be lost (the device was sending something else): reading
  // again is harmless, and quicker than the 30 s Home Assistant waits
  async _read(data) {
    for (let i = 0; i < 8 && !this.closed; i++) {
      const call = this._action("page_read", data, true);
      call.catch(() => {});
      const a = await Promise.race([call, pause(3000 + 1000 * i)]);
      if (a) return a;
    }
    throw new Error(`no answer: page_read ${data.offset}`);
  }

  async _action(action, data, answer) {
    const r = await this.hass().callWS({
      type: "call_service", domain: "esphome", service: `${this.device}_${action}`, service_data: data, ...(answer ? { return_response: true } : {}),
    });
    return answer ? r.response || r : r;
  }
}

// Station and calibration, in a window over the dashboard
const openPage = (hass, device, tab, name, onClose) => {
  const t = (k) => translate(hass(), k);
  const relay = new PageRelay(hass, device);
  const box = document.createElement("dialog");
  box.className = "reef-colorimeter-page";
  box.innerHTML = `
    <style>
      dialog.reef-colorimeter-page { padding: 0; border: none; border-radius: 12px; width: min(1000px, 96vw); height: 92vh; height: 92dvh; max-width: none; max-height: none;
        background: var(--card-background-color, #fff); color: var(--primary-text-color, #222); overflow: hidden; }
      dialog.reef-colorimeter-page[open] { display: flex; flex-direction: column; }
      dialog.reef-colorimeter-page::backdrop { background: #0008; }
      .reef-colorimeter-page .bar { display: flex; align-items: center; gap: 8px; padding: 8px 8px 8px 16px; font-weight: 500; }
      .reef-colorimeter-page .bar span { flex: 1; }
      .reef-colorimeter-page .bar button { border: none; background: none; color: inherit; font-size: 20px; line-height: 1; padding: 10px; cursor: pointer; }
      .reef-colorimeter-page .info { padding: 16px; }
      .reef-colorimeter-page .version { padding: 0 16px; opacity: 0.6; font-size: 12px; }
      .reef-colorimeter-page iframe { flex: 1; width: 100%; border: none; }
    </style>
    <div class="bar"><span>${esc(name)} · ${esc(t("setup"))}</span><button aria-label="${esc(t("close"))}" title="${esc(t("close"))}">✕</button></div>
    <div class="info">${esc(t("loading"))} 0 %</div>
    <div class="version">${VERSION}</div>`;
  const toUrl = (blob) => new Promise((ok, ko) => {
    const reader = new FileReader();
    reader.onload = () => ok(reader.result);
    reader.onerror = () => ko(reader.error);
    reader.readAsDataURL(blob);
  });
  let frame = null;
  const listen = async (e) => {
    if (!frame || e.source !== frame.contentWindow || !e.data || !e.data.reefRequest) return;
    const { reefRequest, path, body, post } = e.data;
    const answer = { reefAnswer: reefRequest };
    try {
      if (!String(path).startsWith("/api/")) throw new Error("not available here");
      const r = await relay.request(String(path), body, post);
      answer.code = r.code;
      if (r.type.startsWith("image/")) answer.url = await toUrl(r.bytes);
      else answer.text = await r.bytes.text();
    } catch (err) {
      answer.error = `${t("no_answer_page")} (${(err && err.message) || err})`;
    }
    if (frame.contentWindow) frame.contentWindow.postMessage(answer, "*");
  };
  window.addEventListener("message", listen);
  box.querySelector("button").addEventListener("click", () => box.close());
  box.addEventListener("close", () => {
    relay.closed = true;
    window.removeEventListener("message", listen);
    box.remove();
    onClose();
  });
  document.body.appendChild(box);
  box.showModal();
  (async () => {
    try {
      const page = await relay.request("/", "", false, (part) => {
        const info = box.querySelector(".info");
        if (info) info.textContent = `${t("loading")} ${Math.round(part * 100)} %`;
      });
      const html = await new Response(page.bytes.stream().pipeThrough(new DecompressionStream("gzip"))).text();
      if (relay.closed) return;
      frame = document.createElement("iframe");
      // Its own origin: the page of the device sees nothing of Home Assistant but what goes through listen()
      frame.setAttribute("sandbox", "allow-scripts allow-modals");
      const lang = String(hass().language || "en").replace(/[^A-Za-z-]/g, "");
      frame.srcdoc = html.replace("<head>", `<head><script>window.REEF_EMBED = ${JSON.stringify({ lang, tab })};</scr` + `ipt>`);
      box.querySelector(".version").remove();
      box.querySelector(".info").replaceWith(frame);
    } catch (err) {
      if (!relay.closed) box.querySelector(".info").textContent = `${t("no_answer_page")} (${(err && err.message) || err})`;
    }
  })();
};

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
    this._away = "";        // "sleeping" or "unavailable", from the status entity
    this._selected = "auto";
    this._busy = false;
  }

  static getStubConfig() {
    return {};
  }

  static getConfigElement() {
    return document.createElement("reef-colorimeter-card-editor");
  }

  setConfig(config) {
    this._config = config || {};
    this._picked = "";
    this._detect(true);
    this._render();
  }

  getCardSize() {
    return 5;
  }

  set hass(hass) {
    const old = this._hass;
    this._hass = hass;
    const changed = this._detect(!old);
    const before = this._entity && old ? old.states[this._entity] : undefined;
    const after = this._entity ? hass.states[this._entity] : undefined;
    // The status entity moved: something happened on the device
    if (!old || changed || (before && after && before.state !== after.state)) this._refresh();
  }

  // Which device the card shows: the one of the configuration, the one picked
  // on the card, or the first one found. True when it changed.
  _detect(force) {
    const hass = this._hass;
    if (!hass || !this._config) return false;
    const seen = [hass.services && hass.services.esphome, hass.devices, hass.entities];
    if (!force && this._seen && seen.every((x, i) => x === this._seen[i])) return false;
    this._seen = seen;
    this._found = findColorimeters(hass);
    const wanted = this._config.device ? String(this._config.device).replace(/-/g, "_") : "";
    const picked = this._found.some((c) => c.id === this._picked) ? this._picked : "";
    const id = wanted || picked || (this._found[0] ? this._found[0].id : "");
    const known = this._found.find((c) => c.id === id) || {};
    this._entity = this._config.entity || known.entity || "";
    this._url = this._config.url || known.url || "";
    if (id === this._device) return false;
    this._device = id;
    this._state = null;
    this._error = false;
    this._failures = 0;
    this._sleepAt = 0;
    this._canSleep = false;
    this._sleepFailed = false;
    this._selected = "auto";
    return true;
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
    return translate(this._hass, key, vars);
  }

  async _refresh() {
    // The window of the page has the device for itself
    if (!this._hass || this._refreshing || this._pageOpen) return;
    const device = this._device;
    if (!device) return this._render();
    // Asleep or unreachable, says its status entity: nothing is asked (each
    // try would be an error in the log) until that entity changes
    const status = this._entity && this._hass.states[this._entity];
    this._away = status && ["sleeping", "unavailable"].includes(status.state) ? status.state : "";
    if (this._away) {
      this._state = null;
      this._sleepAt = 0;
      return this._render();
    }
    this._refreshing = true;
    try {
      const answer = await this._hass.callWS({
        type: "call_service",
        domain: "esphome",
        service: `${device}_get_state`,
        service_data: {},
        return_response: true,
      });
      if (device !== this._device) throw new Error("another device was picked");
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
      if (device === this._device) {
        this._error = true;
        // Gone (asleep, or off the network): no buttons on an old state
        if (++this._failures >= 3) this._state = null;
      }
    }
    this._refreshing = false;
    if (device !== this._device) return this._refresh();
    // Not under an open list: it would close
    if (Date.now() > (this._listOpenUntil || 0)) this._render();
  }

  async _call(action, data) {
    if (!this._hass) return;
    this._busy = true;
    this._render();
    try {
      await this._hass.callService("esphome", `${this._device}_${action}`, data || {});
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
      await this._hass.callService("esphome", `${this._device}_power_off`, {});
      this._sleepAt = Date.now();
      this._state = null;
    } catch (e) {
      this._sleepFailed = true;
    }
    this._render();
  }

  // The firmware relays its page (0.4.0 of December 2026 or later)
  _hasPage() {
    const actions = (this._hass && this._hass.services && this._hass.services.esphome) || {};
    return !!(actions[`${this._device}_page_request`] && actions[`${this._device}_page_read`]);
  }

  _openPage(tab) {
    if (this._pageOpen) return;
    this._pageOpen = true;
    const known = (this._found || []).find((c) => c.id === this._device);
    openPage(() => this._hass, this._device, tab, (known && known.name) || this._config.title || this._t("title"), () => {
      this._pageOpen = false;
      this._refresh();
    });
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
    if (!this._device) {
      body = this._hass ? `<div class="note">${esc(t("no_device"))}</div>` : "";
    } else if (!st) {
      body = `<div class="note">${esc(this._sleepAt || this._away === "sleeping" ? t("asleep") : this._away ? t("unavailable") : this._error ? t(this._canSleep ? "maybe_asleep" : "unavailable") : "…")}</div>`;
    } else {
      const timers = {};
      (st.timers || []).forEach((x) => (timers[x.test] = x));
      const tests = (st.tests || []).filter((x) => x.calibrated);
      const measuring = st.state === "measuring" || this._busy;
      if (this._sleepFailed) body += `<div class="note err">${esc(t("power_off_failed"))}</div>`;
      if (st.sled === "open") body += `<div class="note">${esc(t("sled_open"))}</div>`;
      // Straight to the screen that is missing, or to the page of an older firmware
      const go = (tab, label) => this._hasPage() ? `<div class="row end"><button data-page="${tab}">${esc(t(label))}</button></div>`
        : this._url ? `<div class="row end"><a class="open" href="${esc(this._url)}" target="_blank" rel="noopener">${esc(t("page"))}</a></div>` : "";
      if (!st.station) body += `<div class="note warn">${esc(t("station"))}</div>${go("station", "set_up")}`;
      else if (!tests.length) body += `<div class="note">${esc(t("no_test"))}</div>${go("calib", "calibrate")}`;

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
    const link = this._url ? `<a href="${esc(this._url)}" target="_blank" rel="noopener" title="${esc(t("page"))}">⚙</a>` : "";
    // Only when the firmware has the deep sleep (package sleep or battery)
    const power = st && st.can_power_off
      ? `<button class="icon" id="power" title="${esc(t("power_off"))}" aria-label="${esc(t("power_off"))}" ${st.state === "measuring" || this._busy ? "disabled" : ""}>⏻</button>` : "";
    const setup = st && this._hasPage()
      ? `<button class="icon" data-page="${st.station ? "calib" : "station"}" title="${esc(t("setup"))}" aria-label="${esc(t("setup"))}" ${st.state === "measuring" || this._busy ? "disabled" : ""}>◎</button>` : "";
    // Several colorimeters and none in the configuration: choice on the card
    const found = this._found || [];
    const choice = !this._config.device && found.length > 1
      ? `<div class="row"><select id="device" aria-label="${esc(t("device"))}">${found.map((c) => `<option value="${esc(c.id)}" ${c.id === this._device ? "selected" : ""}>${esc(c.name)}</option>`).join("")}</select></div>` : "";
    this.shadowRoot.innerHTML = `
      <style>
        ha-card { padding: 12px 16px 16px; }
        .head { display: flex; align-items: center; gap: 8px; font-size: 1.2em; font-weight: 500; margin-bottom: 8px; }
        .head .grow, .grow { flex: 1; }
        .battery { display: inline-flex; align-items: center; gap: 2px; font-size: .75em; font-weight: 400; color: var(--secondary-text-color); --mdc-icon-size: 20px; }
        .battery.low { color: var(--error-color, #c62828); }
        .head a { text-decoration: none; color: var(--secondary-text-color); font-size: 1.1em; }
        a.open { color: var(--primary-color); }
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
        <div class="head"><span class="grow">${esc(title)}</span>${this._battery(st)}${setup}${link}${power}</div>
        ${choice}
        ${body}
      </ha-card>`;
    this._bind();
  }

  // Level of the cell, when the device measures it (packages battery, main-board)
  _battery(st) {
    if (!st) return "";
    if (st.usb) return `<span class="battery" title="USB"><ha-icon icon="mdi:power-plug"></ha-icon></span>`;
    if (typeof st.battery !== "number") return "";
    const ten = Math.round(st.battery / 10) * 10;
    const icon = ten >= 100 ? "mdi:battery" : ten <= 0 ? "mdi:battery-outline" : `mdi:battery-${ten}`;
    return `<span class="battery ${st.battery <= 15 ? "low" : ""}"><ha-icon icon="${icon}"></ha-icon>${Math.round(st.battery)} %</span>`;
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
    root.querySelectorAll("select").forEach((el) => {
      el.addEventListener("pointerdown", () => (this._listOpenUntil = Date.now() + 10000));
      el.addEventListener("change", () => (this._listOpenUntil = 0));
    });
    const devices = root.getElementById("device");
    if (devices) devices.addEventListener("change", () => {
      this._picked = devices.value;
      this._detect(true);
      this._render();
      this._refresh();
    });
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
    on("[data-page]", (el) => this._openPage(el.dataset.page));
    on("#drop", () => this._call("discard"));
    on("#send", () => this._call("send_waiting"));
    on("[data-dose]", (el) => this._call("dose_answer", { advice: el.dataset.dose, apply: !!el.dataset.apply }));
  }
}

// The form of the dashboard editor: which colorimeter, and a title
class ReefColorimeterCardEditor extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
  }

  setConfig(config) {
    this._config = config;
    this._render();
  }

  set hass(hass) {
    const seen = [hass.services && hass.services.esphome, hass.devices];
    const same = this._hass && seen.every((x, i) => x === this._seen[i]);
    this._hass = hass;
    this._seen = seen;
    // Home Assistant sets hass at every state change: leave the form alone
    if (!same) this._render();
  }

  _render() {
    if (!this._config || !this._hass) return;
    const t = (k) => translate(this._hass, k);
    const found = findColorimeters(this._hass);
    const device = this._config.device ? String(this._config.device).replace(/-/g, "_") : "";
    // Written by hand, or not in Home Assistant right now: kept in the list
    if (device && !found.some((c) => c.id === device)) found.push({ id: device, name: device });
    const title = this.shadowRoot.getElementById("title");
    if (title && this.shadowRoot.activeElement === title) return;  // being typed
    this.shadowRoot.innerHTML = `
      <style>
        label { display: block; margin: 12px 0; color: var(--secondary-text-color); font-size: 0.9em; }
        select, input { display: block; box-sizing: border-box; width: 100%; margin-top: 4px; padding: 10px; border-radius: 8px; font: inherit; font-size: 1rem;
                        border: 1px solid var(--divider-color, #ccc); background: var(--card-background-color, #fff); color: var(--primary-text-color); }
        .note { padding: 8px 10px; border-radius: 8px; background: var(--secondary-background-color, #f3f3f3); }
      </style>
      ${found.length ? "" : `<div class="note">${esc(t("no_device"))}</div>`}
      <label>${esc(t("device"))}<select id="device">
        <option value="">${esc(t("detect"))}</option>
        ${found.map((c) => `<option value="${esc(c.id)}" ${c.id === device ? "selected" : ""}>${esc(c.name)}</option>`).join("")}
      </select></label>
      <label>${esc(t("card_title"))}<input id="title" value="${esc(this._config.title)}"></label>`;
    this.shadowRoot.getElementById("device").addEventListener("change", (e) => this._set("device", e.target.value));
    this.shadowRoot.getElementById("title").addEventListener("input", (e) => this._set("title", e.target.value));
  }

  _set(key, value) {
    const config = { ...this._config };
    if (value) config[key] = value;
    else delete config[key];
    // The page and the status entity belonged to the former device: found again by the card
    if (key === "device") {
      delete config.url;
      delete config.entity;
    }
    this._config = config;
    this.dispatchEvent(new CustomEvent("config-changed", { detail: { config }, bubbles: true, composed: true }));
  }
}

if (!customElements.get("reef-colorimeter-card")) {
  customElements.define("reef-colorimeter-card-editor", ReefColorimeterCardEditor);
  customElements.define("reef-colorimeter-card", ReefColorimeterCard);
  window.customCards = window.customCards || [];
  window.customCards.push({
    type: "reef-colorimeter-card",
    name: "Reef colorimeter",
    preview: true,
    documentationURL: "https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/en/guide.md#7-home-assistant",
    description: "Reaction timers, measurement and last result of a reef colorimeter",
  });
  console.info(`%c REEF-COLORIMETER-CARD %c ${VERSION} `, "background:#0b6fb8;color:#fff", "background:#ddd;color:#000");
}
