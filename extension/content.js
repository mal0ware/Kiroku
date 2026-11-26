// Runs only on the kiroku page (http://localhost:8765). The page posts a
// "kiroku:tabs-request"; we acknowledge it at once (so the page knows the
// extension is installed), ask background.js for the open YouTube tabs, and
// post them back as "kiroku:tabs".

addEventListener("message", (e) => {
  if (e.source !== window || e.origin !== location.origin) return;
  const { type, id } = e.data || {};
  if (type !== "kiroku:tabs-request") return;
  const answer = (data) => postMessage({ type: "kiroku:tabs", id, ...data }, location.origin);
  postMessage({ type: "kiroku:tabs-ack", id }, location.origin);
  chrome.runtime.sendMessage({ type: "tabs" }).then(
    (res) => answer(res || { error: "no answer from the extension" }),
    (err) => answer({ error: String(err) }),
  );
});
