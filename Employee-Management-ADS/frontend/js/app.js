// Main Application Shell, Navigation, Dashboard, and Toast Helpers
function toast(msg, type = "") {
  const box = document.getElementById("toastBox");
  const el = document.createElement("div");
  el.className = `toast ${type}`;
  el.textContent = msg;
  box.appendChild(el);
  setTimeout(() => el.remove(), 3400);
}

const PAGE_TITLES = {
  dashboard: ["Home Dashboard", "Overview of synchronized balanced-tree employee indexes"],
  employees: ["Employee Management", "CRUD, 3-way search comparison, range queries & reports"],
  avl: ["AVL Tree Visualizer", "Height-balanced tree with LL, RR, LR & RL rotations"],
  redblack: ["Red-Black Tree Visualizer", "Color-balanced tree with recoloring & fixup replay"],
  comparison: ["Tree Comparison", "Actual measured metrics: AVL vs Red-Black vs BST"],
  hashtable: ["Hash Table Index", "Separate chaining O(1) lookup vs O(log N) trees"],
  batch: ["Batch Operations", "Custom FIFO Queue processing employee updates"],
  algorithms: ["Algorithm Explanation", "Complexity, rotations & data structure theory"],
  benchmark: ["Performance Benchmarking", "Real C++ std::chrono measurements across workloads"],
  validation: ["Testing & Validation", "Automated invariant verification & 14-case test suite"],
  about: ["About the Project", "Architecture, syllabus mapping & viva preparation"],
};

const App = {
  activePage: "dashboard",

  navigate(pageId) {
    this.activePage = pageId;
    document.querySelectorAll(".page").forEach((p) => p.classList.remove("active"));
    document.getElementById(`page-${pageId}`)?.classList.add("active");
    document.querySelectorAll(".nav-item").forEach((b) => b.classList.toggle("active", b.dataset.page === pageId));
    const [t, s] = PAGE_TITLES[pageId] || ["Employee Management", ""];
    document.getElementById("pageTitle").textContent = t;
    document.getElementById("pageSubtitle").textContent = s;
    document.getElementById("sidebar").classList.remove("open");
    this.loadActivePage();
  },

  async loadActivePage() {
    try {
      if (this.activePage === "dashboard") await this.refreshDashboardOnly();
      else if (this.activePage === "employees") await EmployeePage.load();
      else if (this.activePage === "avl") await AvlPage.load();
      else if (this.activePage === "redblack") await RbtPage.load();
      else if (this.activePage === "comparison") await ComparisonPage.load();
      else if (this.activePage === "hashtable") await HashPage.load();
      else if (this.activePage === "batch") await BatchPage.load();
      else if (this.activePage === "validation") await ValidationPage.load();
    } catch (err) {
      this.setOffline(err.message);
    }
  },

  setOffline(msg) {
    toast("Backend connection failed: " + msg, "error");
  },

  async refreshDashboardOnly() {
    const m = await AdsAPI.metrics();

    document.getElementById("kpiTotal").textContent = m.totalEmployees;
    document.getElementById("kpiAvlH").textContent = `${m.avl.height} / ${m.redblack.height}`;
    document.getElementById("kpiCollisions").textContent = m.hash.collisions;
    document.getElementById("kpiLoad").textContent = `Load α = ${Number(m.hash.loadFactor).toFixed(2)}`;
    document.getElementById("kpiAvgSalary").textContent = "$" + Math.round(m.averageSalary).toLocaleString();
    document.getElementById("dashQueueSize").textContent = m.queueSize;
    document.getElementById("dashHistorySize").textContent = m.historySize;
    document.getElementById("dashAvlRot").textContent = m.avl.rotations;
    document.getElementById("dashRbtRot").textContent = `${m.redblack.rotations} rot / ${m.redblack.recolorings} rec`;
    document.getElementById("dashBstH").textContent = m.bst.height;
    document.getElementById("dashValidStatus").innerHTML =
      m.avl.valid && m.redblack.valid
        ? `<span class="pill pill-green">All Invariants Passing</span>`
        : `<span class="pill pill-red">Violation Detected</span>`;

    drawBarChart(
      document.getElementById("dashOverviewChart"),
      "Live Index Heights & Balancing Operations",
      ["Height", "Rotations", "Recolorings"],
      [
        { label: "AVL Tree", color: "#0d9488", values: [m.avl.height, m.avl.rotations, 0] },
        { label: "Red-Black Tree", color: "#0f2942", values: [m.redblack.height, m.redblack.rotations, m.redblack.recolorings] },
      ]
    );
  },

  async refreshAll() {
    await this.refreshDashboardOnly();
    await this.loadActivePage();
  },

  async resetSampleDataset() {
    if (!TreeViz.canStartOperation()) return;
    try {
      await AdsAPI.reset();
      toast("Reset to 12 deterministic sample employee records.", "success");
      await this.refreshAll();
    } catch (err) {
      toast(err.message, "error");
    }
  },
};

document.addEventListener("DOMContentLoaded", () => {
  document.querySelectorAll(".nav-item").forEach((btn) => {
    btn.addEventListener("click", () => App.navigate(btn.dataset.page));
  });
  document.getElementById("menuBtn").addEventListener("click", () => {
    document.getElementById("sidebar").classList.toggle("open");
  });
  document.getElementById("empForm").addEventListener("submit", (e) => EmployeePage.submitForm(e));
  App.refreshDashboardOnly().catch((err) => App.setOffline(err.message));
});
