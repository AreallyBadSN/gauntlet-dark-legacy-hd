// gauntlet.areallybadsn.fyi: the page comes from the static files, this program only looks after the download.
//   OPEN = "1"        the download is open (anything else: closed)
//   NAS_URL           if set, the download is sent on to this address; otherwise it comes from the R2 bucket FILES
//   UP_KEY (secret)   only while the big file is being sent: lets the owner's PC store it in the bucket
const KEY = "Gauntlet Dark Legacy HD Setup.exe";
const TYPE = "application/vnd.microsoft.portable-executable";

async function same(a, b) {
  const e = new TextEncoder(), [x, y] = await Promise.all([a, b].map(s => crypto.subtle.digest("SHA-256", e.encode(s))));
  return crypto.subtle.timingSafeEqual(x, y);
}

async function upload(req, env, url) {
  if (!env.UP_KEY || !env.FILES || !(await same(req.headers.get("authorization") ?? "", "Bearer " + env.UP_KEY))) return new Response("Not found", { status: 404 });
  const step = url.pathname.slice(4), id = url.searchParams.get("id") ?? "";
  try {
    if (req.method === "POST" && step === "start") {
      const m = await env.FILES.createMultipartUpload(KEY, { httpMetadata: { contentType: TYPE, contentDisposition: `attachment; filename="${KEY}"` } });
      return Response.json({ id: m.uploadId });
    }
    if (req.method === "PUT" && step === "part") return Response.json(await env.FILES.resumeMultipartUpload(KEY, id).uploadPart(Number(url.searchParams.get("n")), req.body.pipeThrough(new FixedLengthStream(Number(url.searchParams.get("size"))))));
    if (req.method === "POST" && step === "done") {
      const o = await env.FILES.resumeMultipartUpload(KEY, id).complete(await req.json());
      return Response.json({ size: o.size, etag: o.etag });
    }
  } catch (e) {
    console.error(JSON.stringify({ step, error: String(e) }));
    return Response.json({ error: String(e) }, { status: 400 });
  }
  return new Response("Not found", { status: 404 });
}

async function download(req, env) {
  if (env.NAS_URL) return Response.redirect(env.NAS_URL, 302);
  const head = req.method === "HEAD";
  const o = head ? await env.FILES?.head(KEY) : await env.FILES?.get(KEY, { range: req.headers, onlyIf: req.headers });
  if (!o) return new Response("The download is not here yet.", { status: 404 });
  const h = new Headers({ "accept-ranges": "bytes", "cache-control": "no-cache", etag: o.httpEtag });
  o.writeHttpMetadata(h);
  if (head) { h.set("content-length", String(o.size)); return new Response(null, { headers: h }); }
  if (!o.body) return new Response(null, { status: req.headers.has("if-match") || req.headers.has("if-unmodified-since") ? 412 : 304, headers: h });
  if (req.headers.has("range") && o.range) {
    const q = o.range, from = q.suffix != null ? Math.max(0, o.size - q.suffix) : q.offset ?? 0, n = Math.min(q.suffix ?? q.length ?? o.size, o.size - from);
    h.set("content-range", `bytes ${from}-${from + n - 1}/${o.size}`); h.set("content-length", String(n));
    return new Response(o.body, { status: 206, headers: h });
  }
  h.set("content-length", String(o.size));
  return new Response(o.body, { headers: h });
}

export default {
  async fetch(req, env) {
    const url = new URL(req.url);
    if (url.pathname.startsWith("/up/")) return upload(req, env, url);
    if (url.pathname === "/get/state") return Response.json({ open: env.OPEN === "1" }, { headers: { "cache-control": "no-store" } });
    if (url.pathname === "/get/setup.exe") {
      if (env.OPEN !== "1") return new Response("The download isn't open yet.", { status: 403 });
      if (req.method !== "GET" && req.method !== "HEAD") return new Response("Not allowed", { status: 405 });
      return download(req, env);
    }
    return env.ASSETS ? env.ASSETS.fetch(req) : new Response("Coming soon.");
  }
};
