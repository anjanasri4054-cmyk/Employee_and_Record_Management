// Employee Management page: CRUD, 3-way search comparison, range query, ordered/department reports, and history linked list.
const EmployeePage = {
  editingOldId: null,
  lastTreeTrace: null,

  async load() {
    const order = document.getElementById("empOrderSelect")?.value || "asc";
    const dept = document.getElementById("empDeptFilter")?.value || "";
    const [list, depts, hist] = await Promise.all([
      AdsAPI.employees(order, dept),
      AdsAPI.departments(),
      AdsAPI.history(),
    ]);

    this.renderTable(list);
    this.renderDepartmentFilter(depts, dept);
    this.renderDepartmentReport(depts);
    this.renderHistory(hist);
  },

  renderTable(list) {
    const tbody = document.getElementById("empTableBody");
    if (!tbody) return;
    if (!list.length) {
      tbody.innerHTML = `<tr><td colspan="8" style="text-align:center;color:#64748b;padding:24px;">No employees match the current filter.</td></tr>`;
      return;
    }
    tbody.innerHTML = list.map((e) => `
      <tr>
        <td class="mono"><strong>#${e.id}</strong></td>
        <td><strong>${escapeHtml(e.name)}</strong></td>
        <td><span class="pill pill-navy">${escapeHtml(e.department)}</span></td>
        <td>${escapeHtml(e.designation)}</td>
        <td class="mono">$${Number(e.salary).toLocaleString()}</td>
        <td>${e.age}</td>
        <td>${e.experience} yrs</td>
        <td style="white-space:nowrap;">
          <button class="btn btn-sm" onclick="EmployeePage.startEdit(${e.id})">Edit</button>
          <button class="btn btn-sm btn-danger" onclick="EmployeePage.remove(${e.id})">Delete</button>
        </td>
      </tr>
    `).join("");
  },

  rememberTreeTrace(result, operation) {
    const makeTrace = (tree, events, before, name) => ({
      tree: tree || before,
      events: events || [],
      before: before || tree,
      operation: name,
      summary: `${operation} — review the C++ algorithm events one step at a time.`,
    });
    this.lastTreeTrace = {
      avl: makeTrace(result.avl, result.avlMetrics?.events, result.avlBefore, `AVL ${operation}`),
      rbt: makeTrace(result.redblack, result.rbtMetrics?.events, result.rbtBefore, `Red-Black ${operation}`),
    };
  },

  replayLastTreeTrace(kind) {
    if (!this.lastTreeTrace || !this.lastTreeTrace[kind]) return;
    const page = kind === "avl" ? AvlPage : RbtPage;
    page.pendingTrace = this.lastTreeTrace[kind];
    App.navigate(kind === "avl" ? "avl" : "redblack");
  },

  replayButtons() {
    return `<div class="feedback-actions">
      <button class="btn btn-sm" onclick="EmployeePage.replayLastTreeTrace('avl')">Replay AVL Steps</button>
      <button class="btn btn-sm" onclick="EmployeePage.replayLastTreeTrace('rbt')">Replay Red-Black Steps</button>
    </div>`;
  },

  renderDepartmentFilter(depts, selected) {
    const sel = document.getElementById("empDeptFilter");
    if (!sel) return;
    const opts = [`<option value="">All Departments</option>`]
      .concat(depts.map((d) => `<option value="${escapeHtml(d.department)}" ${selected === d.department ? "selected" : ""}>${escapeHtml(d.department)} (${d.count})</option>`));
    sel.innerHTML = opts.join("");
  },

  renderDepartmentReport(depts) {
    const box = document.getElementById("deptReportBody");
    if (!box) return;
    box.innerHTML = depts.map((d) => `
      <tr>
        <td><strong>${escapeHtml(d.department)}</strong></td>
        <td>${d.count}</td>
        <td class="mono">$${Math.round(d.averageSalary).toLocaleString()}</td>
        <td class="mono">$${Math.round(d.totalSalary).toLocaleString()}</td>
        <td>${Number(d.averageExperience).toFixed(1)} yrs</td>
      </tr>
    `).join("");
  },

  renderHistory(hist) {
    const box = document.getElementById("historyListBox");
    if (!box) return;
    const recs = hist.records || [];
    if (!recs.length) {
      box.innerHTML = `<div style="color:#64748b;font-size:12.5px;">No history recorded yet.</div>`;
      return;
    }
    box.innerHTML = recs.slice(0, 20).map((r) => `
      <div class="event-item">
        <span class="pill ${r.operation === "DELETE" ? "pill-red" : r.operation === "UPDATE" ? "pill-orange" : r.operation === "INSERT" ? "pill-green" : "pill-teal"}">${escapeHtml(r.operation)}</span>
        <div style="flex:1;">
          <div><strong>${escapeHtml(r.summary)}</strong></div>
          <div style="font-size:11.5px;color:#64748b;">${escapeHtml(r.timestamp)}</div>
        </div>
      </div>
    `).join("");
  },

  readForm() {
    return {
      id: Number(document.getElementById("fEmpId").value),
      name: document.getElementById("fEmpName").value.trim(),
      department: document.getElementById("fEmpDept").value.trim(),
      designation: document.getElementById("fEmpDesig").value.trim(),
      salary: Number(document.getElementById("fEmpSalary").value),
      age: Number(document.getElementById("fEmpAge").value),
      experience: Number(document.getElementById("fEmpExp").value),
    };
  },

  clearForm() {
    this.editingOldId = null;
    ["fEmpId", "fEmpName", "fEmpDept", "fEmpDesig", "fEmpSalary", "fEmpAge", "fEmpExp"].forEach((id) => {
      const el = document.getElementById(id);
      if (el) el.value = "";
    });
    const btn = document.getElementById("empSubmitBtn");
    if (btn) btn.textContent = "Add Employee";
    const mode = document.getElementById("empFormMode");
    if (mode) mode.textContent = "Add New Employee";
  },

  async startEdit(id) {
    try {
      const data = await AdsAPI.search(id);
      if (!data.found || !data.employee) { toast("Employee not found", "error"); return; }
      const e = data.employee;
      this.editingOldId = e.id;
      document.getElementById("fEmpId").value = e.id;
      document.getElementById("fEmpName").value = e.name;
      document.getElementById("fEmpDept").value = e.department;
      document.getElementById("fEmpDesig").value = e.designation;
      document.getElementById("fEmpSalary").value = e.salary;
      document.getElementById("fEmpAge").value = e.age;
      document.getElementById("fEmpExp").value = e.experience;
      document.getElementById("empSubmitBtn").textContent = "Update Employee";
      document.getElementById("empFormMode").textContent = `Editing Employee #${e.id}`;
      document.getElementById("fEmpId").focus();
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async submitForm(event) {
    event.preventDefault();
    if (!TreeViz.canStartOperation()) return;
    const emp = this.readForm();
    const box = document.getElementById("empFeedback");
    try {
      let resp;
      if (this.editingOldId !== null) {
        resp = await AdsAPI.updateEmployee(this.editingOldId, emp);
        box.className = "banner success";
        box.innerHTML = `Updated Employee #${emp.id} consistently across AVL Tree, Red-Black Tree, BST, and Hash Table.`;
        toast("Employee updated!", "success");
      } else {
        resp = await AdsAPI.addEmployee(emp);
        box.className = "banner success";
        box.innerHTML = `Added #${emp.id} — AVL rotations: ${resp.avlMetrics.rotations}, RBT rotations: ${resp.rbtMetrics.rotations}, RBT recolorings: ${resp.rbtMetrics.recolorings}.`;
        toast("Employee added across all indexes!", "success");
      }
      this.rememberTreeTrace(resp, this.editingOldId !== null ? "update" : "insertion");
      box.insertAdjacentHTML("beforeend", this.replayButtons());
      box.style.display = "block";
      this.clearForm();
      await App.refreshAll();
    } catch (err) {
      box.className = "banner error";
      box.textContent = err.message;
      box.style.display = "block";
      toast(err.message, "error");
    }
  },

  async remove(id) {
    if (!confirm(`Delete Employee #${id} from AVL Tree, Red-Black Tree, BST, and Hash Table?`)) return;
    if (!TreeViz.canStartOperation()) return;
    const box = document.getElementById("empFeedback");
    try {
      const resp = await AdsAPI.deleteEmployee(id);
      box.className = "banner success";
      box.innerHTML = `Deleted #${id} — AVL rotations: ${resp.avlMetrics.rotations}, RBT rotations: ${resp.rbtMetrics.rotations}, RBT recolorings: ${resp.rbtMetrics.recolorings}.`;
      this.rememberTreeTrace(resp, "deletion");
      box.insertAdjacentHTML("beforeend", this.replayButtons());
      box.style.display = "block";
      toast(`Deleted #${id}`, "success");
      await App.refreshAll();
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async searchById() {
    const id = Number(document.getElementById("empSearchId").value);
    const out = document.getElementById("searchResultBox");
    if (!id) { out.innerHTML = `<div class="banner warning">Enter a valid Employee ID to search.</div>`; return; }
    try {
      const data = await AdsAPI.search(id);
      this.rememberTreeTrace({
        avlBefore: data.avlBefore,
        rbtBefore: data.rbtBefore,
        avlMetrics: data.avlMetrics,
        rbtMetrics: data.rbtMetrics,
      }, "search");
      const empHtml = data.found
        ? `<div class="banner success"><strong>Found:</strong> #${data.employee.id} ${escapeHtml(data.employee.name)} — ${escapeHtml(data.employee.department)}, ${escapeHtml(data.employee.designation)}, $${Number(data.employee.salary).toLocaleString()}</div>`
        : `<div class="banner error">Employee #${id} was not found in AVL Tree, Red-Black Tree, or Hash Table.</div>`;
      out.innerHTML = `
        ${empHtml}
        <div class="table-wrap">
          <table>
            <thead><tr><th>Structure</th><th>Comparisons</th><th>Nodes Visited</th><th>Time (µs)</th><th>Path</th></tr></thead>
            <tbody>
              <tr><td><strong>AVL Tree</strong></td><td>${data.avlMetrics.comparisons}</td><td>${data.avlMetrics.nodesVisited}</td><td class="mono">${data.avlMetrics.elapsedMicros.toFixed(2)}</td><td class="mono">${data.avlMetrics.searchPath.join(" → ")}</td></tr>
              <tr><td><strong>Red-Black Tree</strong></td><td>${data.rbtMetrics.comparisons}</td><td>${data.rbtMetrics.nodesVisited}</td><td class="mono">${data.rbtMetrics.elapsedMicros.toFixed(2)}</td><td class="mono">${data.rbtMetrics.searchPath.join(" → ")}</td></tr>
              <tr><td><strong>Hash Table</strong></td><td>${data.hashMetrics.comparisons}</td><td>${data.hashMetrics.nodesVisited}</td><td class="mono">${data.hashMetrics.elapsedMicros.toFixed(2)}</td><td class="mono">${data.hashMetrics.searchPath.join(" → ") || "empty bucket"}</td></tr>
            </tbody>
          </table>
        </div>${this.replayButtons()}`;
    } catch (err) {
      out.innerHTML = `<div class="banner error">${escapeHtml(err.message)}</div>`;
    }
  },

  async runRangeQuery() {
    const min = document.getElementById("rangeMinId").value;
    const max = document.getElementById("rangeMaxId").value;
    const out = document.getElementById("rangeResultBox");
    try {
      const data = await AdsAPI.range(min, max);
      if (!data.employees.length) {
        out.innerHTML = `<div class="banner warning">No employees found in range [${min}, ${max}]. (AVL checked ${data.avlComparisons} nodes)</div>`;
        return;
      }
      out.innerHTML = `
        <div class="banner success">Found <strong>${data.count}</strong> employee(s) in [${data.minId}, ${data.maxId}] via inorder range traversal — AVL comparisons: <strong>${data.avlComparisons}</strong> (${data.avlMicros.toFixed(2)} µs), RBT comparisons: <strong>${data.rbtComparisons}</strong> (${data.rbtMicros.toFixed(2)} µs).</div>
        <div class="table-wrap"><table><thead><tr><th>ID</th><th>Name</th><th>Department</th><th>Salary</th></tr></thead><tbody>
          ${data.employees.map((e) => `<tr><td class="mono">#${e.id}</td><td>${escapeHtml(e.name)}</td><td>${escapeHtml(e.department)}</td><td class="mono">$${Number(e.salary).toLocaleString()}</td></tr>`).join("")}
        </tbody></table></div>`;
    } catch (err) {
      out.innerHTML = `<div class="banner error">${escapeHtml(err.message)}</div>`;
    }
  },
};
