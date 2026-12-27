// Tree Comparison, Hash Table Explorer, and Batch Queue pages
const ComparisonPage = {
  async load() {
    const [m, v, bst] = await Promise.all([AdsAPI.metrics(), AdsAPI.validate(), AdsAPI.bst()]);
    const body = document.getElementById("compareTableBody");
    if (body) {
      body.innerHTML = `
        <tr><td><strong>Tree Height</strong></td><td class="mono">${m.avl.height}</td><td class="mono">${m.redblack.height}</td><td class="mono">${m.bst.height}</td></tr>
        <tr><td><strong>Total Nodes</strong></td><td class="mono">${m.avl.size}</td><td class="mono">${m.redblack.size}</td><td class="mono">${m.bst.size}</td></tr>
        <tr><td><strong>Rotations</strong></td><td class="mono">${m.avl.rotations}</td><td class="mono">${m.redblack.rotations}</td><td class="mono">0 (none)</td></tr>
        <tr><td><strong>Recolorings</strong></td><td class="mono">0 (height-balanced)</td><td class="mono">${m.redblack.recolorings}</td><td class="mono">0</td></tr>
        <tr><td><strong>Total Comparisons</strong></td><td class="mono">${m.avl.comparisons}</td><td class="mono">${m.redblack.comparisons}</td><td class="mono">—</td></tr>
        <tr><td><strong>Last Insert Time (µs)</strong></td><td class="mono">${Number(m.avl.lastInsertMicros).toFixed(2)}</td><td class="mono">${Number(m.redblack.lastInsertMicros).toFixed(2)}</td><td class="mono">—</td></tr>
        <tr><td><strong>Last Search Time (µs)</strong></td><td class="mono">${Number(m.avl.lastSearchMicros).toFixed(2)}</td><td class="mono">${Number(m.redblack.lastSearchMicros).toFixed(2)}</td><td class="mono">—</td></tr>
        <tr><td><strong>Last Delete Time (µs)</strong></td><td class="mono">${Number(m.avl.lastDeleteMicros).toFixed(2)}</td><td class="mono">${Number(m.redblack.lastDeleteMicros).toFixed(2)}</td><td class="mono">—</td></tr>
        <tr><td><strong>Balance Validation</strong></td>
          <td><span class="pill ${v.avl.valid ? "pill-green" : "pill-red"}">${v.avl.valid ? "Pass" : "Fail"}</span></td>
          <td><span class="pill ${v.redblack.valid ? "pill-green" : "pill-red"}">${v.redblack.valid ? "Pass" : "Fail"}</span></td>
          <td><span class="pill pill-orange">Baseline (unbalanced)</span></td></tr>`;
    }
    const trav = document.getElementById("bstTraversalsBox");
    if (trav) {
      trav.innerHTML = `
        <div><strong>Inorder (sorted):</strong> <span class="mono">${(bst.inorder || []).join(", ") || "empty"}</span></div>
        <div><strong>Preorder:</strong> <span class="mono">${(bst.preorder || []).join(", ") || "empty"}</span></div>
        <div><strong>Postorder:</strong> <span class="mono">${(bst.postorder || []).join(", ") || "empty"}</span></div>`;
    }
    drawBarChart(
      document.getElementById("compareChart"),
      "Current Structure Comparison (Live C++ State)",
      ["Height", "Rotations", "Black Height / Recolor"],
      [
        { label: "AVL Tree", color: "#0d9488", values: [m.avl.height, m.avl.rotations, 0] },
        { label: "Red-Black Tree", color: "#0f2942", values: [m.redblack.height, m.redblack.rotations, m.redblack.blackHeight] },
        { label: "Unbalanced BST", color: "#94a3b8", values: [m.bst.height, 0, 0] },
      ]
    );
  },
};

const HashPage = {
  async load(highlightId = null) {
    const h = await AdsAPI.hash();
    document.getElementById("hashCap").textContent = h.capacity;
    document.getElementById("hashSize").textContent = h.size;
    document.getElementById("hashCollisions").textContent = h.collisions;
    document.getElementById("hashLoad").textContent = Number(h.loadFactor).toFixed(2);
    document.getElementById("hashFormula").textContent = h.hashFormula;
    const box = document.getElementById("hashBucketsBox");
    if (!box) return;
    box.innerHTML = h.buckets.map((b) => `
      <div class="bucket-row">
        <div class="bucket-idx">[${b.index}]</div>
        ${b.chain.length === 0
          ? `<span class="bucket-empty">NULL</span>`
          : b.chain.map((e) => `<span class="bucket-node ${highlightId === e.id ? "highlight" : ""}">#${e.id} ${escapeHtml(e.name)}</span>`).join(`<span style="color:#0d9488;font-weight:700;">→</span>`)
        }
      </div>
    `).join("");
  },

  async lookup() {
    const id = Number(document.getElementById("hashSearchInput").value);
    const out = document.getElementById("hashLookupResult");
    if (!id) { toast("Enter an Employee ID", "error"); return; }
    try {
      const data = await AdsAPI.search(id);
      await this.load(data.found ? id : null);
      out.innerHTML = `
        <div class="banner ${data.found ? "success" : "warning"}">
          <strong>Hash Table:</strong> ${escapeHtml(data.hashMetrics.message)} (${data.hashMetrics.elapsedMicros.toFixed(2)} µs)<br/>
          <strong>Comparison:</strong> Hash probes = <b>${data.hashMetrics.comparisons}</b> | AVL comparisons = <b>${data.avlMetrics.comparisons}</b> | Red-Black comparisons = <b>${data.rbtMetrics.comparisons}</b>
        </div>`;
    } catch (err) {
      out.innerHTML = `<div class="banner error">${escapeHtml(err.message)}</div>`;
    }
  },
};

const BatchPage = {
  async load() {
    const q = await AdsAPI.batchGet();
    this.renderQueue(q);
  },

  renderQueue(q) {
    document.getElementById("queueSize").textContent = q.size;
    document.getElementById("queueFront").textContent = q.front ? `#${q.front.opId} ${q.front.type} (${q.front.targetId})` : "Empty";
    document.getElementById("queueRear").textContent = q.rear ? `#${q.rear.opId} ${q.rear.type} (${q.rear.targetId})` : "Empty";
    const strip = document.getElementById("queueStrip");
    if (!q.items || !q.items.length) {
      strip.innerHTML = `<span style="color:#64748b;font-size:12.5px;">Queue is empty. Enqueue operations to process in FIFO order.</span>`;
      return;
    }
    strip.innerHTML = q.items.map((op, i) => `
      <div class="q-box">
        <div><span class="pill ${op.type === "DELETE" ? "pill-red" : op.type === "UPDATE" ? "pill-orange" : "pill-green"}">${op.type}</span> <strong class="mono">#${op.opId}</strong></div>
        <div style="margin-top:4px;font-weight:600;">Target ID: ${op.targetId}</div>
        <div style="font-size:11px;color:#64748b;">${i === 0 ? "FRONT" : i === q.items.length - 1 ? "REAR" : `Pos ${i + 1}`}</div>
      </div>
    `).join(`<span style="color:#0d9488;font-weight:800;">→</span>`);
  },

  async enqueue() {
    const type = document.getElementById("batchType").value;
    const id = Number(document.getElementById("batchId").value);
    const name = document.getElementById("batchName").value.trim() || `Batch Emp ${id}`;
    const dept = document.getElementById("batchDept").value.trim() || "Engineering";
    const salary = Number(document.getElementById("batchSalary").value) || 95000;
    try {
      const res = await AdsAPI.batchEnqueue({
        type,
        targetId: id,
        employee: { id, name, department: dept, designation: "Associate", salary, age: 29, experience: 4 },
      });
      this.renderQueue(res.queue);
      toast(`Enqueued ${type} for ID #${id}`, "success");
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async loadDemoBatch() {
    try {
      await AdsAPI.batchEnqueue({ type: "INSERT", targetId: 201, employee: { id: 201, name: "Karan Gill", department: "Engineering", designation: "SRE", salary: 122000, age: 31, experience: 6 } });
      await AdsAPI.batchEnqueue({ type: "INSERT", targetId: 205, employee: { id: 205, name: "Maya Sen", department: "Product", designation: "PM", salary: 116000, age: 30, experience: 5 } });
      await AdsAPI.batchEnqueue({ type: "UPDATE", targetId: 201, employee: { id: 201, name: "Karan Gill", department: "Engineering", designation: "Lead SRE", salary: 138000, age: 31, experience: 6 } });
      await AdsAPI.batchEnqueue({ type: "DELETE", targetId: 205 });
      await this.load();
      toast("Loaded 4-step FIFO batch demo!", "success");
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async process() {
    if (!TreeViz.canStartOperation()) return;
    try {
      const res = await AdsAPI.batchProcess();
      this.renderQueue(res.queue);
      const out = document.getElementById("batchResultsBox");
      out.innerHTML = `
        <div class="banner success">Processed <strong>${res.processed}</strong> operation(s) in FIFO arrival order: <strong>${res.succeeded}</strong> succeeded, <strong>${res.failed}</strong> failed.</div>
        <div class="table-wrap"><table><thead><tr><th>Op #</th><th>Type</th><th>Target ID</th><th>Status</th><th>Detail</th></tr></thead><tbody>
          ${res.results.map((r) => `<tr><td class="mono">#${r.opId}</td><td>${r.type}</td><td class="mono">${r.targetId}</td><td><span class="pill ${r.success ? "pill-green" : "pill-red"}">${r.success ? "OK" : "Failed"}</span></td><td>${escapeHtml(r.message)}</td></tr>`).join("")}
        </tbody></table></div>`;
      await App.refreshDashboardOnly();
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async clear() {
    const res = await AdsAPI.batchClear();
    this.renderQueue(res.queue);
    document.getElementById("batchResultsBox").innerHTML = "";
  },
};
