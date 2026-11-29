const $ = (id) => document.getElementById(id);

const sample = `#include <iostream>
using namespace std;

/* Multi-line comment
   main function */
int add(int a, int b) {
    return a + b;
}

int main() {
    int x = 10, y = 20; // single line comment
    float pi = 3.14;
    string url = "http://example.com"; // string er vitore // comment na
    char c = 'A';
    if (x <= y && x != 0) {
        x++;
    }
    cout << url << add(x, y) << endl; /* inline */
    return 0;
}
`;

function esc(s) {
  return String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
}

function setStatus(id, msg, isError = false) {
  const s = $(id);
  s.textContent = msg;
  s.className = "status" + (isError ? " error" : "");
}

async function callApi(path, payload) {
  const res = await fetch(path, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload),
  });
  if (!res.ok) throw new Error("Server error " + res.status);
  return res.json();
}

function loadFile(file, targetId, statusId) {
  if (!file) return;
  const reader = new FileReader();
  reader.onload = () => {
    $(targetId).value = reader.result;
    setStatus(statusId, "Loaded " + file.name);
  };
  reader.readAsText(file);
}

/* ---------- Tabs ---------- */
function showTab(name) {
  document.querySelectorAll(".tab").forEach((b) =>
    b.classList.toggle("active", b.dataset.tab === name));
  document.querySelectorAll(".panel").forEach((p) =>
    p.classList.toggle("active", p.id === name));
}
document.querySelectorAll(".tab:not(:disabled)").forEach((b) =>
  b.addEventListener("click", () => showTab(b.dataset.tab)));

/* ---------- Comment Remover ---------- */
$("runBtn").addEventListener("click", async () => {
  const code = $("commentInput").value;
  if (!code.trim()) { setStatus("status", "Please enter some code first.", true); return; }
  try {
    const data = await callApi("/api/remove-comments", { code });
    $("commentOutput").value = data.result;
    setStatus("status", "Done. " + (code.length - data.result.length) + " characters removed.");
  } catch (e) {
    setStatus("status", "Cannot reach backend: " + e.message, true);
  }
});

$("sampleBtn").addEventListener("click", () => {
  $("commentInput").value = sample;
  setStatus("status", "Sample loaded.");
});

$("clearBtn").addEventListener("click", () => {
  $("commentInput").value = "";
  $("commentOutput").value = "";
  setStatus("status", "");
});

$("copyBtn").addEventListener("click", async () => {
  const text = $("commentOutput").value;
  if (!text) { setStatus("status", "Nothing to copy.", true); return; }
  await navigator.clipboard.writeText(text);
  setStatus("status", "Copied to clipboard.");
});

$("toLexerBtn").addEventListener("click", () => {
  const text = $("commentOutput").value || $("commentInput").value;
  if (!text) { setStatus("status", "Nothing to send.", true); return; }
  $("lexInput").value = text;
  showTab("lexer");
});

$("fileInput").addEventListener("change", (e) =>
  loadFile(e.target.files[0], "commentInput", "status"));

/* ---------- Lexer ---------- */
$("lexSampleBtn").addEventListener("click", () => {
  $("lexInput").value = sample;
  setStatus("lexStatus", "Sample loaded.");
});

$("lexClearBtn").addEventListener("click", () => {
  $("lexInput").value = "";
  $("tokenTable").tBodies[0].innerHTML = "";
  $("symbolTable").tBodies[0].innerHTML = "";
  $("lexSummary").innerHTML = "";
  $("lexErrors").innerHTML = "";
  setStatus("lexStatus", "");
});

$("lexFileInput").addEventListener("change", (e) =>
  loadFile(e.target.files[0], "lexInput", "lexStatus"));

$("lexRunBtn").addEventListener("click", async () => {
  const code = $("lexInput").value;
  if (!code.trim()) { setStatus("lexStatus", "Please enter some code first.", true); return; }
  try {
    const data = await callApi("/api/lexer", {
      code,
      removeComments: $("lexStrip").checked,
    });
    renderLexer(data);
    setStatus("lexStatus",
      "Done. " + data.total + " tokens, " + data.errors.length + " error(s).",
      data.errors.length > 0);
  } catch (e) {
    setStatus("lexStatus", "Cannot reach backend: " + e.message, true);
  }
});

function renderLexer(data) {
  let chips = `<span class="chip total">Total: ${data.total}</span>`;
  for (const [type, cnt] of Object.entries(data.counts)) {
    chips += `<span class="chip badge-${type}">${type}: ${cnt}</span>`;
  }
  $("lexSummary").innerHTML = chips;

  if (data.errors.length) {
    $("lexErrors").innerHTML = '<div class="error-box"><b>Lexical Errors</b><ul>' +
      data.errors.map((e) => `<li>Line ${e.line}: ${esc(e.message)}</li>`).join("") +
      "</ul></div>";
  } else {
    $("lexErrors").innerHTML = "";
  }

  $("tokenTable").tBodies[0].innerHTML = data.tokens.map((t, i) =>
    `<tr><td>${i + 1}</td><td>${t.line}</td><td class="mono">${esc(t.lexeme)}</td>` +
    `<td><span class="badge badge-${t.type}">${t.type}</span></td></tr>`).join("");

  $("symbolTable").tBodies[0].innerHTML = data.symbols.length
    ? data.symbols.map((s, i) =>
        `<tr><td>${i + 1}</td><td class="mono">${esc(s.name)}</td>` +
        `<td class="mono">${esc(s.type)}</td><td>${s.kind}</td>` +
        `<td>${s.line}</td><td>${esc(s.scope)}</td></tr>`).join("")
    : '<tr><td colspan="6" class="muted">No symbols found.</td></tr>';
}

/* ---------- Grammar tools (Left Recursion / Left Factoring) ---------- */
function setupGrammarTool(p, endpoint, samples) {
  let si = 0;

  $(p + "SampleBtn").addEventListener("click", () => {
    $(p + "Input").value = samples[si % samples.length];
    si++;
    setStatus(p + "Status", "Sample loaded.");
  });

  $(p + "RunBtn").addEventListener("click", async () => {
    const grammar = $(p + "Input").value;
    if (!grammar.trim()) { setStatus(p + "Status", "Please enter a grammar first.", true); return; }
    try {
      const data = await callApi(endpoint, { grammar });
      if (data.error) {
        setStatus(p + "Status", data.error, true);
        $(p + "Output").value = "";
        $(p + "Steps").innerHTML = "";
        return;
      }
      $(p + "Output").value = data.result;
      $(p + "Steps").innerHTML = data.steps
        .map((s) => `<li class="mono">${esc(s)}</li>`).join("");
      setStatus(p + "Status", data.changed ? "Done." : "No change needed.");
    } catch (e) {
      setStatus(p + "Status", "Cannot reach backend: " + e.message, true);
    }
  });

  $(p + "ClearBtn").addEventListener("click", () => {
    $(p + "Input").value = "";
    $(p + "Output").value = "";
    $(p + "Steps").innerHTML = "";
    setStatus(p + "Status", "");
  });

  $(p + "CopyBtn").addEventListener("click", async () => {
    const text = $(p + "Output").value;
    if (!text) { setStatus(p + "Status", "Nothing to copy.", true); return; }
    await navigator.clipboard.writeText(text);
    setStatus(p + "Status", "Copied to clipboard.");
  });
}

setupGrammarTool("lr", "/api/left-recursion", [
  "E -> E + T | T\nT -> T * F | F\nF -> ( E ) | id",
  "S -> A a | b\nA -> A c | S d | e",
]);

setupGrammarTool("lf", "/api/left-factoring", [
  "A -> a b | a c | d",
  "S -> i E t S | i E t S e S | a\nE -> b",
]);

$("lrNextBtn").addEventListener("click", () => {
  const text = $("lrOutput").value;
  if (!text) { setStatus("lrStatus", "Nothing to send. Age run koro.", true); return; }
  $("lfInput").value = text;
  showTab("factoring");
});

$("lfNextBtn").addEventListener("click", () => {
  const text = $("lfOutput").value;
  if (!text) { setStatus("lfStatus", "Nothing to send. Age run koro.", true); return; }
  $("ffInput").value = text;
  showTab("ff");
});

/* ---------- FIRST / FOLLOW ---------- */
const ffSamples = [
  "E -> T E'\nE' -> + T E' | ε\nT -> F T'\nT' -> * F T' | ε\nF -> ( E ) | id",
  "S -> A B\nA -> a | ε\nB -> b | ε",
];
let ffSi = 0;

$("ffSampleBtn").addEventListener("click", () => {
  $("ffInput").value = ffSamples[ffSi % ffSamples.length];
  ffSi++;
  setStatus("ffStatus", "Sample loaded.");
});

$("ffClearBtn").addEventListener("click", () => {
  $("ffInput").value = "";
  $("ffTable").tBodies[0].innerHTML = "";
  $("ffSteps").innerHTML = "";
  setStatus("ffStatus", "");
});

function setStr(arr) {
  return arr.length ? "{ " + arr.map(esc).join(", ") + " }" : "{ }";
}

$("ffRunBtn").addEventListener("click", async () => {
  const grammar = $("ffInput").value;
  if (!grammar.trim()) { setStatus("ffStatus", "Please enter a grammar first.", true); return; }
  try {
    const data = await callApi("/api/first-follow", { grammar });
    if (data.error) {
      setStatus("ffStatus", data.error, true);
      $("ffTable").tBodies[0].innerHTML = "";
      $("ffSteps").innerHTML = "";
      return;
    }
    $("ffTable").tBodies[0].innerHTML = data.rows.map((r) =>
      `<tr><td class="mono">${esc(r.nt)}${r.nt === data.start ? ' <span class="muted">(start)</span>' : ""}</td>` +
      `<td>${r.nullable ? "Yes" : "No"}</td>` +
      `<td class="mono">${setStr(r.first)}</td>` +
      `<td class="mono">${setStr(r.follow)}</td></tr>`).join("");
    $("ffSteps").innerHTML = data.steps.map((s) => `<li class="mono">${esc(s)}</li>`).join("");
    setStatus("ffStatus", "Done.");
  } catch (e) {
    setStatus("ffStatus", "Cannot reach backend: " + e.message, true);
  }
});

$("ffNextBtn").addEventListener("click", () => {
  const text = $("ffInput").value;
  if (!text.trim()) { setStatus("ffStatus", "Nothing to send.", true); return; }
  $("llInput").value = text;
  showTab("ll1");
});

/* ---------- LL(1) Table ---------- */
const llSamples = [
  "E -> T E'\nE' -> + T E' | ε\nT -> F T'\nT' -> * F T' | ε\nF -> ( E ) | id",
  "S -> i E t S | i E t S e S | a\nE -> b",
];
let llSi = 0;

$("llSampleBtn").addEventListener("click", () => {
  $("llInput").value = llSamples[llSi % llSamples.length];
  llSi++;
  setStatus("llStatus", "Sample loaded.");
});

$("llClearBtn").addEventListener("click", () => {
  $("llInput").value = "";
  $("llTable").innerHTML = "";
  $("llVerdict").innerHTML = "";
  $("parseTable").tBodies[0].innerHTML = "";
  $("parseVerdict").innerHTML = "";
  setStatus("llStatus", "");
  setStatus("parseStatus", "");
});

$("llRunBtn").addEventListener("click", async () => {
  const grammar = $("llInput").value;
  if (!grammar.trim()) { setStatus("llStatus", "Please enter a grammar first.", true); return; }
  try {
    const data = await callApi("/api/ll1-table", { grammar });
    if (data.error) {
      setStatus("llStatus", data.error, true);
      $("llTable").innerHTML = "";
      $("llVerdict").innerHTML = "";
      return;
    }
    renderLL1(data);
    setStatus("llStatus", "Done.");
  } catch (e) {
    setStatus("llStatus", "Cannot reach backend: " + e.message, true);
  }
});

function renderLL1(d) {
  let html = "<thead><tr><th></th>" +
    d.terminals.map((t) => `<th class="mono">${esc(t)}</th>`).join("") + "</tr></thead><tbody>";
  for (const nt of d.nonterminals) {
    html += `<tr><th class="mono rowhead">${esc(nt)}</th>`;
    for (const t of d.terminals) {
      const cell = (d.table[nt] || {})[t] || [];
      if (!cell.length) html += "<td></td>";
      else html += `<td class="mono ${cell.length > 1 ? "cell-conflict" : "cell-prod"}">` +
        cell.map(esc).join("<br>") + "</td>";
    }
    html += "</tr>";
  }
  html += "</tbody>";
  $("llTable").innerHTML = html;

  if (d.isLL1) {
    $("llVerdict").innerHTML = '<div class="ok-box"><b>Grammar is LL(1)</b> (kono cell e conflict nai)</div>';
  } else {
    $("llVerdict").innerHTML = '<div class="error-box"><b>Not LL(1)</b>, conflict ache:<ul>' +
      d.conflicts.map((c) => `<li class="mono">${esc(c)}</li>`).join("") + "</ul></div>";
  }
}

/* ---------- String Parser ---------- */
$("parseRunBtn").addEventListener("click", async () => {
  const grammar = $("llInput").value;
  const input = $("parseInput").value;
  if (!grammar.trim()) { setStatus("parseStatus", "Age grammar dao.", true); return; }
  if (!input.trim()) { setStatus("parseStatus", "Input string dao.", true); return; }
  try {
    const data = await callApi("/api/parse-string", { grammar, input });
    if (data.error && !data.trace) {
      setStatus("parseStatus", data.error, true);
      return;
    }
    $("parseTable").tBodies[0].innerHTML = data.trace.map((s, i) =>
      `<tr><td>${i + 1}</td><td class="mono">${esc(s.stack)}</td>` +
      `<td class="mono">${esc(s.input)}</td><td class="mono">${esc(s.action)}</td></tr>`).join("");

    let v = data.accepted
      ? '<div class="ok-box"><b>Accepted</b>: string ta grammar er language e ache.</div>'
      : `<div class="error-box"><b>Rejected</b>: ${esc(data.error)}</div>`;
    if (!data.isLL1) v += '<div class="note">Warning: grammar LL(1) na, tai parse result nirbhorjoggo na-o hote pare.</div>';
    $("parseVerdict").innerHTML = v;
    setStatus("parseStatus", data.accepted ? "Accepted." : "Rejected.", !data.accepted);
  } catch (e) {
    setStatus("parseStatus", "Cannot reach backend: " + e.message, true);
  }
});