const SITE = "https://visstick-communaute.visstickcb.workers.dev/visxeur/";
export default {
  fetch(r) {
    const u = new URL(r.url), p = u.pathname.replace(/^\/+(visxeur\/)?/i, "").replace(/\/+$/, "");
    if (p === "robots.txt") return new Response("User-agent: *\nAllow: /\n");
    const page = /^[a-z-]+$/i.test(p) ? p.toLowerCase() : p; // un téléphone met une majuscule au début ; un code garde les siennes
    return Response.redirect(SITE + (page || (/^fr\b/i.test(r.headers.get("Accept-Language") || "fr") ? "telecharger" : "download")) + u.search, 302);
  },
};
