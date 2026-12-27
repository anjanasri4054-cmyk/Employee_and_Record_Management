// Centralized REST API client talking directly to the C++17 backend server.
// Automatically adapts when served by C++ (:8080) or via Live Server / Python static server.
const API_BASE = (() => {
  if (window.location.protocol === "file:") return "http://localhost:8080";
  if (window.location.port && window.location.port !== "8080") {
    return `${window.location.protocol}//${window.location.hostname || "localhost"}:8080`;
  }
  return "";
})();

async function apiRequest(path, options = {}) {
  const config = {
    method: options.method || "GET",
    headers: { "Content-Type": "application/json", ...(options.headers || {}) },
  };
  if (options.body !== undefined) {
    config.body = typeof options.body === "string" ? options.body : JSON.stringify(options.body);
  }
  const resp = await fetch(`${API_BASE}${path}`, config);
  const text = await resp.text();
  let json;
  try {
    json = JSON.parse(text);
  } catch {
    throw new Error(`Invalid response from server (${resp.status})`);
  }
  if (!resp.ok || json.ok === false) {
    throw new Error(json.error || `Request failed with status ${resp.status}`);
  }
  return json.data !== undefined ? json.data : json;
}

const API = {
  base: API_BASE,
  health: () => apiRequest("/api/health"),
  stats: () => apiRequest("/api/stats"),
  activity: () => apiRequest("/api/activity"),
  listEmployees: (params = {}) => {
    const qs = new URLSearchParams(params).toString();
    return apiRequest(`/api/employees${qs ? "?" + qs : ""}`);
  },
  getEmployee: (id) => apiRequest(`/api/employees/${id}`),
  addEmployee: (emp) => apiRequest("/api/employees", { method: "POST", body: emp }),
  updateEmployee: (id, emp) => apiRequest(`/api/employees/${id}`, { method: "PUT", body: emp }),
  deleteEmployee: (id) => apiRequest(`/api/employees/${id}`, { method: "DELETE" }),
  importSample: () => apiRequest("/api/import/sample", { method: "POST" }),
  exportCsvUrl: () => `${API_BASE}/api/export/csv`,

  // Module 1
  hashGet: () => apiRequest("/api/ds/hash"),
  hashOp: (body) => apiRequest("/api/ds/hash", { method: "POST", body }),
  slidingWindow: (body) => apiRequest("/api/algo/array/sliding-window", { method: "POST", body }),
  twoPointer: (body) => apiRequest("/api/algo/array/two-pointer", { method: "POST", body }),
  kadane: (body) => apiRequest("/api/algo/array/kadane", { method: "POST", body }),

  // Module 2
  listGet: (type) => apiRequest(`/api/ds/list/${type}`),
  listOp: (type, body) => apiRequest(`/api/ds/list/${type}`, { method: "POST", body }),

  // Module 3
  listReverse: (body) => apiRequest("/api/algo/list/reverse", { method: "POST", body }),
  listCycle: (body) => apiRequest("/api/algo/list/cycle", { method: "POST", body }),
  listMerge: (body) => apiRequest("/api/algo/list/merge", { method: "POST", body }),
  listIntersection: (body) => apiRequest("/api/algo/list/intersection", { method: "POST", body }),
  listAddNumbers: (body) => apiRequest("/api/algo/list/add-numbers", { method: "POST", body }),
  listFlatten: (body) => apiRequest("/api/algo/list/flatten", { method: "POST", body }),

  // Module 4
  stackGet: (kind) => apiRequest(`/api/ds/stack/${kind}`),
  stackOp: (kind, body) => apiRequest(`/api/ds/stack/${kind}`, { method: "POST", body }),
  infixToPostfix: (expression) => apiRequest("/api/algo/stack/infix-to-postfix", { method: "POST", body: { expression } }),
  infixToPrefix: (expression) => apiRequest("/api/algo/stack/infix-to-prefix", { method: "POST", body: { expression } }),
  evalPostfix: (expression) => apiRequest("/api/algo/stack/eval-postfix", { method: "POST", body: { expression } }),
  checkBalanced: (expression) => apiRequest("/api/algo/stack/balanced", { method: "POST", body: { expression } }),

  // Module 5
  nge: (values) => apiRequest("/api/algo/monotonic/nge", { method: "POST", body: { values } }),
  nse: (values) => apiRequest("/api/algo/monotonic/nse", { method: "POST", body: { values } }),
  queueGet: (kind) => apiRequest(`/api/ds/queue/${kind}`),
  queueOp: (kind, body) => apiRequest(`/api/ds/queue/${kind}`, { method: "POST", body }),

  // Module 6
  btreeGet: () => apiRequest("/api/ds/btree"),
  btreeOp: (body) => apiRequest("/api/ds/btree", { method: "POST", body }),

  // Module 7
  bstGet: () => apiRequest("/api/ds/bst"),
  bstOp: (body) => apiRequest("/api/ds/bst", { method: "POST", body }),

  // Module 8
  avlGet: () => apiRequest("/api/ds/avl"),
  avlOp: (body) => apiRequest("/api/ds/avl", { method: "POST", body }),
  rbtGet: () => apiRequest("/api/ds/rbt"),
  rbtOp: (body) => apiRequest("/api/ds/rbt", { method: "POST", body }),

  // Module 9
  heapGet: (mode) => apiRequest(`/api/ds/heap/${mode}`),
  heapOp: (mode, body) => apiRequest(`/api/ds/heap/${mode}`, { method: "POST", body }),

  // Module 10
  pqGet: () => apiRequest("/api/ds/pq"),
  pqOp: (body) => apiRequest("/api/ds/pq", { method: "POST", body }),
  heapSort: (body) => apiRequest("/api/algo/heapsort", { method: "POST", body }),
};
