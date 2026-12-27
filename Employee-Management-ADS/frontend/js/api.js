// REST API client communicating directly with the C++17 backend.
const ADS_API_BASE = (() => {
  const { hostname, port, protocol } = window.location;
  const localHost = hostname === "localhost" || hostname === "127.0.0.1";
  if (protocol === "file:") return "http://localhost:8080";
  if (localHost) return port === "8080" ? "" : `http://${hostname}:8080`;
  if (hostname === "employee-and-record-management.onrender.com") return "";
  return "https://employee-and-record-management.onrender.com";
})();

async function adsFetch(path, options = {}) {
  const cfg = {
    method: options.method || "GET",
    headers: { "Content-Type": "application/json", ...(options.headers || {}) },
  };
  if (options.body !== undefined) cfg.body = JSON.stringify(options.body);
  const res = await fetch(`${ADS_API_BASE}${path}`, cfg);
  const json = await res.json();
  if (!res.ok || json.ok === false) {
    throw new Error(json.error || `HTTP ${res.status}`);
  }
  return json.data;
}

const AdsAPI = {
  health: () => adsFetch("/api/health"),
  employees: (order = "asc", dept = "") =>
    adsFetch(`/api/employees?order=${encodeURIComponent(order)}&department=${encodeURIComponent(dept)}`),
  search: (id) => adsFetch(`/api/employees/${encodeURIComponent(id)}`),
  addEmployee: (emp) => adsFetch("/api/employees", { method: "POST", body: emp }),
  updateEmployee: (id, emp) => adsFetch(`/api/employees/${encodeURIComponent(id)}`, { method: "PUT", body: emp }),
  deleteEmployee: (id) => adsFetch(`/api/employees/${encodeURIComponent(id)}`, { method: "DELETE" }),
  avl: () => adsFetch("/api/avl"),
  avlPreset: (preset) => adsFetch("/api/avl/preset", { method: "POST", body: { preset } }),
  redblack: () => adsFetch("/api/redblack"),
  rbtPreset: (preset) => adsFetch("/api/redblack/preset", { method: "POST", body: { preset } }),
  bst: () => adsFetch("/api/bst"),
  hash: () => adsFetch("/api/hash"),
  history: () => adsFetch("/api/history"),
  departments: () => adsFetch("/api/departments"),
  range: (min, max) => adsFetch(`/api/range?min=${encodeURIComponent(min)}&max=${encodeURIComponent(max)}`),
  batchGet: () => adsFetch("/api/batch"),
  batchEnqueue: (payload) => adsFetch("/api/batch", { method: "POST", body: { action: "enqueue", ...payload } }),
  batchProcess: () => adsFetch("/api/batch", { method: "POST", body: { action: "process" } }),
  batchClear: () => adsFetch("/api/batch", { method: "POST", body: { action: "clear" } }),
  metrics: () => adsFetch("/api/metrics"),
  benchmark: (count, pattern) => adsFetch("/api/benchmark", { method: "POST", body: { count, pattern } }),
  reset: () => adsFetch("/api/reset", { method: "POST" }),
  validate: () => adsFetch("/api/validate"),
  tests: () => adsFetch("/api/tests"),
};
