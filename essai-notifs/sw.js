self.addEventListener("push", e => e.waitUntil(self.registration.showNotification("Push " + e.data.text(), { body: "sent you a message" })));
self.addEventListener("fetch", () => {});
