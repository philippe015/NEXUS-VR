const MAX_BODY_BYTES = 32 * 1024;
const MAX_REQUESTS_PER_IP_PER_HOUR = 5;

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    if (request.method === "GET" && url.pathname === "/health") {
      return Response.json({ service: "nexus-vr-report-api", status: "health-route-only-not-e2e-validated", mode: "public-issue-consent-required" });
    }
    if (request.method !== "POST" || url.pathname !== "/v1/reports") return new Response("Not found", { status: 404 });
    if (!env.REPORTS || !env.GITHUB_TOKEN || !env.GITHUB_REPOSITORY || !env.RATE_LIMIT_SALT) {
      return Response.json({ error: "service_not_configured" }, { status: 503 });
    }
    const length = Number(request.headers.get("content-length") || 0);
    if (length > MAX_BODY_BYTES) return Response.json({ error: "payload_too_large" }, { status: 413 });
    const source = await request.text();
    if (new TextEncoder().encode(source).length > MAX_BODY_BYTES) return Response.json({ error: "payload_too_large" }, { status: 413 });

    let report;
    try { report = JSON.parse(source); } catch { return Response.json({ error: "invalid_json" }, { status: 400 }); }
    if (!report || report.schemaVersion !== "1.0" || report.product !== "NEXUS VR"
      || report.automaticallyAnonymized !== true || report.explicitUploadConsent !== true) {
      return Response.json({ error: "invalid_or_non_anonymized_report" }, { status: 400 });
    }
    if (!/^[A-Za-z0-9_.-]+\/[A-Za-z0-9_.-]+$/.test(env.GITHUB_REPOSITORY))
      return Response.json({ error: "invalid_repository_configuration" }, { status: 503 });

    const ip = request.headers.get("CF-Connecting-IP") || "unknown";
    const ipHash = await digest(`${env.RATE_LIMIT_SALT}:${ip}`);
    const coordinator = env.REPORTS.get(env.REPORTS.idFromName("public-report-coordinator-v1"));
    const result = await coordinator.fetch("https://internal/accept", {
      method: "POST",
      headers: { "content-type": "application/json" },
      body: JSON.stringify({ report: sanitizeReport(report), ipHash, repository: env.GITHUB_REPOSITORY }),
    });
    const responseHeaders = new Headers({ "content-type": "application/json", "cache-control": "no-store" });
    const retryAfter = result.headers.get("retry-after");
    if (retryAfter) responseHeaders.set("retry-after", retryAfter);
    return new Response(result.body, { status: result.status, headers: responseHeaders });
  },
};

function sanitizeText(value, limit = 500) {
  return String(value).slice(0, limit)
    .replace(/([A-Z]:\\Users\\)[^\\\s]+/gi, "$1<UTILISATEUR>")
    .replace(/(\\\\)[^\\\s]+\\([^\\\s]+\\)/g, "$1<PC>\\$2\\")
    .replace(/\/home\/[^/\s]+/g, "/home/<UTILISATEUR>")
    .replace(/authorization\s*[:=]\s*[A-Za-z]+\s+[^\s,;]+/gi, "authorization=<MASQUÉ>")
    .replace(/\bBearer\s+[A-Za-z0-9._~+/-]+=*/gi, "Bearer <MASQUÉ>")
    .replace(/(?:access_?token|refresh_?token|token|password|passwd|api[_-]?key)\s*[:=]\s*[^\s,;]+/gi, "secret=<MASQUÉ>")
    .replace(/\b[A-Z0-9._%+-]+@[A-Z0-9.-]+\.[A-Z]{2,}\b/gi, "<EMAIL>")
    .replace(/\b(?:ip|ipaddress|remoteaddress|localaddress)\s*[:=]\s*(?:[0-9]{1,3}\.){3}[0-9]{1,3}\b/gi, "IP=<MASQUÉ>");
}

function sanitizeReport(report) {
  const strings = ["schemaVersion", "product", "reason", "gameVersion", "gitCommit", "unrealVersion", "platform", "map", "openxrSystem", "openxrRuntime"];
  const numbers = ["fpsAverage", "frameTimeAverageMs", "frameTimeP95Ms", "ramAvailableBytes", "vramDedicatedBytes", "vramTexturePoolBytes", "errors", "fatalCrashes", "openxrErrors", "graphicsErrors", "controllerIssues"];
  const booleans = ["headsetEnabled", "leftControllerTracked", "rightControllerTracked", "leftGripPressed", "rightGripPressed"];
  const clean = {};
  for (const key of strings) if (typeof report[key] === "string") clean[key] = sanitizeText(report[key], key === "gitCommit" ? 40 : 180);
  for (const key of numbers) if (typeof report[key] === "number" && Number.isFinite(report[key])) clean[key] = report[key];
  for (const key of booleans) if (typeof report[key] === "boolean") clean[key] = report[key];
  clean.automaticallyAnonymized = true;
  clean.explicitUploadConsent = true;
  clean.recentEvents = Array.isArray(report.recentEvents)
    ? report.recentEvents.filter((event) => typeof event === "string").slice(0, 24).map((event) => sanitizeText(event, 500))
    : [];
  return clean;
}

async function digest(value) {
  const bytes = new TextEncoder().encode(value);
  const hash = await crypto.subtle.digest("SHA-256", bytes);
  return [...new Uint8Array(hash)].map((b) => b.toString(16).padStart(2, "0")).join("");
}

function upstreamRetryHeaders(response) {
  const raw = response.headers.get("retry-after");
  const reset = Number(response.headers.get("x-ratelimit-reset") || 0);
  const retrySeconds = raw && /^\d+$/.test(raw) ? Number(raw) : Math.max(0, reset - Math.floor(Date.now() / 1000));
  return retrySeconds > 0 ? { "retry-after": String(Math.min(retrySeconds, 3600)) } : {};
}

export class ReportCoordinator {
  constructor(state, env) {
    this.state = state;
    this.env = env;
    this.serial = Promise.resolve();
  }

  fetch(request) {
    const pending = this.serial.then(() => this.accept(request));
    this.serial = pending.catch(() => {});
    return pending;
  }

  async accept(request) {
    if (request.method !== "POST") return new Response("Not found", { status: 404 });
    const { report, ipHash, repository } = await request.json();
    const token = this.env.GITHUB_TOKEN;
    const now = Date.now();
    const rateKey = `rate:${ipHash}`;
    const storedTimes = await this.state.storage.get(rateKey) || [];
    const recent = storedTimes.filter((timestamp) => now - timestamp < 3600000);
    if (recent.length >= MAX_REQUESTS_PER_IP_PER_HOUR) {
      const retryAfter = Math.max(1, Math.ceil((recent[0] + 3600000 - now) / 1000));
      return Response.json({ error: "rate_limited" }, { status: 429, headers: { "retry-after": String(retryAfter) } });
    }
    recent.push(now);
    await this.state.storage.put(rateKey, recent);
    // The global coordinator prunes expired hashed-IP buckets; no source IP is persisted.
    const allRateBuckets = await this.state.storage.list({ prefix: "rate:" });
    for (const [key, timestamps] of allRateBuckets) {
      const valid = timestamps.filter((timestamp) => now - timestamp < 3600000);
      if (valid.length) await this.state.storage.put(key, valid);
      else await this.state.storage.delete(key);
    }

    const event = Array.isArray(report.recentEvents) ? report.recentEvents.find((line) => typeof line === "string" && line.length) || "" : "";
    const fingerprint = await digest([report.gameVersion, report.map, report.reason, event].join("\n").toLowerCase());
    const issueKey = `issue:${fingerprint}`;
    let issue = await this.state.storage.get(issueKey);
    const safeVersion = String(report.gameVersion || "version inconnue").replace(/[\r\n`]/g, " ").slice(0, 32);
    const safeReason = String(report.reason || "Anomalie").replace(/[\r\n`]/g, " ").slice(0, 90);
    const title = `[NEXUS VR ${safeVersion}] ${safeReason}`;
    const body = `Rapport transmis après consentement explicite du joueur. Les issues de ce dépôt sont publiques.\n\nCommit: \`${String(report.gitCommit || "unknown").slice(0, 40)}\`\nCarte: \`${String(report.map || "unknown").slice(0, 100)}\`\n\n\`\`\`json\n${JSON.stringify(report, null, 2).replace(/```/g, "&#96;&#96;&#96;").slice(0, 18000)}\n\`\`\``;
    const headers = { authorization: `Bearer ${token}`, accept: "application/vnd.github+json", "x-github-api-version": "2022-11-28", "content-type": "application/json" };
    const base = `https://api.github.com/repos/${repository}/issues`;
    if (issue?.number) {
      const response = await fetch(`${base}/${issue.number}/comments`, { method: "POST", headers, body: JSON.stringify({ body: `Rapport similaire reçu (${new Date(now).toISOString()}).\n\n${body}` }) });
      if (!response.ok) return Response.json({ error: "github_comment_failed" }, { status: 502, headers: upstreamRetryHeaders(response) });
      return Response.json({ status: "grouped", issue: issue.number, url: issue.url });
    }
    const response = await fetch(base, { method: "POST", headers, body: JSON.stringify({ title, body }) });
    if (!response.ok) return Response.json({ error: "github_issue_create_failed" }, { status: 502, headers: upstreamRetryHeaders(response) });
    issue = await response.json();
    await this.state.storage.put(issueKey, { number: issue.number, url: issue.html_url });
    return Response.json({ status: "created", issue: issue.number, url: issue.html_url }, { status: 201 });
  }
}
