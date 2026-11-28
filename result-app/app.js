const params = new URLSearchParams(window.location.search);
const API_URL = params.get("api") || "http://127.0.0.1:1880/api/people/result";
const CACHE_KEY = "iot-people-counter:last-result";

const el = (id) => document.getElementById(id);
el("apiLabel").textContent = "API: " + API_URL;

const fmtTime = (value) => {
  if (!value) return "—";
  const d = new Date(value);
  if (Number.isNaN(d.getTime())) return "—";
  return new Intl.DateTimeFormat("vi-VN", {
    hour: "2-digit", minute: "2-digit", second: "2-digit",
    day: "2-digit", month: "2-digit"
  }).format(d);
};

const eventInfo = (event) => {
  if (event === "IN") return { label: "Khách vào", icon: "↓" };
  if (event === "OUT") return { label: "Khách ra", icon: "↑" };
  if (event === "RESET") return { label: "Đã reset bộ đếm", icon: "↺" };
  if (event === "SET_MAX") return { label: "Đã thay đổi MAX", icon: "⚙" };
  return { label: event || "Chưa có sự kiện", icon: "•" };
};

function setConnection(mode, text) {
  const badge = el("connectionBadge");
  badge.className = "badge " + (
    mode === "online" ? "badge-online" :
    mode === "stale" ? "badge-stale" :
    mode === "offline" ? "badge-offline" : "badge-waiting"
  );
  badge.textContent = text;
}

function render(data, cached = false) {
  const current = Number(data.current || 0);
  const max = Number(data.max || 0);
  const incoming = Number(data.in || 0);
  const outgoing = Number(data.out || 0);
  const pct = max > 0 ? Math.round((current / max) * 100) : 0;

  el("inValue").textContent = incoming;
  el("outValue").textContent = outgoing;
  el("currentValue").textContent = current;
  el("maxValue").textContent = max;
  el("capacityPercent").textContent = pct + "%";
  el("capacityBar").style.width = Math.min(Math.max(pct, 0), 100) + "%";
  el("rawStatus").textContent = data.status || "WAITING";
  el("lastUpdated").textContent = data.updatedAt
    ? (cached ? "Kết quả gần nhất: " : "Cập nhật: ") + fmtTime(data.updatedAt)
    : "Chưa có dữ liệu";

  const statusBadge = el("statusBadge");
  const bar = el("capacityBar");
  bar.classList.remove("warning", "danger");

  let headline = "Khu vực còn chỗ";
  let detail = max > 0 ? "Còn " + Math.max(max - current, 0) + " chỗ trước khi đạt giới hạn." : "Chưa cấu hình giới hạn.";
  let statusClass = "status-ok";

  if (data.statusLevel === "danger" || data.status === "OVER_LIMIT" || (max > 0 && current > max)) {
    headline = "Khu vực đã vượt giới hạn";
    detail = "Vượt " + Math.max(current - max, 0) + " người so với MAX = " + max + ".";
    statusClass = "status-danger";
    bar.classList.add("danger");
  } else if (data.statusLevel === "warning" || data.status === "MAX" || (max > 0 && current === max)) {
    headline = "Khu vực đã đạt giới hạn";
    detail = "CURRENT = MAX = " + max + ". Không còn chỗ trống.";
    statusClass = "status-warning";
    bar.classList.add("warning");
  } else if (!data.updatedAt && data.status === "WAITING") {
    headline = "Chờ dữ liệu từ hệ thống";
    detail = "Hãy chạy Mosquitto, Node-RED và Wokwi để app nhận kết quả thật.";
    statusClass = "status-waiting";
  }

  el("resultHeadline").textContent = headline;
  el("resultDetail").textContent = cached ? detail + " Đang hiển thị dữ liệu đã lưu gần nhất." : detail;
  statusBadge.className = "status-pill " + statusClass;
  statusBadge.textContent = data.displayStatus || data.status || "CHỜ DỮ LIỆU";
  el("remainingValue").textContent = current > max && max > 0
    ? "Vượt " + (current - max) + " người"
    : "Còn " + Math.max(max - current, 0) + " chỗ";

  const latest = data.latestEvent;
  if (latest) {
    const info = eventInfo(latest.event);
    el("eventIcon").textContent = info.icon;
    el("eventName").textContent = info.label;
    el("eventTime").textContent = fmtTime(latest.time);
    el("eventIn").textContent = Number(latest.in || 0);
    el("eventOut").textContent = Number(latest.out || 0);
    el("eventCurrent").textContent = Number(latest.current || 0);
  }

  renderEvents(data.events || []);
  drawChart(data.history || []);

  if (cached) {
    setConnection("offline", "Mất kết nối · dữ liệu gần nhất");
  } else if (data.online) {
    setConnection("online", "Đang nhận dữ liệu thật");
  } else if (data.updatedAt) {
    setConnection("stale", "Dữ liệu đang tạm dừng");
  } else {
    setConnection("waiting", "Chờ Wokwi/ESP32");
  }
}

function renderEvents(events) {
  const body = el("eventTable");
  const rows = [...events].slice(-8).reverse();
  if (!rows.length) {
    body.innerHTML = '<tr><td colspan="5" class="empty-row">Chưa có sự kiện</td></tr>';
    return;
  }
  body.innerHTML = rows.map((e) => {
    const info = eventInfo(e.event);
    return '<tr>' +
      '<td>' + fmtTime(e.time) + '</td>' +
      '<td>' + info.icon + ' ' + info.label + '</td>' +
      '<td>' + Number(e.in || 0) + '</td>' +
      '<td>' + Number(e.out || 0) + '</td>' +
      '<td><b>' + Number(e.current || 0) + '</b></td>' +
    '</tr>';
  }).join("");
}

function drawChart(history) {
  const canvas = el("historyChart");
  const empty = el("chartEmpty");
  const points = history.slice(-60);
  if (points.length < 2) {
    empty.style.display = "grid";
    const ctx = canvas.getContext("2d");
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    return;
  }
  empty.style.display = "none";

  const rect = canvas.getBoundingClientRect();
  const dpr = Math.max(window.devicePixelRatio || 1, 1);
  canvas.width = Math.round(rect.width * dpr);
  canvas.height = Math.round(rect.height * dpr);
  const ctx = canvas.getContext("2d");
  ctx.scale(dpr, dpr);

  const w = rect.width;
  const h = rect.height;
  const pad = { l: 42, r: 16, t: 18, b: 30 };
  const plotW = w - pad.l - pad.r;
  const plotH = h - pad.t - pad.b;
  const maxY = Math.max(1, ...points.map(p => Number(p.current || 0)), ...points.map(p => Number(p.max || 0)));

  ctx.clearRect(0, 0, w, h);
  ctx.font = "12px system-ui";
  ctx.strokeStyle = "#dfe8ef";
  ctx.fillStyle = "#718595";
  ctx.lineWidth = 1;

  for (let i = 0; i <= 4; i++) {
    const y = pad.t + (plotH * i / 4);
    ctx.beginPath();
    ctx.moveTo(pad.l, y);
    ctx.lineTo(w - pad.r, y);
    ctx.stroke();
    const value = Math.round(maxY * (1 - i / 4));
    ctx.fillText(String(value), 10, y + 4);
  }

  const xy = points.map((p, i) => ({
    x: pad.l + (plotW * i / (points.length - 1)),
    y: pad.t + plotH - (Number(p.current || 0) / maxY) * plotH
  }));

  ctx.strokeStyle = "#1f70b5";
  ctx.lineWidth = 3;
  ctx.beginPath();
  xy.forEach((p, i) => i ? ctx.lineTo(p.x, p.y) : ctx.moveTo(p.x, p.y));
  ctx.stroke();

  ctx.fillStyle = "#1f70b5";
  xy.forEach((p) => {
    ctx.beginPath();
    ctx.arc(p.x, p.y, 3, 0, Math.PI * 2);
    ctx.fill();
  });

  const last = points[points.length - 1];
  const maxLine = Number(last.max || 0);
  if (maxLine > 0) {
    const y = pad.t + plotH - (maxLine / maxY) * plotH;
    ctx.save();
    ctx.setLineDash([6, 5]);
    ctx.strokeStyle = "#d77800";
    ctx.lineWidth = 1.5;
    ctx.beginPath();
    ctx.moveTo(pad.l, y);
    ctx.lineTo(w - pad.r, y);
    ctx.stroke();
    ctx.restore();
    ctx.fillStyle = "#d77800";
    ctx.fillText("MAX " + maxLine, Math.max(pad.l, w - 72), Math.max(14, y - 6));
  }
}

async function refresh() {
  try {
    const response = await fetch(API_URL, { cache: "no-store" });
    if (!response.ok) throw new Error("HTTP " + response.status);
    const data = await response.json();
    localStorage.setItem(CACHE_KEY, JSON.stringify(data));
    render(data, false);
  } catch (error) {
    const cached = localStorage.getItem(CACHE_KEY);
    if (cached) {
      try {
        render(JSON.parse(cached), true);
        return;
      } catch (_) {}
    }
    setConnection("offline", "Không kết nối được Node-RED");
    el("lastUpdated").textContent = "Kiểm tra API " + API_URL;
  }
}

window.addEventListener("resize", () => {
  const cached = localStorage.getItem(CACHE_KEY);
  if (cached) {
    try { drawChart(JSON.parse(cached).history || []); } catch (_) {}
  }
});

refresh();
setInterval(refresh, 1000);
