import test from "node:test";
import assert from "node:assert/strict";
import receiver from "../worker.js";
import { ReportCoordinator } from "../worker.js";

class MemoryStorage {
  values = new Map();
  async get(key) { return this.values.get(key); }
  async put(key, value) { this.values.set(key, value); }
  async delete(key) { this.values.delete(key); }
  async list({ prefix }) { return new Map([...this.values].filter(([key]) => key.startsWith(prefix))); }
}

function validReport(overrides = {}) {
  return {
    schemaVersion: "1.0", product: "NEXUS VR", automaticallyAnonymized: true, explicitUploadConsent: true,
    gameVersion: "0.1.7-dev", gitCommit: "0123456789abcdef0123456789abcdef01234567",
    map: "NexusCity", reason: "erreur de test", recentEvents: ["LogD3D12RHI Error: test"],
    ...overrides,
  };
}

test("creates a public issue after accepting an anonymized report and groups duplicates", async () => {
  const state = { storage: new MemoryStorage() };
  const coordinator = new ReportCoordinator(state, { GITHUB_TOKEN: "test-only-secret" });
  const calls = [];
  const oldFetch = globalThis.fetch;
  globalThis.fetch = async (url, init) => {
    calls.push({ url: String(url), init });
    if (String(url).endsWith("/issues"))
      return Response.json({ number: 42, html_url: "https://github.com/test/repo/issues/42" }, { status: 201 });
    return Response.json({ id: 1 }, { status: 201 });
  };
  try {
    const payload = { report: validReport(), ipHash: "hashed-ip", repository: "test/repo" };
    const created = await coordinator.fetch(new Request("https://internal/accept", { method: "POST", body: JSON.stringify(payload) }));
    assert.equal(created.status, 201);
    assert.equal((await created.json()).status, "created");
    const duplicate = await coordinator.fetch(new Request("https://internal/accept", { method: "POST", body: JSON.stringify(payload) }));
    assert.equal(duplicate.status, 200);
    assert.equal((await duplicate.json()).status, "grouped");
    assert.equal(calls.length, 2);
    assert.match(calls[0].url, /\/issues$/);
    assert.match(calls[1].url, /\/issues\/42\/comments$/);
    assert.equal(calls[0].init.headers.authorization, "Bearer test-only-secret");
  } finally { globalThis.fetch = oldFetch; }
});

test("rejects non-anonymized reports and caps report size before forwarding", async () => {
  let forwarded = false;
  const env = {
    REPORTS: { idFromName: () => "id", get: () => ({ fetch: async () => { forwarded = true; return Response.json({}); } }) },
    GITHUB_TOKEN: "test", GITHUB_REPOSITORY: "test/repo", RATE_LIMIT_SALT: "test-salt",
  };
  const invalid = await receiver.fetch(new Request("https://worker/v1/reports", {
    method: "POST", body: JSON.stringify(validReport({ automaticallyAnonymized: false })),
  }), env);
  assert.equal(invalid.status, 400);
  const large = await receiver.fetch(new Request("https://worker/v1/reports", {
    method: "POST", body: JSON.stringify(validReport({ long: "x".repeat(33000) })),
  }), env);
  assert.equal(large.status, 413);
  const noConsent = await receiver.fetch(new Request("https://worker/v1/reports", {
    method: "POST", body: JSON.stringify(validReport({ explicitUploadConsent: false })),
  }), env);
  assert.equal(noConsent.status, 400);
  assert.equal(forwarded, false);
});

test("rate limits a hashed source and sanitizes personal strings before GitHub", async () => {
  const state = { storage: new MemoryStorage() };
  const coordinator = new ReportCoordinator(state, { GITHUB_TOKEN: "test-only" });
  const env = {
    REPORTS: { idFromName: () => "coordinator", get: () => ({ fetch: (url, init) => coordinator.fetch(new Request(url, init)) }) },
    GITHUB_TOKEN: "test-only", GITHUB_REPOSITORY: "test/repo", RATE_LIMIT_SALT: "test-salt",
  };
  let issueBody = "";
  const oldFetch = globalThis.fetch;
  globalThis.fetch = async (_url, init) => {
    issueBody = JSON.parse(init.body).body;
    return Response.json({ number: 50, html_url: "https://github.com/test/repo/issues/50" }, { status: 201 });
  };
  try {
    const makeRequest = (report) => new Request("https://worker/v1/reports", {
      method: "POST", headers: { "CF-Connecting-IP": "203.0.113.8" }, body: JSON.stringify(report),
    });
    const first = await receiver.fetch(makeRequest(validReport({
      recentEvents: ["C:\\Users\\Alice\\crash.log Alice@example.com Authorization: Bearer PRIVATE remoteaddress=203.0.113.8 token=SECRET"],
      secretField: "should never be forwarded",
    })), env);
    assert.equal(first.status, 201);
    assert(!issueBody.includes("Alice@example.com"));
    assert(!issueBody.includes("C:\\Users\\Alice"));
    assert(!issueBody.includes("PRIVATE"));
    assert(!issueBody.includes("203.0.113.8"));
    assert(!issueBody.includes("token=SECRET"));
    assert(!issueBody.includes("should never be forwarded"));
    for (let i = 1; i < 5; i++) {
      const report = validReport({ reason: `failure-${i}` });
      const response = await receiver.fetch(makeRequest(report), env);
      assert.notEqual(response.status, 429);
    }
    const limited = await receiver.fetch(makeRequest(validReport({ reason: "failure-6" })), env);
    assert.equal(limited.status, 429);
    assert(Number(limited.headers.get("retry-after")) > 0);
    const rateKeys = [...state.storage.values.keys()].filter((key) => key.startsWith("rate:"));
    assert.equal(rateKeys.length, 1);
    assert(!rateKeys[0].includes("203.0.113.8"));
  } finally { globalThis.fetch = oldFetch; }
});
