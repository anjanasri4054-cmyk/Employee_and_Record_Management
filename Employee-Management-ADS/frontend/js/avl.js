// AVL Tree Visualizer & C++ event playback controls.
const AvlPage = {
  state: null,
  player: null,
  operation: "AVL operation",

  async load() {
    if (this.pendingTrace) {
      const trace = this.pendingTrace;
      this.pendingTrace = null;
      this.renderState(trace.tree, trace.events, trace.summary, trace.before, trace.operation);
      return;
    }
    this.state = await AdsAPI.avl();
    this.renderState(this.state);
  },

  renderState(tree, events = null, summaryText = null, beforeTree = null, operation = "AVL operation") {
    if (this.player) this.player.stop();
    this.state = tree;
    this.operation = operation;
    const root = events ? ((beforeTree && beforeTree.root) || null) : tree.root;
    TreeViz.renderSvg(document.getElementById("avlSvgStage"), root, "avl");
    document.getElementById("avlHeight").textContent = tree.height ?? 0;
    document.getElementById("avlNodes").textContent = tree.size ?? 0;
    document.getElementById("avlRotations").textContent = tree.rotations ?? 0;
    document.getElementById("avlRotBreakdown").textContent = `LL:${tree.ll || 0} RR:${tree.rr || 0} LR:${tree.lr || 0} RL:${tree.rl || 0}`;
    const validEl = document.getElementById("avlValidBadge");
    if (validEl) {
      validEl.className = `pill ${tree.valid ? "pill-green" : "pill-red"}`;
      validEl.textContent = tree.valid ? "PASS — Balanced" : "FAIL — Invalid";
    }
    if (summaryText) {
      const banner = document.getElementById("avlDemoBanner");
      banner.className = "banner success";
      banner.textContent = summaryText;
      banner.style.display = "block";
    }
    if (events) {
      this.player = TreeViz.createPlayer(events, document.getElementById("avlEventLog"), (event, _index, snapshot) => {
        const highlights = new Set(event ? (event.path || []) : []);
        if (event && event.nodeId >= 0) highlights.add(event.nodeId);
        TreeViz.renderSvg(document.getElementById("avlSvgStage"), snapshot, "avl", highlights, event ? event.nodeId : null);
      }, {
        prefix: "avl",
        operation,
        initialSnapshot: beforeTree || tree,
        speed: Number(document.getElementById("avlSpeedSlider").value),
        mode: document.getElementById("avlSimulationMode").value,
      });
    }
  },

  canStart() {
    if (TreeViz.activePlayer && TreeViz.activePlayer.isBusy()) {
      toast("Finish or stop the current simulation before starting another operation.", "error");
      return false;
    }
    if (this.player) this.player.stop();
    return true;
  },

  setMode(mode) {
    const continueButton = document.getElementById("avlNextButton");
    continueButton.textContent = mode === "explanation" ? "Continue" : "Next Step";
    if (this.player) this.player.setMode(mode);
  },

  setSpeedPreset(value) {
    if (value === "custom") {
      document.getElementById("avlSpeedSlider").disabled = false;
      return;
    }
    const speed = Number(value);
    document.getElementById("avlSpeedSlider").value = speed;
    document.getElementById("avlSpeedLabel").textContent = `${speed} ms`;
    if (this.player) this.player.setSpeed(speed);
  },

  setCustomSpeed(value) {
    document.getElementById("avlSpeedPreset").value = "custom";
    document.getElementById("avlSpeedLabel").textContent = `${value} ms`;
    if (this.player) this.player.setSpeed(value);
  },

  startSimulation() { if (this.player) this.player.start(); },
  pauseSimulation() { if (this.player) this.player.pause(); },
  resumeSimulation() { if (this.player) this.player.resume(); },
  nextStep() { if (this.player) this.player.next(); },
  previousStep() { if (this.player) this.player.previous(); },
  restartSimulation() { if (this.player) this.player.restart(); },
  stopSimulation() { if (this.player) this.player.stop(); },
  autoPlay() {
    document.getElementById("avlSimulationMode").value = "auto";
    this.setMode("auto");
  },

  async runPreset(preset) {
    if (!this.canStart()) return;
    try {
      const result = await AdsAPI.avlPreset(preset);
      this.renderState(result.avl, result.events, `${result.title}: ${result.description}`, result.avlBefore, `AVL ${preset} insertion`);
      await App.refreshDashboardOnly();
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async quickInsert() {
    if (!this.canStart()) return;
    const id = Number(document.getElementById("avlQuickId").value);
    if (!id) { toast("Enter a valid positive Employee ID", "error"); return; }
    try {
      const result = await AdsAPI.addEmployee({
        id, name: `Emp ${id}`, department: "Engineering", designation: "Engineer",
        salary: 85000, age: 29, experience: 4,
      });
      this.renderState(result.avl, result.avlMetrics.events, result.avlMetrics.message, result.avlBefore, "AVL insertion");
      await App.refreshDashboardOnly();
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async quickSearch() {
    if (!this.canStart()) return;
    const id = Number(document.getElementById("avlQuickId").value);
    if (!id) { toast("Enter a valid Employee ID", "error"); return; }
    try {
      const result = await AdsAPI.search(id);
      this.renderState(this.state, result.avlMetrics.events, result.avlMetrics.message, result.avlBefore, "AVL search");
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async quickDelete() {
    if (!this.canStart()) return;
    const id = Number(document.getElementById("avlQuickId").value);
    if (!id) { toast("Enter a valid Employee ID", "error"); return; }
    try {
      const result = await AdsAPI.deleteEmployee(id);
      this.renderState(result.avl, result.avlMetrics.events, result.avlMetrics.message, result.avlBefore, "AVL deletion");
      await App.refreshDashboardOnly();
    } catch (err) {
      toast(err.message, "error");
    }
  },
};
