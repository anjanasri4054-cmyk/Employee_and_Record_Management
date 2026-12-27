// Performance Benchmarking (real C++ std::chrono measurements) + Validation & Automated Test Suite
const BenchmarkPage = {
  async run() {
    const count = Number(document.getElementById("benchSize").value);
    const pattern = document.getElementById("benchPattern").value;
    const btn = document.getElementById("benchRunBtn");
    const out = document.getElementById("benchSummary");
    btn.disabled = true;
    btn.textContent = "Running C++ Benchmark…";
    try {
      const r = await AdsAPI.benchmark(count, pattern);
      out.innerHTML = `<div class="banner success">Measured <strong>${r.count.toLocaleString()}</strong> records (${escapeHtml(r.pattern)}) — unique inserted: <strong>${r.uniqueInserted.toLocaleString()}</strong>, search sample: ${r.searchQueries}, delete sample: ${r.deleteQueries}. Timings measured using C++ <code>std::chrono::steady_clock</code>.</div>`;
      document.getElementById("benchTableBody").innerHTML = `
        <tr><td><strong>AVL Tree</strong></td><td class="mono">${r.avl.insertMs.toFixed(3)} ms</td><td class="mono">${r.avl.searchMs.toFixed(3)} ms</td><td class="mono">${r.avl.deleteMs.toFixed(3)} ms</td><td class="mono">${r.avl.height}</td><td class="mono">${r.avl.rotations.toLocaleString()}</td><td class="mono">${r.avl.comparisons.toLocaleString()}</td><td><span class="pill ${r.avl.valid ? "pill-green" : "pill-red"}">${r.avl.valid ? "Pass" : "Fail"}</span></td></tr>
        <tr><td><strong>Red-Black Tree</strong></td><td class="mono">${r.redblack.insertMs.toFixed(3)} ms</td><td class="mono">${r.redblack.searchMs.toFixed(3)} ms</td><td class="mono">${r.redblack.deleteMs.toFixed(3)} ms</td><td class="mono">${r.redblack.height}</td><td class="mono">${r.redblack.rotations.toLocaleString()} <span style="font-size:11px;color:#64748b;">(${r.redblack.recolorings} rec.)</span></td><td class="mono">${r.redblack.comparisons.toLocaleString()}</td><td><span class="pill ${r.redblack.valid ? "pill-green" : "pill-red"}">${r.redblack.valid ? "Pass" : "Fail"}</span></td></tr>
        <tr><td><strong>Hash Table</strong></td><td class="mono">${r.hash.insertMs.toFixed(3)} ms</td><td class="mono">${r.hash.searchMs.toFixed(3)} ms</td><td class="mono">${r.hash.deleteMs.toFixed(3)} ms</td><td class="mono">—</td><td class="mono">${r.hash.collisions.toLocaleString()} coll.</td><td class="mono">${r.hash.comparisons.toLocaleString()}</td><td><span class="pill pill-teal">α=${r.hash.loadFactor.toFixed(2)}</span></td></tr>
        <tr><td><strong>Unbalanced BST</strong></td><td class="mono">${r.bst.ran ? r.bst.insertMs.toFixed(3) + " ms" : "Skipped (skewed)"}</td><td class="mono">—</td><td class="mono">—</td><td class="mono">${r.bst.ran ? r.bst.height : "O(N) risk"}</td><td class="mono">0</td><td class="mono">—</td><td><span class="pill pill-orange">Baseline</span></td></tr>`;

      drawBarChart(
        document.getElementById("benchTimeChart"),
        "Operation Latency (ms — lower is faster)",
        ["Insert", "Search", "Delete"],
        [
          { label: "AVL Tree", color: "#0d9488", values: [r.avl.insertMs, r.avl.searchMs, r.avl.deleteMs] },
          { label: "Red-Black Tree", color: "#0f2942", values: [r.redblack.insertMs, r.redblack.searchMs, r.redblack.deleteMs] },
          { label: "Hash Table", color: "#d97706", values: [r.hash.insertMs, r.hash.searchMs, r.hash.deleteMs] },
        ]
      );
      drawBarChart(
        document.getElementById("benchRotChart"),
        "Balancing Cost & Height (Actual Counts)",
        ["Tree Height", "Rotations"],
        [
          { label: "AVL Tree", color: "#0d9488", values: [r.avl.height, r.avl.rotations] },
          { label: "Red-Black Tree", color: "#0f2942", values: [r.redblack.height, r.redblack.rotations] },
        ]
      );
    } catch (err) {
      out.innerHTML = `<div class="banner error">${escapeHtml(err.message)}</div>`;
    } finally {
      btn.disabled = false;
      btn.textContent = "Run Benchmark";
    }
  },
};

const ValidationPage = {
  async load() {
    const v = await AdsAPI.validate();
    const box = document.getElementById("liveValidationCards");
    if (!box) return;
    const card = (item) => `
      <div class="card" style="margin-bottom:0;">
        <div class="card-head" style="margin-bottom:8px;">
          <h4 class="card-title">${escapeHtml(item.structure)}</h4>
          <span class="pill ${item.valid ? "pill-green" : "pill-red"}">${item.valid ? "PASS" : "FAIL"}</span>
        </div>
        <div style="font-size:12.5px;color:#475569;margin-bottom:8px;">Nodes: <b>${item.nodeCount}</b> | Height: <b>${item.height}</b>${item.blackHeight !== undefined ? ` | Black Height: <b>${item.blackHeight}</b>` : ""}</div>
        <ul style="margin:0;padding-left:18px;font-size:12.5px;color:#334155;">
          ${(item.checks || []).map((c) => `<li>${escapeHtml(c)}</li>`).join("")}
          ${(item.errors || []).map((e) => `<li style="color:#dc2626;">${escapeHtml(e)}</li>`).join("")}
        </ul>
      </div>`;
    box.innerHTML = card(v.avl) + card(v.redblack) + card(v.bst);
    const con = document.getElementById("consistencyBanner");
    con.className = `banner ${v.allValid ? "success" : "error"}`;
    con.textContent = v.allValid
      ? "Cross-Index Consistency Check PASSED: AVL Tree, Red-Black Tree, BST, and Hash Table contain identical employee keys and satisfy all structural invariants."
      : "Validation or consistency check FAILED! Inspect the errors above.";
  },

  async runSuite() {
    const btn = document.getElementById("runTestsBtn");
    btn.disabled = true;
    btn.textContent = "Running Tests…";
    try {
      const r = await AdsAPI.tests();
      document.getElementById("testSuiteBanner").innerHTML = `<div class="banner ${r.failed === 0 ? "success" : "error"}">Test Suite Complete: <strong>${r.passed} Passed</strong>, <strong>${r.failed} Failed</strong> (Total: ${r.total}).</div>`;
      document.getElementById("testSuiteBody").innerHTML = r.tests.map((t) => `
        <tr>
          <td><strong>${escapeHtml(t.name)}</strong></td>
          <td><span class="pill ${t.passed ? "pill-green" : "pill-red"}">${escapeHtml(t.status)}</span></td>
          <td>${escapeHtml(t.detail)}</td>
        </tr>
      `).join("");
    } catch (err) {
      toast(err.message, "error");
    } finally {
      btn.disabled = false;
      btn.textContent = "Run All 14 Automated Tests";
    }
  },
};
