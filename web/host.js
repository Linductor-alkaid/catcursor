"use strict";
const Host = {
  desktop: location.search.includes("desktop"),
  test: location.search.includes("test"),
  scale: 1, yarn: true, busy: false,
  send: message => window.chrome?.webview?.postMessage(message),
  frame: () => {}
};
if (Host.desktop) document.documentElement.classList.add("desktop");
window.addEventListener("error", e => Host.send("error " + e.message + " " + e.lineno + ":" + e.colno));
window.addEventListener("unhandledrejection", e => Host.send("error " + String(e.reason)));
