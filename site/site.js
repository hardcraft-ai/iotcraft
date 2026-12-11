// Copy buttons on code blocks and prompts.
document.querySelectorAll(".kopioi").forEach((b) => {
  b.addEventListener("click", async () => {
    const t = b.parentElement.querySelector("code").innerText;
    try { await navigator.clipboard.writeText(t); b.textContent = "Copied"; }
    catch { b.textContent = "Select and copy"; }
    setTimeout(() => (b.textContent = "Copy"), 1800);
  });
});
