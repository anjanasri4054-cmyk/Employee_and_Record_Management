// Dashboard charts using Chart.js when available, with crisp offline Canvas fallback.
let salaryChartInstance = null;
let countChartInstance = null;

function isLight() {
  return document.body.classList.contains("light-theme");
}

function drawFallbackBarChart(canvas, labels, values, colors, formatFn) {
  const ctx = canvas.getContext("2d");
  const dpr = window.devicePixelRatio || 1;
  const rect = canvas.parentElement.getBoundingClientRect();
  const w = Math.max(300, rect.width);
  const h = Math.max(220, rect.height);
  canvas.width = w * dpr;
  canvas.height = h * dpr;
  ctx.scale(dpr, dpr);
  ctx.clearRect(0, 0, w, h);

  const textColor = isLight() ? "#334155" : "#cbd5e1";
  const gridColor = isLight() ? "rgba(15,23,42,0.08)" : "rgba(148,163,184,0.14)";
  const padL = 60, padR = 18, padT = 20, padB = 42;
  const plotW = w - padL - padR;
  const plotH = h - padT - padB;
  const maxVal = Math.max(...values, 1) * 1.15;

  ctx.font = "11px Inter, Segoe UI, sans-serif";
  ctx.strokeStyle = gridColor;
  ctx.fillStyle = textColor;
  for (let i = 0; i <= 4; i++) {
    const y = padT + plotH - (plotH * i) / 4;
    ctx.beginPath();
    ctx.moveTo(padL, y);
    ctx.lineTo(w - padR, y);
    ctx.stroke();
    const tick = formatFn((maxVal * i) / 4);
    ctx.textAlign = "right";
    ctx.fillText(tick, padL - 8, y + 4);
  }

  const slot = plotW / Math.max(labels.length, 1);
  const barW = Math.min(48, slot * 0.62);
  labels.forEach((lbl, i) => {
    const val = values[i];
    const barH = (val / maxVal) * plotH;
    const x = padL + i * slot + (slot - barW) / 2;
    const y = padT + plotH - barH;
    ctx.fillStyle = colors[i % colors.length];
    ctx.beginPath();
    ctx.roundRect ? ctx.roundRect(x, y, barW, barH, [6, 6, 0, 0]) : ctx.rect(x, y, barW, barH);
    ctx.fill();
    ctx.fillStyle = textColor;
    ctx.textAlign = "center";
    ctx.fillText(lbl.length > 9 ? lbl.slice(0, 8) + "…" : lbl, x + barW / 2, h - 18);
  });
}

function drawFallbackDonut(canvas, labels, values, colors) {
  const ctx = canvas.getContext("2d");
  const dpr = window.devicePixelRatio || 1;
  const rect = canvas.parentElement.getBoundingClientRect();
  const w = Math.max(260, rect.width);
  const h = Math.max(220, rect.height);
  canvas.width = w * dpr;
  canvas.height = h * dpr;
  ctx.scale(dpr, dpr);
  ctx.clearRect(0, 0, w, h);

  const total = values.reduce((a, b) => a + b, 0) || 1;
  const cx = w * 0.34;
  const cy = h * 0.5;
  const r = Math.min(cx, cy) - 18;
  let angle = -Math.PI / 2;
  values.forEach((v, i) => {
    const slice = (v / total) * Math.PI * 2;
    ctx.beginPath();
    ctx.moveTo(cx, cy);
    ctx.arc(cx, cy, r, angle, angle + slice);
    ctx.closePath();
    ctx.fillStyle = colors[i % colors.length];
    ctx.fill();
    angle += slice;
  });
  ctx.beginPath();
  ctx.arc(cx, cy, r * 0.56, 0, Math.PI * 2);
  ctx.fillStyle = isLight() ? "#ffffff" : "#151e35";
  ctx.fill();

  const textColor = isLight() ? "#334155" : "#e2e8f0";
  ctx.font = "12px Inter, Segoe UI, sans-serif";
  labels.forEach((lbl, i) => {
    const lx = w * 0.65;
    const ly = 34 + i * 24;
    ctx.fillStyle = colors[i % colors.length];
    ctx.fillRect(lx, ly - 10, 12, 12);
    ctx.fillStyle = textColor;
    ctx.textAlign = "left";
    ctx.fillText(`${lbl} (${values[i]})`, lx + 18, ly);
  });
}

function renderDashboardCharts(departments) {
  const salCanvas = document.getElementById("deptSalaryChart");
  const cntCanvas = document.getElementById("deptCountChart");
  if (!salCanvas || !cntCanvas) return;

  const labels = departments.map((d) => d.department);
  const avgSalaries = departments.map((d) => Math.round(d.averageSalary));
  const counts = departments.map((d) => d.count);
  const palette = ["#6366f1", "#06b6d4", "#10b981", "#f59e0b", "#ec4899", "#8b5cf6", "#38bdf8", "#f97316"];
  const tickColor = isLight() ? "#475569" : "#94a3b8";
  const gridColor = isLight() ? "rgba(15,23,42,0.08)" : "rgba(148,163,184,0.14)";

  if (typeof window.Chart === "function") {
    if (salaryChartInstance) salaryChartInstance.destroy();
    if (countChartInstance) countChartInstance.destroy();

    salaryChartInstance = new window.Chart(salCanvas, {
      type: "bar",
      data: {
        labels,
        datasets: [{
          label: "Avg Salary ($)",
          data: avgSalaries,
          backgroundColor: palette,
          borderRadius: 7,
          maxBarThickness: 44,
        }],
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: { legend: { display: false } },
        scales: {
          x: { ticks: { color: tickColor }, grid: { display: false } },
          y: {
            ticks: { color: tickColor, callback: (v) => "$" + Math.round(v / 1000) + "k" },
            grid: { color: gridColor },
          },
        },
      },
    });

    countChartInstance = new window.Chart(cntCanvas, {
      type: "doughnut",
      data: {
        labels,
        datasets: [{
          data: counts,
          backgroundColor: palette,
          borderWidth: 2,
          borderColor: isLight() ? "#ffffff" : "#151e35",
        }],
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        cutout: "58%",
        plugins: {
          legend: {
            position: "right",
            labels: { color: tickColor, boxWidth: 12, padding: 12 },
          },
        },
      },
    });
  } else {
    drawFallbackBarChart(salCanvas, labels, avgSalaries, palette, (v) => "$" + Math.round(v / 1000) + "k");
    drawFallbackDonut(cntCanvas, labels, counts, palette);
  }
}
