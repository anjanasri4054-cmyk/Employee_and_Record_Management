// Reusable SVG Tree Renderer + Deterministic Event Replay Controller
// Renders ACTUAL tree JSON emitted by C++ AVLTree, RedBlackTree, and BST.
function explainSimulationAction(action) {
  const explanations = {
    GO_LEFT: "The value is smaller than the current node, so the C++ tree search follows its left link.",
    GO_RIGHT: "The value is larger than the current node, so the C++ tree search follows its right link.",
    INSERT: "The C++ algorithm has reached the insertion position and created the node.",
    UPDATE_HEIGHT: "AVL has updated this node's height from the heights of its children.",
    CHECK_BF: "AVL checks subtree heights here to see whether this node still satisfies the balance rule.",
    IMBALANCE_LL: "The left side is too tall after a left-left insertion path, so a right rotation is needed.",
    IMBALANCE_RR: "The right side is too tall after a right-right insertion path, so a left rotation is needed.",
    IMBALANCE_LR: "The left subtree leans right, so the C++ algorithm uses a left rotation followed by a right rotation.",
    IMBALANCE_RL: "The right subtree leans left, so the C++ algorithm uses a right rotation followed by a left rotation.",
    ROTATE_LEFT: "A left rotation moves the right child up while preserving the sorted order.",
    ROTATE_RIGHT: "A right rotation moves the left child up while preserving the sorted order.",
    VIOLATION: "The C++ Red-Black insertion found a red parent and red child, which must be repaired.",
    UNCLE_CHECK: "The uncle's actual color determines whether the C++ fix-up recolors nodes or rotates.",
    RECOLOR: "The C++ fix-up changes these node colors to restore Red-Black rules.",
    ROOT_BLACK: "The root must be black, so the C++ algorithm enforces that final rule.",
    DELETE: "The C++ operation removed the selected node; the following events show any required repair.",
    REPLACE: "A two-child deletion uses the inorder successor so the search-tree ordering remains correct.",
    ATTACH: "The C++ recursion attached the updated subtree at this parent; height checks follow on the way back up.",
    FOUND: "The search reached the requested employee ID.",
    NOT_FOUND: "The search reached an empty link without finding the requested employee ID.",
    DUPLICATE: "Employee IDs must be unique, so the C++ operation rejected this insertion.",
    FINAL: "This is the completed tree produced by the C++ operation.",
    FIXUP_DONE: "The deletion repair is complete; the tree is ready for final validation.",
    VALIDATE: "The C++ tree checked its ordering and balance or color rules after the operation.",
  };
  return explanations[action] || "This step is reported by the C++ data structure operation.";
}

const TreeViz = {
  activePlayer: null,

  canStartOperation() {
    if (this.activePlayer && this.activePlayer.isBusy()) {
      toast("Finish or stop the current simulation before running another data operation.", "error");
      return false;
    }
    return true;
  },

  layout(root) {
    if (!root) return { nodes: [], edges: [], width: 640, height: 180 };
    const nodes = [];
    const edges = [];
    let xCounter = 0;
    let maxDepth = 0;

    function assign(node, depth) {
      if (!node) return null;
      if (depth > maxDepth) maxDepth = depth;
      const left = assign(node.left, depth + 1);
      const x = xCounter++;
      const right = assign(node.right, depth + 1);
      const item = { node, x, depth };
      nodes.push(item);
      if (left) edges.push({ from: item, to: left });
      if (right) edges.push({ from: item, to: right });
      return item;
    }
    assign(root, 0);

    const stepX = Math.max(58, Math.min(82, 860 / Math.max(nodes.length, 1)));
    const stepY = 78;
    const padX = 52;
    const padY = 44;
    nodes.forEach((it) => {
      it.px = padX + it.x * stepX;
      it.py = padY + it.depth * stepY;
    });
    return {
      nodes,
      edges,
      width: Math.max(620, padX * 2 + Math.max(0, xCounter - 1) * stepX),
      height: Math.max(220, padY * 2 + maxDepth * stepY + 34),
    };
  },

  renderSvg(containerEl, root, mode = "avl", highlightSet = new Set(), activeNodeId = null) {
    if (!containerEl) return;
    if (!root) {
      containerEl.innerHTML = `<div style="padding:48px;color:#64748b;font-weight:600;">Tree is currently empty. Add an employee or load a demo preset.</div>`;
      return;
    }
    const { nodes, edges, width, height } = this.layout(root);
    const svgParts = [`<svg class="tree-svg" viewBox="0 0 ${width} ${height}" xmlns="http://www.w3.org/2000/svg">`];

    edges.forEach(({ from, to }) => {
      const activeEdge = highlightSet.has(from.node.key) && highlightSet.has(to.node.key);
      svgParts.push(
        `<line x1="${from.px}" y1="${from.py}" x2="${to.px}" y2="${to.py}" stroke="${activeEdge ? "#0d9488" : "#94a3b8"}" stroke-width="${activeEdge ? 3 : 2}" />`
      );
    });

    nodes.forEach(({ node, px, py }) => {
      const isHighlighted = highlightSet.has(node.key);
      const isActive = activeNodeId === node.key;
      let fill = "#0f2942";
      let stroke = "#0d9488";
      let textFill = "#ffffff";

      if (mode === "rbt") {
        fill = node.color === "RED" ? "#dc2626" : "#0f172a";
        stroke = isActive ? "#f59e0b" : isHighlighted ? "#0d9488" : "#cbd5e1";
      } else if (mode === "avl") {
        const bf = node.bf ?? 0;
        if (Math.abs(bf) > 1) { fill = "#dc2626"; stroke = "#991b1b"; }
        else if (isActive) { fill = "#d97706"; stroke = "#92400e"; }
        else if (isHighlighted) { fill = "#0d9488"; stroke = "#0f766e"; }
        else { fill = "#0f2942"; stroke = "#0d9488"; }
      } else {
        fill = isHighlighted ? "#0d9488" : "#334155";
        stroke = "#94a3b8";
      }

      svgParts.push(`<g class="tree-node">`);
      svgParts.push(`<circle cx="${px}" cy="${py}" r="22" fill="${fill}" stroke="${stroke}" stroke-width="${isActive || isHighlighted ? 4 : 2.5}" />`);
      svgParts.push(`<text x="${px}" y="${py + 5}" text-anchor="middle" fill="${textFill}" font-size="13" font-weight="700" font-family="Inter,Segoe UI,sans-serif">${node.key}</text>`);

      if (mode === "avl") {
        const bf = node.bf ?? 0;
        const h = node.height ?? 1;
        svgParts.push(`<rect x="${px - 28}" y="${py + 24}" width="56" height="16" rx="5" fill="#e2e8f0" />`);
        svgParts.push(`<text x="${px}" y="${py + 35}" text-anchor="middle" fill="#0f172a" font-size="10" font-weight="700">h:${h} bf:${bf > 0 ? "+" + bf : bf}</text>`);
      } else if (mode === "rbt") {
        svgParts.push(`<text x="${px}" y="${py + 36}" text-anchor="middle" fill="${node.color === "RED" ? "#dc2626" : "#0f172a"}" font-size="10" font-weight="700">${node.color}</text>`);
      }
      svgParts.push(`</g>`);
    });

    svgParts.push(`</svg>`);
    containerEl.innerHTML = svgParts.join("");
  },

  renderSimulationPanel(prefix, operation, events, event, index) {
    const total = events ? events.length : 0;
    const current = index + 1;
    const setText = (suffix, value) => {
      const el = document.getElementById(`${prefix}Sim${suffix}`);
      if (el) el.textContent = value;
    };
    const progress = document.getElementById(`${prefix}SimProgress`);
    if (progress) progress.style.width = `${total ? (current / total) * 100 : 0}%`;
    setText("Step", `${Math.max(0, current)} / ${total}`);
    setText("Operation", operation || "Waiting for a C++ operation");
    setText("Action", event ? `${event.action}: ${event.detail}` : "Choose an operation, then start the simulation.");
    setText("Why", event ? explainSimulationAction(event.action) : "Manual Learning Mode advances only when you choose a step.");
    setText("Node", event && event.nodeId !== undefined ? `#${event.nodeId}` : "—");
    const next = events && events[index + 1];
    setText("Next", next ? `${next.action}: ${next.detail}` : (event ? "This is the final recorded event." : "The first C++ event is ready to play."));
  },

  createPlayer(events, listEl, onStep, options = {}) {
    let idx = -1;
    let timer = null;
    let active = true;
    let paused = false;
    let stopped = false;
    let speed = options.speed || 2500;
    let mode = options.mode || "manual";
    let currentSnapshot = options.initialSnapshot || null;

    const rootOf = (snapshot) => snapshot && Object.prototype.hasOwnProperty.call(snapshot, "root")
      ? snapshot.root
      : snapshot;

    function cloneNode(node) {
      if (!node) return null;
      return { ...node, left: cloneNode(node.left), right: cloneNode(node.right) };
    }

    function graftSubtree(root, targetKey, subtree) {
      let replaced = false;
      function visit(node) {
        if (!node || replaced) return node;
        if (node.key === targetKey) {
          replaced = true;
          return cloneNode(subtree);
        }
        const copy = { ...node };
        copy.left = visit(node.left);
        if (replaced) return copy;
        copy.right = visit(node.right);
        return copy;
      }
      const result = visit(root);
      return replaced ? result : root;
    }

    function snapshotAt(targetIndex) {
      let snapshot = rootOf(options.initialSnapshot || null);
      for (let i = 0; i <= targetIndex; i++) {
        const event = events[i];
        if (!event || !event.snapshot) continue;
        if (event.snapshotScope === "root") snapshot = event.snapshot;
        else if (event.snapshotScope === "subtree" && event.snapshotTarget !== undefined) {
          snapshot = graftSubtree(snapshot, event.snapshotTarget, event.snapshot);
        } else snapshot = event.snapshot;
      }
      return snapshot;
    }

    function renderLog() {
      if (!listEl) return;
      if (!events || events.length === 0) {
        listEl.innerHTML = `<div style="color:#64748b;font-size:12.5px;padding:8px;">Perform an insert, search, delete, or preset to see the real C++ event log.</div>`;
        return;
      }
      listEl.innerHTML = events
        .map(
          (e, i) => `
        <div class="event-item ${i < idx ? "completed" : ""} ${i === idx ? "active" : ""}" data-step="${i}">
          <span class="event-step">${i < idx ? "✓" : (e.step || i + 1)}</span>
          <div>
            <span class="pill pill-teal">${escapeHtml(e.action)}</span>
            <span style="margin-left:6px;color:#0f172a;">${escapeHtml(e.detail)}</span>
          </div>
        </div>`
        )
        .join("");
      const active = listEl.querySelector(".event-item.active");
      if (active) active.scrollIntoView({ block: "nearest" });
    }

    function applyStep(newIdx) {
      if (!events || events.length === 0) return;
      idx = Math.max(-1, Math.min(events.length - 1, newIdx));
      currentSnapshot = snapshotAt(idx);
      renderLog();
      TreeViz.renderSimulationPanel(options.prefix, options.operation, events, idx >= 0 ? events[idx] : null, idx);
      if (onStep) onStep(idx >= 0 ? events[idx] : null, idx, rootOf(currentSnapshot));
      if (idx >= events.length - 1) {
        active = false;
        paused = false;
      }
    }

    function clearTimer() {
      if (timer !== null) {
        clearTimeout(timer);
        timer = null;
      }
    }

    function scheduleNext() {
      clearTimer();
      if (paused || stopped || !active || mode !== "auto" || idx >= events.length - 1) return;
      timer = setTimeout(() => {
        timer = null;
        applyStep(idx + 1);
        scheduleNext();
      }, speed);
    }

    function start() {
      if (!events || events.length === 0 || stopped) return;
      active = true;
      paused = false;
      if (mode === "auto") {
        if (idx < 0) applyStep(0);
        scheduleNext();
      } else {
        applyStep(idx + 1);
      }
    }

    function play() {
      mode = "auto";
      active = true;
      paused = false;
      if (idx < 0 && events && events.length) applyStep(0);
      scheduleNext();
    }

    function next() {
      clearTimer();
      if (stopped) return;
      active = true;
      paused = false;
      applyStep(idx + 1);
    }

    function previous() {
      clearTimer();
      if (stopped) return;
      active = true;
      paused = true;
      applyStep(idx - 1);
    }

    function pause() {
      clearTimer();
      paused = true;
    }

    function resume() {
      if (stopped || idx >= events.length - 1) return;
      paused = false;
      active = true;
      if (mode === "auto") {
        if (idx < 0 && events && events.length) applyStep(0);
        scheduleNext();
      }
    }

    function restart() {
      clearTimer();
      stopped = false;
      active = true;
      paused = true;
      applyStep(-1);
    }

    function stop() {
      clearTimer();
      stopped = true;
      active = false;
      paused = true;
    }

    function setMode(nextMode) {
      mode = nextMode;
      if (mode === "auto") play();
      else {
        clearTimer();
        paused = true;
      }
    }

    function setSpeed(nextSpeed) {
      speed = Math.max(500, Math.min(5000, Number(nextSpeed) || 2500));
      if (timer !== null) scheduleNext();
    }

    function isBusy() {
      return active && !stopped && idx < events.length - 1;
    }

    renderLog();
    TreeViz.renderSimulationPanel(options.prefix, options.operation, events, null, idx);
    if (onStep) onStep(null, -1, rootOf(currentSnapshot));
    const player = {
      start, play, pause, resume, next, previous, restart, stop, setMode, setSpeed,
      jumpTo: applyStep, isBusy, getIndex: () => idx,
    };
    if (TreeViz.activePlayer && TreeViz.activePlayer !== player) TreeViz.activePlayer.stop();
    TreeViz.activePlayer = player;
    return player;
  },

  togglePresentation() {
    const enabled = document.body.classList.toggle("presentation-mode");
    document.querySelectorAll(".presentation-toggle").forEach((button) => {
      button.textContent = enabled ? "EXIT PRESENTATION MODE" : "PRESENTATION MODE";
      button.setAttribute("aria-pressed", String(enabled));
    });
  },
};

function escapeHtml(str) {
  return String(str ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function drawBarChart(canvas, title, labels, seriesList) {
  if (!canvas) return;
  const ctx = canvas.getContext("2d");
  const dpr = window.devicePixelRatio || 1;
  const w = Math.max(320, canvas.clientWidth || 540);
  const h = 260;
  canvas.width = w * dpr;
  canvas.height = h * dpr;
  ctx.scale(dpr, dpr);
  ctx.clearRect(0, 0, w, h);

  const padL = 56, padR = 16, padT = 38, padB = 42;
  const pw = w - padL - padR;
  const ph = h - padT - padB;
  const allVals = seriesList.flatMap((s) => s.values);
  const maxV = Math.max(...allVals, 1) * 1.18;

  ctx.fillStyle = "#0f172a";
  ctx.font = "bold 13px Inter, Segoe UI, sans-serif";
  ctx.fillText(title, padL, 20);

  // Legend
  let lx = w - padR;
  ctx.font = "11px Inter, Segoe UI, sans-serif";
  for (let i = seriesList.length - 1; i >= 0; i--) {
    const s = seriesList[i];
    const tw = ctx.measureText(s.label).width;
    lx -= tw;
    ctx.fillStyle = "#334155";
    ctx.fillText(s.label, lx, 20);
    lx -= 16;
    ctx.fillStyle = s.color;
    ctx.fillRect(lx, 11, 11, 11);
    lx -= 14;
  }

  // Grid lines
  ctx.strokeStyle = "#e2e8f0";
  ctx.fillStyle = "#64748b";
  ctx.font = "11px Inter, Segoe UI, sans-serif";
  for (let i = 0; i <= 4; i++) {
    const y = padT + ph - (ph * i) / 4;
    ctx.beginPath(); ctx.moveTo(padL, y); ctx.lineTo(w - padR, y); ctx.stroke();
    ctx.textAlign = "right";
    const v = (maxV * i) / 4;
    ctx.fillText(v >= 100 ? v.toFixed(0) : v.toFixed(2), padL - 7, y + 4);
  }

  const groupW = pw / Math.max(labels.length, 1);
  const barW = Math.min(34, (groupW * 0.72) / seriesList.length);
  labels.forEach((lbl, gi) => {
    const startX = padL + gi * groupW + (groupW - barW * seriesList.length) / 2;
    seriesList.forEach((s, si) => {
      const val = Math.max(0, s.values[gi] || 0);
      const bh = (val / maxV) * ph;
      const x = startX + si * barW;
      const y = padT + ph - bh;
      ctx.fillStyle = s.color;
      ctx.fillRect(x, y, barW - 2, bh);
    });
    ctx.fillStyle = "#0f172a";
    ctx.textAlign = "center";
    ctx.fillText(lbl, padL + gi * groupW + groupW / 2, h - 18);
  });
}
