// Red-Black Tree Visualizer & C++ event playback controls.
const RbtPage = {
  state: null,
  player: null,
  operation: "Red-Black operation",

  async load() {
    if (this.pendingTrace) {
      const trace = this.pendingTrace;
      this.pendingTrace = null;
      this.renderState(trace.tree, trace.events, trace.summary, trace.before, trace.operation);
      return;
    }
    this.state = await AdsAPI.redblack();
    this.renderState(this.state);
  },

  renderState(tree, events = null, summaryText = null, beforeTree = null, operation = "Red-Black operation") {
    if (this.player) this.player.stop();
    this.state = tree;
    this.operation = operation;
    const root = events ? ((beforeTree && beforeTree.root) || null) : tree.root;
    TreeViz.renderSvg(document.getElementById("rbtSvgStage"), root, "rbt");
    document.getElementById("rbtHeight").textContent = tree.height ?? 0;
    document.getElementById("rbtBlackHeight").textContent = tree.blackHeight ?? 0;
    document.getElementById("rbtRotations").textContent = tree.rotations ?? 0;
    document.getElementById("rbtRecolorings").textContent = tree.recolorings ?? 0;
    const validEl = document.getElementById("rbtValidBadge");
    if (validEl) {
      validEl.className = `pill ${tree.valid ? "pill-green" : "pill-red"}`;
      validEl.textContent = tree.valid ? "PASS — Valid RB Tree" : "FAIL — Invalid";
    }
    if (summaryText) {
      const banner = document.getElementById("rbtDemoBanner");
      banner.className = "banner success";
      banner.textContent = summaryText;
      banner.style.display = "block";
    }
    if (events) {
      this.player = TreeViz.createPlayer(events, document.getElementById("rbtEventLog"), (event, _index, snapshot) => {
        const highlights = new Set(event ? (event.path || []) : []);
        if (event && event.nodeId >= 0) highlights.add(event.nodeId);
        TreeViz.renderSvg(document.getElementById("rbtSvgStage"), snapshot, "rbt", highlights, event ? event.nodeId : null);
      }, {
        prefix: "rbt",
        operation,
        initialSnapshot: beforeTree || tree,
        speed: Number(document.getElementById("rbtSpeedSlider").value),
        mode: document.getElementById("rbtSimulationMode").value,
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
    const continueButton = document.getElementById("rbtNextButton");
    continueButton.textContent = mode === "explanation" ? "Continue" : "Next Step";
    if (this.player) this.player.setMode(mode);
  },

  setSpeedPreset(value) {
    if (value === "custom") {
      document.getElementById("rbtSpeedSlider").disabled = false;
      return;
    }
    const speed = Number(value);
    document.getElementById("rbtSpeedSlider").value = speed;
    document.getElementById("rbtSpeedLabel").textContent = `${speed} ms`;
    if (this.player) this.player.setSpeed(speed);
  },

  setCustomSpeed(value) {
    document.getElementById("rbtSpeedPreset").value = "custom";
    document.getElementById("rbtSpeedLabel").textContent = `${value} ms`;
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
    document.getElementById("rbtSimulationMode").value = "auto";
    this.setMode("auto");
  },

  async runPreset(preset) {
    if (!this.canStart()) return;
    try {
      const result = await AdsAPI.rbtPreset(preset);
      this.renderState(result.redblack, result.events, `${result.title}: ${result.description}`, result.rbtBefore, `Red-Black ${preset} operation`);
      await App.refreshDashboardOnly();
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async quickInsert() {
    if (!this.canStart()) return;
    const id = Number(document.getElementById("rbtQuickId").value);
    if (!id) { toast("Enter a valid positive Employee ID", "error"); return; }
    try {
      const result = await AdsAPI.addEmployee({
        id, name: `Emp ${id}`, department: "Data Science", designation: "Analyst",
        salary: 88000, age: 30, experience: 5,
      });
      this.renderState(result.redblack, result.rbtMetrics.events, result.rbtMetrics.message, result.rbtBefore, "Red-Black insertion");
      await App.refreshDashboardOnly();
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async quickSearch() {
    if (!this.canStart()) return;
    const id = Number(document.getElementById("rbtQuickId").value);
    if (!id) { toast("Enter a valid Employee ID", "error"); return; }
    try {
      const result = await AdsAPI.search(id);
      this.renderState(this.state, result.rbtMetrics.events, result.rbtMetrics.message, result.rbtBefore, "Red-Black search");
    } catch (err) {
      toast(err.message, "error");
    }
  },

  async quickDelete() {
    if (!this.canStart()) return;
    const id = Number(document.getElementById("rbtQuickId").value);
    if (!id) { toast("Enter a valid Employee ID", "error"); return; }
    try {
      const result = await AdsAPI.deleteEmployee(id);
      this.renderState(result.redblack, result.rbtMetrics.events, result.rbtMetrics.message, result.rbtBefore, "Red-Black deletion");
      await App.refreshDashboardOnly();
    } catch (err) {
      toast(err.message, "error");
    }
  },
};
