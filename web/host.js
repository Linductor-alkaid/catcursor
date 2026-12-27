"use strict";
const Host = {
  desktop: location.search.includes("desktop"),
  test: location.search.includes("test"),
  scale: 1, yarn: true, busy: false,
  send: message => (window.webkit?.messageHandlers?.cat || window.chrome?.webview)?.postMessage(message),
  frame: () => {}
};
if (Host.desktop) document.documentElement.classList.add("desktop");
window.addEventListener("error", e => Host.send("error " + e.message + " " + e.lineno + ":" + e.colno));
window.addEventListener("unhandledrejection", e => Host.send("error " + String(e.reason)));
// XInput2 supplies all desktop events, including hits on the input-shaped yarn.
// Do not also let WebKit deliver the same physical click to the controller.
if (Host.desktop && window.webkit?.messageHandlers?.cat) {
  for (const type of ["pointerdown", "pointermove", "pointerup", "pointercancel", "wheel"])
    window.addEventListener(type, e => { if (e.isTrusted) e.stopImmediatePropagation(); }, true);
}
