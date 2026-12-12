// Copy buttons on code blocks and prompts.
document.querySelectorAll(".kopioi").forEach((b) => {
  b.addEventListener("click", async () => {
    const t = b.parentElement.querySelector("code").innerText;
    try { await navigator.clipboard.writeText(t); b.textContent = "Copied"; }
    catch { b.textContent = "Select and copy"; }
    setTimeout(() => (b.textContent = "Copy"), 1800);
  });
});

// The chat on /ai/: the Hardcraft console's chat.js, on the visitor's own Anthropic key, with this site's documents
// (llms-full.txt) as what it knows. Loaded only when opened.
const aichat = document.getElementById("aichat");
if (aichat) document.getElementById("aichat-open").addEventListener("click", async (ev) => {
  ev.target.textContent = "Loading…";
  try {
    const { chat } = await import(aichat.dataset.chat);
    const docs = async () => document.getElementById("aichat-system").textContent
      + "\n\nThe site's documents:\n\n" + (await (await fetch("/llms-full.txt")).text());
    chat(aichat, { system: docs, effort: "medium", placeholder: "Ask about the build, the wiring, the firmware…",
                   intro: "Ask about choosing a build, wiring it, flashing it or connecting its readings." }).focus();
  } catch (e) { ev.target.textContent = "The chat did not load: " + e.message; }
});
