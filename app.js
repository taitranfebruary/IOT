// He thong giam sat ro ri nuoc - Web Dashboard
// Tran Tan Tai
// Mon hoc: IoT

// --- CAU HINH MQTT ---
const MQTT_BROKER = "wss://broker.emqx.io:8084/mqtt";
const TOPICS = {
  DATA: "wokwi-waterleak-tantai/data",
  STATUS: "wokwi-waterleak-tantai/status",
  COMMAND: "wokwi-waterleak-tantai/command",
  CONFIG: "wokwi-waterleak-tantai/config",
  EVENT: "wokwi-waterleak-tantai/event",
  LEGACY_PUB: "wokwi-waterleak-tantai/pub",
  LEGACY_SUB: "wokwi-waterleak-tantai/sub"
};

// ---
// GLOBAL STATE
// ---
const state = {
  connected: false,
  messagesReceived: 0,
  lastData: null,
  history: [],
  events: [],
  chartSamples: 30,
  theme: localStorage.getItem('theme') || 'dark',
  soundEnabled: true,
  notificationsEnabled: false,
  alarmActive: false
};

// ---
// MQTT CLIENT SETUP
// ---
const clientId = "webclient-" + Math.random().toString(16).substr(2, 8);
const client = mqtt.connect(MQTT_BROKER, {
  clientId,
  clean: true,
  reconnectPeriod: 3000,
  connectTimeout: 10000
});

// ---
// DOM ELEMENTS
// ---
const elements = {
  connectionBadge: document.getElementById("connectionBadge"),
  connectionStatus: document.getElementById("connectionStatus"),
  alertBanner: document.getElementById("alertBanner"),
  alertMessage: document.getElementById("alertMessage"),
  flowValue: document.getElementById("flowValue"),
  valveValue: document.getElementById("valveValue"),
  valveIcon: document.getElementById("valveIcon"),
  valveMode: document.getElementById("valveMode"),
  directValue: document.getElementById("directValue"),
  directIcon: document.getElementById("directIcon"),
  hiddenValue: document.getElementById("hiddenValue"),
  hiddenIcon: document.getElementById("hiddenIcon"),
  hiddenProgressContainer: document.getElementById("hiddenProgressContainer"),
  hiddenProgressBar: document.getElementById("hiddenProgressBar"),
  hiddenProgressText: document.getElementById("hiddenProgressText"),
  zonesGrid: document.getElementById("zonesGrid"),
  zonesStatus: document.getElementById("zonesStatus"),
  historyBody: document.getElementById("historyBody"),
  eventsList: document.getElementById("eventsList"),
  uptimeValue: document.getElementById("uptimeValue"),
  rssiValue: document.getElementById("rssiValue"),
  leakCountValue: document.getElementById("leakCountValue"),
  messagesCount: document.getElementById("messagesCount"),
  buzzerStatus: document.getElementById("buzzerStatus"),
  chartRange: document.getElementById("chartRange"),
  themeIcon: document.getElementById("themeIcon")
};

// ---
// CHART SETUP
// ---
const chartCtx = document.getElementById("flowChart").getContext("2d");
const flowChart = new Chart(chartCtx, {
  type: "line",
  data: {
    labels: [],
    datasets: [
      {
        label: "Lưu lượng (%)",
        data: [],
        borderColor: "#3b82f6",
        backgroundColor: "rgba(59, 130, 246, 0.1)",
        fill: true,
        tension: 0.4,
        pointRadius: 2,
        pointHoverRadius: 5
      }
    ]
  },
  options: {
    responsive: true,
    maintainAspectRatio: false,
    plugins: {
      legend: {
        display: false
      },
      tooltip: {
        mode: 'index',
        intersect: false,
        backgroundColor: 'rgba(15, 23, 42, 0.9)',
        titleColor: '#f1f5f9',
        bodyColor: '#f1f5f9',
        borderColor: '#475569',
        borderWidth: 1
      }
    },
    scales: {
      y: {
        beginAtZero: true,
        max: 100,
        grid: {
          color: 'rgba(71, 85, 105, 0.3)'
        },
        ticks: {
          color: '#94a3b8'
        }
      },
      x: {
        grid: {
          display: false
        },
        ticks: {
          color: '#94a3b8',
          maxTicksLimit: 8
        }
      }
    },
    interaction: {
      mode: 'nearest',
      axis: 'x',
      intersect: false
    }
  }
});

// ---
// AUDIO ALERTS
// ---
const audioContext = new (window.AudioContext || window.webkitAudioContext)();

function playAlertSound() {
  if (!state.soundEnabled) return;
  
  const oscillator = audioContext.createOscillator();
  const gainNode = audioContext.createGain();
  
  oscillator.connect(gainNode);
  gainNode.connect(audioContext.destination);
  
  oscillator.frequency.setValueAtTime(880, audioContext.currentTime);
  oscillator.type = 'square';
  
  gainNode.gain.setValueAtTime(0.1, audioContext.currentTime);
  gainNode.gain.exponentialRampToValueAtTime(0.01, audioContext.currentTime + 0.5);
  
  oscillator.start(audioContext.currentTime);
  oscillator.stop(audioContext.currentTime + 0.5);
}

function playSuccessSound() {
  if (!state.soundEnabled) return;
  
  const oscillator = audioContext.createOscillator();
  const gainNode = audioContext.createGain();
  
  oscillator.connect(gainNode);
  gainNode.connect(audioContext.destination);
  
  oscillator.frequency.setValueAtTime(523, audioContext.currentTime);
  oscillator.frequency.setValueAtTime(659, audioContext.currentTime + 0.1);
  oscillator.type = 'sine';
  
  gainNode.gain.setValueAtTime(0.1, audioContext.currentTime);
  gainNode.gain.exponentialRampToValueAtTime(0.01, audioContext.currentTime + 0.2);
  
  oscillator.start(audioContext.currentTime);
  oscillator.stop(audioContext.currentTime + 0.2);
}

// ---
// BROWSER NOTIFICATIONS
// ---
async function requestNotificationPermission() {
  if ("Notification" in window) {
    const permission = await Notification.requestPermission();
    state.notificationsEnabled = (permission === "granted");
  }
}

function showNotification(title, body, icon = "💧") {
  if (!state.notificationsEnabled) return;
  
  new Notification(title, {
    body,
    icon: `data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'><text y='.9em' font-size='90'>${icon}</text></svg>`,
    tag: 'water-leak-monitor'
  });
}

// ---
// MQTT EVENT HANDLERS
// ---
client.on("connect", () => {
  console.log("✓ MQTT Connected");
  state.connected = true;
  updateConnectionStatus("connected", "Đã kết nối");
  
  // Subscribe to all topics
  Object.values(TOPICS).forEach(topic => {
    client.subscribe(topic, (err) => {
      if (!err) console.log(`Subscribed: ${topic}`);
    });
  });
  
  addEvent("success", "Đã kết nối MQTT broker");
  showToast("Kết nối thành công!", "success");
});

client.on("reconnect", () => {
  console.log("↻ MQTT Reconnecting...");
  updateConnectionStatus("connecting", "Đang kết nối lại...");
});

client.on("close", () => {
  console.log("✗ MQTT Disconnected");
  state.connected = false;
  updateConnectionStatus("disconnected", "Mất kết nối");
  addEvent("danger", "Mất kết nối MQTT");
});

client.on("error", (err) => {
  console.error("MQTT Error:", err);
  updateConnectionStatus("disconnected", "Lỗi: " + err.message);
  addEvent("danger", "Lỗi MQTT: " + err.message);
});

client.on("message", (topic, payload) => {
  try {
    const data = JSON.parse(payload.toString());
    state.messagesReceived++;
    elements.messagesCount.textContent = state.messagesReceived;
    
    if (topic === TOPICS.DATA || topic === TOPICS.LEGACY_PUB) {
      handleSensorData(data);
    } else if (topic === TOPICS.STATUS) {
      handleStatusData(data);
    } else if (topic === TOPICS.EVENT) {
      handleEventData(data);
    }
  } catch (e) {
    console.error("Message parse error:", e);
  }
});

// ---
// DATA HANDLERS
// ---
function handleSensorData(data) {
  state.lastData = { ...data, timestamp: Date.now() };
  
  // Update zones
  updateZones(data.zones);
  
  // Update flow
  elements.flowValue.textContent = data.flowPct || 0;
  updateChart(data.flowPct || 0);
  
  // Update hidden leak progress
  if (data.hiddenProgress !== undefined && data.hiddenProgress > 0 && data.hiddenProgress < 100) {
    elements.hiddenProgressContainer.style.display = "block";
    elements.hiddenProgressBar.style.width = data.hiddenProgress + "%";
    elements.hiddenProgressText.textContent = data.hiddenProgress + "%";
  } else {
    elements.hiddenProgressContainer.style.display = "none";
  }
  
  // Update leak status
  updateLeakStatus(data.directLeak, data.hiddenLeak);
  
  // Update valve status
  updateValveStatus(data.relayShut, data.manualMode);
  
  // Update buzzer status
  if (data.buzzerMuted) {
    elements.buzzerStatus.textContent = "Trạng thái: Đã tắt chuông";
  } else if (data.alarmActive) {
    elements.buzzerStatus.textContent = "Trạng thái: Đang báo động";
  } else {
    elements.buzzerStatus.textContent = "Trạng thái: Bình thường";
  }
  
  // Update system info
  if (data.uptime !== undefined) {
    elements.uptimeValue.textContent = formatUptime(data.uptime);
  }
  if (data.rssi !== undefined) {
    elements.rssiValue.textContent = data.rssi;
  }
  
  // Add to history
  addHistoryRow(data);
  
  // Handle alarm state
  const isAlarm = data.directLeak || data.hiddenLeak;
  if (isAlarm && !state.alarmActive) {
    // New alarm
    state.alarmActive = true;
    playAlertSound();
    showNotification("🚨 CẢNH BÁO RÒ RỈ!", 
      data.directLeak ? "Phát hiện rò rỉ trực tiếp" : "Phát hiện rò rỉ ẩn",
      "🚨"
    );
  } else if (!isAlarm && state.alarmActive) {
    // Alarm cleared
    state.alarmActive = false;
    playSuccessSound();
  }
  
  // Update alert banner
  updateAlertBanner(data.directLeak, data.hiddenLeak);
}

function handleStatusData(data) {
  if (data.totalLeakEvents !== undefined) {
    elements.leakCountValue.textContent = data.totalLeakEvents;
  }
  
  if (data.uptime) {
    elements.uptimeValue.textContent = data.uptime;
  }
  
  if (data.config) {
    // Update settings form with current config
    document.getElementById("cfgHiddenThreshold").value = data.config.hiddenThreshold || 900;
    document.getElementById("cfgHiddenConfirmMs").value = data.config.hiddenConfirmMs || 15000;
    document.getElementById("cfgDirectConfirmMs").value = data.config.directConfirmMs || 3000;
    document.getElementById("cfgBuzzerEnabled").checked = data.config.buzzerEnabled !== false;
    document.getElementById("cfgAutoShutoff").checked = data.config.autoShutoff !== false;
  }
  
  addEvent("info", "Nhận thông tin trạng thái hệ thống");
}

function handleEventData(data) {
  const iconMap = {
    startup: "success",
    leak_detected: "danger",
    leak_cleared: "success",
    command: "info",
    config: "info",
    zone_change: "warning"
  };
  
  const icon = iconMap[data.type] || "info";
  addEvent(icon, data.message);
  
  if (data.type === "leak_detected") {
    playAlertSound();
    showNotification("🚨 " + data.message, "Kiểm tra hệ thống ngay!", "🚨");
  }
}

// ---
// UI UPDATE FUNCTIONS
// ---
function updateConnectionStatus(status, text) {
  elements.connectionBadge.className = "connection-badge " + status;
  elements.connectionStatus.textContent = text;
}

function updateZones(zones) {
  if (!zones) return;
  
  const zoneNames = ["Zone 1", "Zone 2", "Zone 3", "Zone 4"];
  const zoneIcons = ["🚿", "🚰", "🛁", "🧺"];
  
  zones.forEach((isWet, index) => {
    const card = elements.zonesGrid.children[index];
    if (card) {
      card.className = `zone-card ${isWet ? 'wet' : 'dry'}`;
      card.querySelector('.zone-status').textContent = isWet ? 'ƯỚT' : 'KHÔ';
      card.querySelector('.zone-status').className = `zone-status ${isWet ? 'wet' : 'dry'}`;
    }
  });
  
  const wetCount = zones.filter(z => z).length;
  elements.zonesStatus.textContent = wetCount > 0 
    ? `⚠️ ${wetCount} zone có nước!` 
    : "✓ Tất cả zone đều khô";
}

function updateLeakStatus(direct, hidden) {
  // Direct leak
  elements.directValue.textContent = direct ? "CÓ" : "Không";
  elements.directIcon.className = `status-card-icon ${direct ? 'red' : 'green'}`;
  
  // Hidden leak
  elements.hiddenValue.textContent = hidden ? "CÓ" : "Không";
  elements.hiddenIcon.className = `status-card-icon ${hidden ? 'yellow' : 'green'}`;
}

function updateValveStatus(isShut, isManual) {
  elements.valveValue.textContent = isShut ? "ĐÓNG" : "MỞ";
  elements.valveIcon.className = `status-card-icon ${isShut ? 'red' : 'green'}`;
  elements.valveMode.textContent = `Chế độ: ${isManual ? 'Thủ công' : 'Tự động'}`;
}

function updateAlertBanner(direct, hidden) {
  if (direct || hidden) {
    elements.alertBanner.classList.add("active");
    let msg = [];
    if (direct) msg.push("Rò rỉ trực tiếp");
    if (hidden) msg.push("Rò rỉ ẩn");
    elements.alertMessage.textContent = msg.join(" và ") + " - Van đã được đóng tự động!";
  } else {
    elements.alertBanner.classList.remove("active");
  }
}

function updateChart(flowPct) {
  const time = new Date().toLocaleTimeString();
  
  flowChart.data.labels.push(time);
  flowChart.data.datasets[0].data.push(flowPct);
  
  // Limit samples
  const maxSamples = state.chartSamples;
  while (flowChart.data.labels.length > maxSamples) {
    flowChart.data.labels.shift();
    flowChart.data.datasets[0].data.shift();
  }
  
  flowChart.update('none');
}

function addHistoryRow(data) {
  const row = document.createElement("tr");
  const time = new Date().toLocaleTimeString();
  const zonesStr = data.zones ? data.zones.map(z => z ? "W" : "D").join("") : "----";
  
  row.innerHTML = `
    <td>${time}</td>
    <td>${zonesStr}</td>
    <td>${data.flowPct || 0}%</td>
    <td style="color: ${data.directLeak ? 'var(--danger)' : 'var(--success)'}">${data.directLeak ? "CÓ" : "Không"}</td>
    <td style="color: ${data.hiddenLeak ? 'var(--warning)' : 'var(--success)'}">${data.hiddenLeak ? "CÓ" : "Không"}</td>
    <td style="color: ${data.relayShut ? 'var(--danger)' : 'var(--success)'}">${data.relayShut ? "ĐÓNG" : "MỞ"}</td>
  `;
  
  elements.historyBody.insertBefore(row, elements.historyBody.firstChild);
  
  // Limit rows
  while (elements.historyBody.children.length > 50) {
    elements.historyBody.removeChild(elements.historyBody.lastChild);
  }
  
  // Store in state
  state.history.unshift({ ...data, time });
  if (state.history.length > 100) state.history.pop();
}

function addEvent(type, message) {
  const iconMap = {
    info: "fa-info",
    warning: "fa-exclamation",
    danger: "fa-times",
    success: "fa-check"
  };
  
  const event = document.createElement("div");
  event.className = "event-item";
  event.innerHTML = `
    <div class="event-icon ${type}">
      <i class="fas ${iconMap[type] || 'fa-info'}"></i>
    </div>
    <div class="event-content">
      <div class="event-message">${message}</div>
      <div class="event-time">${new Date().toLocaleTimeString()}</div>
    </div>
  `;
  
  elements.eventsList.insertBefore(event, elements.eventsList.firstChild);
  
  // Limit events
  while (elements.eventsList.children.length > 20) {
    elements.eventsList.removeChild(elements.eventsList.lastChild);
  }
  
  // Store in state
  state.events.unshift({ type, message, time: new Date().toISOString() });
  if (state.events.length > 50) state.events.pop();
}

// ---
// MQTT COMMANDS
// ---
function sendCommand(type, value) {
  if (!state.connected) {
    showToast("Chưa kết nối MQTT!", "danger");
    return;
  }
  
  const cmd = {};
  cmd[type] = value;
  
  client.publish(TOPICS.COMMAND, JSON.stringify(cmd));
  client.publish(TOPICS.LEGACY_SUB, JSON.stringify(cmd)); // Legacy support
  
  addEvent("info", `Gửi lệnh: ${type} = ${value}`);
  showToast(`Đã gửi lệnh ${type}`, "success");
}

function sendTest(type) {
  sendCommand("test", type);
}

function acknowledgeAlarm() {
  sendCommand("ack", true);
  addEvent("info", "Đã tắt chuông báo động");
}

function resetSystem() {
  if (confirm("Bạn có chắc muốn reset hệ thống?")) {
    sendCommand("reset", true);
    addEvent("warning", "Đã gửi lệnh reset hệ thống");
  }
}

function saveSettings() {
  const config = {
    hiddenThreshold: parseInt(document.getElementById("cfgHiddenThreshold").value),
    hiddenConfirmMs: parseInt(document.getElementById("cfgHiddenConfirmMs").value),
    directConfirmMs: parseInt(document.getElementById("cfgDirectConfirmMs").value),
    publishInterval: parseInt(document.getElementById("cfgPublishInterval").value),
    buzzerEnabled: document.getElementById("cfgBuzzerEnabled").checked,
    autoShutoff: document.getElementById("cfgAutoShutoff").checked
  };
  
  client.publish(TOPICS.CONFIG, JSON.stringify(config));
  
  closeSettings();
  showToast("Đã gửi cấu hình mới", "success");
  addEvent("info", "Đã cập nhật cấu hình hệ thống");
}

// ---
// UI ACTIONS
// ---
function toggleTheme() {
  state.theme = state.theme === 'dark' ? 'light' : 'dark';
  document.documentElement.setAttribute('data-theme', state.theme);
  localStorage.setItem('theme', state.theme);
  
  elements.themeIcon.className = state.theme === 'dark' ? 'fas fa-moon' : 'fas fa-sun';
}

function openSettings() {
  document.getElementById("settingsModal").classList.add("active");
}

function closeSettings() {
  document.getElementById("settingsModal").classList.remove("active");
}

function clearHistory() {
  elements.historyBody.innerHTML = "";
  state.history = [];
  showToast("Đã xóa lịch sử", "info");
}

function clearEvents() {
  elements.eventsList.innerHTML = "";
  state.events = [];
  showToast("Đã xóa nhật ký", "info");
}

function exportData() {
  const data = {
    exportTime: new Date().toISOString(),
    history: state.history,
    events: state.events,
    lastData: state.lastData
  };
  
  const blob = new Blob([JSON.stringify(data, null, 2)], { type: "application/json" });
  const url = URL.createObjectURL(blob);
  
  const a = document.createElement("a");
  a.href = url;
  a.download = `water-leak-data-${new Date().toISOString().split('T')[0]}.json`;
  a.click();
  
  URL.revokeObjectURL(url);
  showToast("Đã xuất dữ liệu", "success");
}

// ---
// TOAST NOTIFICATIONS
// ---
function showToast(message, type = "info") {
  const container = document.getElementById("toastContainer");
  
  const toast = document.createElement("div");
  toast.className = `toast ${type}`;
  toast.innerHTML = `
    <i class="fas ${type === 'success' ? 'fa-check-circle' : type === 'danger' ? 'fa-exclamation-circle' : type === 'warning' ? 'fa-exclamation-triangle' : 'fa-info-circle'}"></i>
    <span>${message}</span>
  `;
  
  container.appendChild(toast);
  
  setTimeout(() => {
    toast.style.animation = "slideIn 0.3s ease reverse";
    setTimeout(() => toast.remove(), 300);
  }, 3000);
}

// ---
// UTILITY FUNCTIONS
// ---
function formatUptime(seconds) {
  const days = Math.floor(seconds / 86400);
  const hours = Math.floor((seconds % 86400) / 3600);
  const mins = Math.floor((seconds % 3600) / 60);
  const secs = seconds % 60;
  
  if (days > 0) {
    return `${days}d ${hours}h ${mins}m`;
  } else if (hours > 0) {
    return `${hours}h ${mins}m ${secs}s`;
  } else if (mins > 0) {
    return `${mins}m ${secs}s`;
  } else {
    return `${secs}s`;
  }
}

// ---
// INITIALIZATION
// ---
document.addEventListener("DOMContentLoaded", () => {
  // Apply saved theme
  document.documentElement.setAttribute('data-theme', state.theme);
  elements.themeIcon.className = state.theme === 'dark' ? 'fas fa-moon' : 'fas fa-sun';
  
  // Chart range selector
  elements.chartRange.addEventListener("change", (e) => {
    state.chartSamples = parseInt(e.target.value);
  });
  
  // Request notification permission
  requestNotificationPermission();
  
  // Close modal on outside click
  document.getElementById("settingsModal").addEventListener("click", (e) => {
    if (e.target.classList.contains("modal-overlay")) {
      closeSettings();
    }
  });
  
  // Keyboard shortcuts
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      closeSettings();
    }
  });
  
  console.log("He thong giam sat ro ri nuoc - Dashboard da san sang");
});

// Enable audio on user interaction (required by browsers)
document.addEventListener("click", () => {
  if (audioContext.state === "suspended") {
    audioContext.resume();
  }
}, { once: true });
