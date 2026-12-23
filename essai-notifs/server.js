const http = require("http"), fs = require("fs"), wp = require("web-push"); const k = wp.generateVAPIDKeys(); wp.setVapidDetails("https://example.com", k.publicKey, k.privateKey);
const log = m => console.log(new Date().toISOString().slice(11, 23) + "  " + m); const types = { html: "text/html", js: "text/javascript", json: "application/manifest+json", png: "image/png" };
http.createServer((q, r) => { let b = ""; q.on("data", d => b += d).on("end", async () => { const p = q.url.split("?")[0].slice(1);
  if (p === "key") return r.end(k.publicKey);
  if (p === "log") { log("page: " + b); return r.end(); }
  if (p === "sub") { fs.writeFileSync("sub.json", b); log("subscribed at " + new URL(JSON.parse(b).endpoint).host); return r.end(); }
  if (p === "send") { try { const x = await wp.sendNotification(JSON.parse(fs.readFileSync("sub.json")), q.url.split("?")[1]); log("sent " + q.url.split("?")[1] + " " + x.statusCode); } catch (e) { log("send failed " + e); } return r.end(); }
  try { r.setHeader("content-type", types[p.split(".").pop()] || "text/plain"); r.end(fs.readFileSync(p)); } catch { r.statusCode = 404; r.end(); } }); }).listen(8765);
