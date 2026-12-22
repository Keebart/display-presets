"use strict";

const local = ["localhost", "127.0.0.1"].includes(location.hostname);
const api = (local ? "http://localhost:3000" : "https://www.keebart.com") + "/api/display-contest";
const displays = { sharp_mip: "Sharp MiP", oled: "OLED" };
const el = id => document.getElementById(id);
const euros = new Intl.NumberFormat("en-IE", { style: "currency", currency: "EUR", minimumFractionDigits: 0 });
const dates = new Intl.DateTimeFormat("en-GB", {
  day: "numeric", month: "short", year: "numeric", timeZone: "Europe/Berlin",
});

function node(tag, text, className) {
  const element = document.createElement(tag);
  if (text) element.textContent = text;
  if (className) element.className = className;
  return element;
}

function link(text, href, className) {
  const anchor = node("a", text, className);
  anchor.href = href;
  return anchor;
}

function renderPrizes(amounts) {
  const pool = amounts.reduce((sum, amount) => sum + amount, 0);
  el("total").textContent = euros.format(pool * Object.keys(displays).length);
  for (const badge of document.querySelectorAll(".pool")) {
    badge.replaceChildren(node("b", euros.format(pool)), " in coupons");
  }
  const values = el("prizes").querySelectorAll("b");
  [pool, ...amounts].forEach((value, i) => { values[i].textContent = euros.format(value); });
}

// A month-long submission window exceeds the browser's maximum timer delay.
function refreshAt(boundary) {
  const remaining = boundary - Date.now();
  if (remaining <= 0) return;
  const maxDelay = 2147483647;
  setTimeout(() => {
    if (Date.now() >= boundary) location.reload();
    else refreshAt(boundary);
  }, Math.min(remaining + 1000, maxDelay));
}

function renderSchedule(schedule, phase) {
  const { opens, voting, closes } = schedule;
  // The API boundaries are exclusive end dates at Berlin midnight.
  const range = (start, end) => dates.formatRange(new Date(start), new Date(Date.parse(end) - 1));
  el("submission-dates").textContent = range(opens, voting);
  el("voting-dates").textContent = range(voting, closes);
  el("results-date").textContent = dates.format(new Date(closes));
  el("schedule").hidden = false;
  const next = { preview: opens, submissions: voting, voting: closes }[phase];
  if (next) refreshAt(Date.parse(next));
}

function renderStatus({ phase, login, ready, schedule }) {
  const voting = phase === "voting";
  const status = { submissions: "Submissions open", voting: "Voting open", results: "Final results" }[phase];
  if (status) {
    el("phase").textContent = status;
    el("phase").hidden = false;
  }
  if (schedule) renderSchedule(schedule, phase);
  if (phase === "submissions") {
    el("submit-link").hidden = false;
  } else if (voting || phase === "results") {
    el("submission").textContent = "Submissions have closed. Explore the community presets and their source on GitHub.";
    el("board-link").textContent = voting ? "Vote now ↓" : "See results ↓";
  }
  if (phase === "results") {
    el("voting-info").textContent = "Voting has closed. Here’s how the community voted on each display.";
  }
  if (!voting && !ready) return;
  const account = el("account");
  account.hidden = false;
  if (!ready) {
    account.textContent = "Voting is temporarily unavailable. Please try again later.";
    return;
  }
  if (new URLSearchParams(location.search).get("login") === "failed") {
    const error = el("login-error");
    error.textContent = "GitHub sign-in didn’t finish. Please try again.";
    error.hidden = false;
    history.replaceState(null, "", location.pathname + "#boards");
  }
  account.action = api + (login ? "/auth/signout" : "/auth/signin");
  if (login) account.append(node("strong", "Signed in as @" + login));
  const button = node("button", login ? "Sign out" : "Sign in with GitHub", login ? "btn" : "btn primary");
  button.type = "submit";
  account.append(button);
}

function renderBallot(container, display, inputs, maxChoices) {
  const controls = node("div", "", "ballot");
  const save = node("button", "Save votes", "btn primary");
  save.type = "button";
  save.setAttribute("aria-label", "Save " + displays[display] + " votes");
  const message = node("p");
  message.setAttribute("role", "status");
  const selection = () => inputs.filter(input => input.checked).map(input => input.value);
  const update = () => {
    const count = selection().length;
    for (const input of inputs) input.disabled = count >= maxChoices && !input.checked;
    message.textContent = count + " of " + maxChoices + " selected";
  };
  for (const input of inputs) input.onchange = update;
  update();
  save.onclick = async () => {
    const choices = selection();
    save.disabled = true;
    for (const input of inputs) input.disabled = true;
    message.textContent = "Saving…";
    let result;
    try {
      const response = await fetch(api, {
        method: "PUT", credentials: "include", headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ display, choices }),
      });
      if (response.status === 401) result = "Sign in again to save your votes.";
      else if (response.status === 409) result = "Voting has closed. Refresh for results.";
      else if (!response.ok) throw new Error("Vote request failed (" + response.status + ")");
      else result = choices.length ? "Votes saved." : "Votes cleared.";
    } catch (error) {
      console.error("Could not save display contest ballot", error);
      result = "Couldn’t confirm your votes. Please try again.";
    }
    update();
    save.disabled = false;
    message.textContent = result;
  };
  controls.append(save, message);
  container.append(controls);
}

function renderBoard({ display, entries, choices }, { phase, login, maxChoices }) {
  const container = el(display).querySelector(".results");
  container.replaceChildren();
  if (!entries.length) {
    const empty = node("div", "", "empty");
    const message = {
      submissions: "Reviewed entries will appear here.",
      voting: "No eligible entries on this board.", results: "No entries in this category.",
    }[phase];
    if (message) empty.append(node("p", message));
    empty.append(link("Design for " + displays[display] + " ↗", "designer.html?display=" + display));
    container.append(empty);
    return;
  }
  const list = node("ol", "", "entries");
  const inputs = [];
  for (const entry of entries) {
    const row = node("li");
    const info = node("div");
    const preview = link(entry.name + " ↗", encodeURIComponent(entry.id) + ".html?display=" + display);
    preview.target = "_blank";
    preview.rel = "noopener";
    info.append(preview, node("small", "@" + entry.login));
    if (phase === "results") row.append(node("span", "#" + entry.rank, "rank"));
    row.append(info);
    if (phase === "results") {
      const score = node("strong", entry.votes + (entry.votes === 1 ? " vote" : " votes"));
      if (entry.cents) score.append(node("small", euros.format(entry.cents / 100) + " coupon"));
      row.append(score);
    } else if (phase === "voting" && login) {
      if (entry.own) row.append(node("small", "Your entry"));
      else {
        const label = node("label");
        const input = node("input");
        input.type = "checkbox";
        input.value = entry.id;
        input.checked = choices.includes(entry.id);
        input.setAttribute("aria-label", "Vote for " + entry.name + " on " + displays[display]);
        inputs.push(input);
        label.append(input, "Vote");
        row.append(label);
      }
    }
    list.append(row);
  }
  container.append(list);
  if (inputs.length) renderBallot(container, display, inputs, maxChoices);
}

async function loadContest() {
  // Use one local origin for the OAuth callback and credentialed API requests.
  if (location.origin === "http://127.0.0.1:8765") {
    location.replace("http://localhost:8765/contest.html" + location.hash);
    return;
  }
  try {
    const response = await fetch(api, { credentials: "include", cache: "no-store" });
    if (!response.ok) throw new Error("Contest request failed (" + response.status + ")");
    const contest = await response.json();
    renderPrizes(contest.couponEuros);
    renderStatus(contest);
    for (const board of contest.boards) renderBoard(board, contest);
  } catch (error) {
    console.error("Unable to load display contest", error);
    el("notice").hidden = false;
    el("notice").textContent = "Couldn’t load the contest status or leaderboards. Please refresh to try again.";
  }
}

loadContest();
