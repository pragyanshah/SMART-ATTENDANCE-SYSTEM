#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"ESP32_UI_EOF(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>SMART ATTENDANCE SYSTEM • ESP32 + R307S</title>
  <style>
    :root {
      --bg: #f4f7fb;
      --surface: #ffffff;
      --surface-2: #f8fafc;
      --border: #e2e8f0;
      --text: #0f172a;
      --muted: #64748b;
      --primary: #2563eb;
      --primary-hover: #1d4ed8;
      --primary-soft: rgba(37, 99, 235, 0.1);
      --green: #10b981;
      --green-soft: rgba(16, 185, 129, 0.13);
      --amber: #f59e0b;
      --amber-soft: rgba(245, 158, 11, 0.14);
      --red: #ef4444;
      --red-soft: rgba(239, 68, 68, 0.12);
      --shadow: 0 1px 3px rgba(15, 23, 42, 0.06), 0 6px 20px rgba(15, 23, 42, 0.04);
      --radius: 14px;
    }

    [data-theme="dark"] {
      --bg: #0b1120;
      --surface: #111827;
      --surface-2: #1e293b;
      --border: #263244;
      --text: #f1f5f9;
      --muted: #94a3b8;
      --primary: #3b82f6;
      --primary-hover: #60a5fa;
      --primary-soft: rgba(59, 130, 246, 0.16);
      --green: #34d399;
      --green-soft: rgba(52, 211, 153, 0.16);
      --amber: #fbbf24;
      --amber-soft: rgba(251, 191, 36, 0.16);
      --red: #f87171;
      --red-soft: rgba(248, 113, 113, 0.16);
      --shadow: 0 4px 24px rgba(0, 0, 0, 0.35);
    }

    * { box-sizing: border-box; margin: 0; padding: 0; }

    body {
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Inter, sans-serif;
      background: var(--bg);
      color: var(--text);
      line-height: 1.5;
      min-height: 100vh;
    }

    .container {
      max-width: 1240px;
      margin: 0 auto;
      padding: 20px 18px 48px;
    }

    /* Header */
    header {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 14px;
      margin-bottom: 20px;
    }

    .brand {
      display: flex;
      align-items: center;
      gap: 12px;
    }

    .brand-icon {
      width: 44px;
      height: 44px;
      border-radius: 12px;
      background: linear-gradient(135deg, var(--primary), #06b6d4);
      display: grid;
      place-items: center;
      color: #fff;
      box-shadow: 0 6px 16px rgba(37, 99, 235, 0.25);
      flex-shrink: 0;
    }

    .brand h1 { font-size: 1.25rem; font-weight: 700; letter-spacing: -0.02em; }
    .brand p { font-size: 0.82rem; color: var(--muted); }

    .header-actions {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      gap: 10px;
    }

    .pill {
      display: inline-flex;
      align-items: center;
      gap: 7px;
      padding: 7px 12px;
      border-radius: 999px;
      font-size: 0.8rem;
      font-weight: 600;
      border: 1px solid var(--border);
      background: var(--surface);
      color: var(--text);
    }

    .dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: var(--green);
      box-shadow: 0 0 0 3px var(--green-soft);
    }

    .dot.offline { background: var(--red); box-shadow: 0 0 0 3px var(--red-soft); }

    button, .btn {
      font: inherit;
      cursor: pointer;
      border: 1px solid var(--border);
      background: var(--surface);
      color: var(--text);
      border-radius: 10px;
      padding: 8px 14px;
      font-size: 0.86rem;
      font-weight: 600;
      display: inline-flex;
      align-items: center;
      justify-content: center;
      gap: 7px;
      transition: all 0.15s ease;
    }

    button:hover { background: var(--surface-2); }
    button:disabled { opacity: 0.55; cursor: not-allowed; }

    .btn-primary {
      background: var(--primary);
      border-color: var(--primary);
      color: #fff;
    }
    .btn-primary:hover { background: var(--primary-hover); border-color: var(--primary-hover); }

    .btn-success {
      background: var(--green);
      border-color: var(--green);
      color: #fff;
    }

    .btn-danger {
      color: var(--red);
      border-color: var(--border);
    }
    .btn-danger:hover { background: var(--red-soft); border-color: var(--red); }

    .btn-sm { padding: 5px 10px; font-size: 0.78rem; border-radius: 8px; }

    /* Live Scan Banner */
    .scan-banner {
      background: var(--surface);
      border: 1px solid var(--border);
      border-left: 5px solid var(--primary);
      border-radius: var(--radius);
      padding: 15px 18px;
      box-shadow: var(--shadow);
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 14px;
      margin-bottom: 18px;
      transition: border-color 0.25s ease, background 0.25s ease;
    }

    .scan-banner.present { border-left-color: var(--green); background: linear-gradient(90deg, var(--green-soft), var(--surface) 45%); }
    .scan-banner.warning { border-left-color: var(--amber); background: linear-gradient(90deg, var(--amber-soft), var(--surface) 45%); }
    .scan-banner.error { border-left-color: var(--red); background: linear-gradient(90deg, var(--red-soft), var(--surface) 45%); }

    .scan-left {
      display: flex;
      align-items: center;
      gap: 13px;
    }

    .scan-pulse {
      width: 40px;
      height: 40px;
      border-radius: 50%;
      display: grid;
      place-items: center;
      background: var(--primary-soft);
      color: var(--primary);
      flex-shrink: 0;
    }

    .scan-banner.present .scan-pulse { background: var(--green-soft); color: var(--green); }
    .scan-banner.warning .scan-pulse { background: var(--amber-soft); color: var(--amber); }

    .scan-title { font-weight: 700; font-size: 0.96rem; }
    .scan-sub { font-size: 0.82rem; color: var(--muted); }

    /* Summary Grid */
    .stats-grid {
      display: grid;
      grid-template-columns: repeat(4, minmax(0, 1fr));
      gap: 14px;
      margin-bottom: 18px;
    }

    .stat-card {
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: var(--radius);
      padding: 16px 18px;
      box-shadow: var(--shadow);
    }

    .stat-label { font-size: 0.8rem; font-weight: 600; color: var(--muted); text-transform: uppercase; letter-spacing: 0.04em; }
    .stat-value { font-size: 1.85rem; font-weight: 800; margin-top: 4px; letter-spacing: -0.02em; }
    .stat-sub { font-size: 0.78rem; color: var(--muted); margin-top: 4px; }

    .progress-track {
      height: 7px;
      background: var(--surface-2);
      border-radius: 999px;
      overflow: hidden;
      margin-top: 8px;
      border: 1px solid var(--border);
    }

    .progress-fill {
      height: 100%;
      background: linear-gradient(90deg, var(--primary), var(--green));
      width: 0%;
      transition: width 0.35s ease;
    }

    /* Main Grid */
    .main-grid {
      display: grid;
      grid-template-columns: 1fr 310px;
      gap: 16px;
      align-items: start;
    }

    .card {
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: var(--radius);
      box-shadow: var(--shadow);
      overflow: hidden;
    }

    .card-header {
      padding: 15px 18px;
      border-bottom: 1px solid var(--border);
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
    }

    .card-title { font-size: 1rem; font-weight: 700; }

    .toolbar {
      padding: 12px 18px;
      background: var(--surface-2);
      border-bottom: 1px solid var(--border);
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      gap: 10px;
    }

    input[type="text"], input[type="number"], input[type="date"], select {
      font: inherit;
      font-size: 0.85rem;
      padding: 8px 11px;
      border-radius: 9px;
      border: 1px solid var(--border);
      background: var(--surface);
      color: var(--text);
      outline: none;
    }

    input:focus, select:focus { border-color: var(--primary); }

    .search-input { flex: 1; min-width: 190px; }

    .filter-tabs {
      display: inline-flex;
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: 9px;
      padding: 2px;
    }

    .filter-tab {
      border: none;
      background: transparent;
      padding: 5px 11px;
      font-size: 0.8rem;
      border-radius: 7px;
      color: var(--muted);
    }

    .filter-tab.active {
      background: var(--primary);
      color: #fff;
    }

    /* Table */
    .table-wrap { overflow-x: auto; }

    table {
      width: 100%;
      border-collapse: collapse;
      font-size: 0.87rem;
    }

    th, td {
      text-align: left;
      padding: 12px 16px;
      border-bottom: 1px solid var(--border);
      white-space: nowrap;
    }

    th {
      font-size: 0.76rem;
      text-transform: uppercase;
      letter-spacing: 0.04em;
      color: var(--muted);
      background: var(--surface-2);
      font-weight: 700;
    }

    tr:last-child td { border-bottom: none; }
    tr.flash-row { animation: rowFlash 1.4s ease; }

    @keyframes rowFlash {
      0% { background: var(--green-soft); }
      100% { background: transparent; }
    }

    .badge {
      display: inline-flex;
      align-items: center;
      gap: 5px;
      padding: 3px 10px;
      border-radius: 999px;
      font-size: 0.76rem;
      font-weight: 700;
    }

    .badge-present { background: var(--green-soft); color: var(--green); }
    .badge-absent { background: var(--surface-2); color: var(--muted); border: 1px solid var(--border); }
    .badge-id { background: var(--primary-soft); color: var(--primary); font-family: ui-monospace, monospace; }

    .empty-state {
      padding: 36px 20px;
      text-align: center;
      color: var(--muted);
      font-size: 0.9rem;
    }

    /* Activity Feed */
    .feed-list {
      max-height: 460px;
      overflow-y: auto;
      padding: 10px 14px;
      display: flex;
      flex-direction: column;
      gap: 10px;
    }

    .feed-item {
      padding: 10px 12px;
      border-radius: 10px;
      background: var(--surface-2);
      border: 1px solid var(--border);
      font-size: 0.82rem;
    }

    .feed-item.present { border-left: 3px solid var(--green); }
    .feed-item.enroll { border-left: 3px solid var(--primary); }
    .feed-item.warn { border-left: 3px solid var(--amber); }

    .feed-time { font-size: 0.74rem; color: var(--muted); margin-top: 2px; }

    /* Modal */
    .modal-backdrop {
      position: fixed;
      inset: 0;
      background: rgba(15, 23, 42, 0.58);
      backdrop-filter: blur(3px);
      display: none;
      align-items: center;
      justify-content: center;
      padding: 16px;
      z-index: 100;
    }

    .modal-backdrop.open { display: flex; }

    .modal {
      width: 100%;
      max-width: 480px;
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: 16px;
      box-shadow: 0 24px 60px rgba(0, 0, 0, 0.25);
      overflow: hidden;
    }

    .modal-head {
      padding: 16px 20px;
      border-bottom: 1px solid var(--border);
      display: flex;
      align-items: center;
      justify-content: space-between;
    }

    .modal-body { padding: 18px 20px; }

    .form-group { margin-bottom: 14px; }
    .form-group label { display: block; font-size: 0.8rem; font-weight: 600; margin-bottom: 5px; color: var(--muted); }
    .form-group input { width: 100%; }

    .form-row {
      display: grid;
      grid-template-columns: 1fr 120px;
      gap: 10px;
    }

    .steps-box {
      display: flex;
      flex-direction: column;
      gap: 10px;
      margin: 14px 0;
    }

    .step-item {
      display: flex;
      align-items: center;
      gap: 11px;
      padding: 10px 12px;
      border-radius: 10px;
      border: 1px solid var(--border);
      background: var(--surface-2);
      font-size: 0.85rem;
      color: var(--muted);
    }

    .step-item.active {
      border-color: var(--primary);
      background: var(--primary-soft);
      color: var(--text);
      font-weight: 600;
    }

    .step-item.done {
      border-color: var(--green);
      background: var(--green-soft);
      color: var(--text);
    }

    .step-item.fail {
      border-color: var(--red);
      background: var(--red-soft);
      color: var(--red);
    }

    .step-num {
      width: 24px;
      height: 24px;
      border-radius: 50%;
      display: grid;
      place-items: center;
      font-size: 0.76rem;
      font-weight: 700;
      border: 1px solid currentColor;
      flex-shrink: 0;
    }

    .modal-foot {
      padding: 14px 20px;
      border-top: 1px solid var(--border);
      display: flex;
      justify-content: flex-end;
      gap: 10px;
    }

    .error-msg {
      color: var(--red);
      font-size: 0.82rem;
      margin-top: 8px;
      font-weight: 600;
    }

    @media (max-width: 960px) {
      .stats-grid { grid-template-columns: repeat(2, minmax(0, 1fr)); }
      .main-grid { grid-template-columns: 1fr; }
    }

    @media (max-width: 520px) {
      .stats-grid { grid-template-columns: 1fr; }
      .form-row { grid-template-columns: 1fr; }
    }
  </style>
</head>
<body>
  <div class="container">
    <header>
      <div class="brand">
        <div class="brand-icon" aria-hidden="true">
          <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
            <path d="M12 10a2 2 0 0 0-2 2c0 1.02-.1 2.51-.26 4"/>
            <path d="M14 13.12c0 2.38 0 6.38-1 8.88"/>
            <path d="M17.29 21.02c.12-.6.43-2.3.5-3.02"/>
            <path d="M2 12a10 10 0 0 1 18-6"/>
            <path d="M2 16h.01"/>
            <path d="M21.8 16c.2-2 .131-5.354 0-6"/>
            <path d="M5 19.5C5.5 18 6 15 6 12a6 6 0 0 1 .34-2"/>
            <path d="M8.65 22c.21-.66.45-1.32.57-2"/>
            <path d="M9 6.8a6 6 0 0 1 9 5.2v2"/>
          </svg>
        </div>
        <div>
          <h1>SMART ATTENDANCE SYSTEM</h1>
          <p>ESP32 + R307S Biometric Attendance • Local Wi-Fi &amp; Google Sheets</p>
        </div>
      </div>

      <div class="header-actions">
        <span class="pill" id="connPill">
          <span class="dot" id="connDot"></span>
          <span id="connText">Connecting...</span>
        </span>
        <span class="pill" id="sensorPill">R307S: Checking...</span>
        <button id="connectIpBtn" type="button" title="Set custom ESP32 IP when viewing outside ESP32">ESP32 IP</button>
        <button id="themeBtn" type="button" title="Toggle Dark/Light Theme">Theme</button>
        <button id="openEnrollBtn" class="btn-primary" type="button">+ Enroll Student</button>
      </div>
    </header>

    <!-- Live Scan Notification Strip -->
    <section class="scan-banner" id="scanBanner">
      <div class="scan-left">
        <div class="scan-pulse">
          <svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
            <path d="M12 11c0 3.517-1.009 6.799-2.753 9.571m-3.44-2.04l.054-.09A13.916 13.916 0 0 0 8 11a4 4 0 1 1 8 0c0 1.017-.07 2.019-.203 3m-2.118 6.844A21.88 21.88 0 0 0 15.171 17m3.839 1.132c.645-2.266.99-4.659.99-7.132A8 8 0 0 0 8 4.07M3 15.364c.64-1.319 1-2.8 1-4.364 0-1.457.39-2.823 1.07-4"/>
          </svg>
        </div>
        <div>
          <div class="scan-title" id="scanTitle">Waiting for fingerprint scan...</div>
          <div class="scan-sub" id="scanSub">Students can touch the R307S sensor anytime to mark Present.</div>
        </div>
      </div>
    </section>

    <!-- Summary Cards -->
    <section class="stats-grid">
      <div class="stat-card">
        <div class="stat-label">Registered Students</div>
        <div class="stat-value" id="statTotal">0</div>
        <div class="stat-sub">Stored in R307S &amp; Flash</div>
      </div>
      <div class="stat-card">
        <div class="stat-label">Present</div>
        <div class="stat-value" style="color: var(--green);" id="statPresent">0</div>
        <div class="stat-sub" id="statDateLabel">Selected date</div>
      </div>
      <div class="stat-card">
        <div class="stat-label">Absent</div>
        <div class="stat-value" style="color: var(--amber);" id="statAbsent">0</div>
        <div class="stat-sub">Not yet scanned</div>
      </div>
      <div class="stat-card">
        <div class="stat-label">Attendance Rate</div>
        <div class="stat-value" id="statRate">0%</div>
        <div class="progress-track"><div class="progress-fill" id="statBar"></div></div>
      </div>
    </section>

    <!-- Main Content -->
    <div class="main-grid">
      <section class="card">
        <div class="card-header">
          <div>
            <div class="card-title">Student Attendance Roster</div>
          </div>
          <div style="display:flex; gap:8px; flex-wrap:wrap;">
            <button type="button" id="exportCsvBtn">Export CSV</button>
            <button type="button" class="btn-danger" id="clearDayBtn">Reset Date</button>
          </div>
        </div>

        <div class="toolbar">
          <input type="text" id="searchInput" class="search-input" placeholder="Search by Name, Roll No, or Dept..." />
          <input type="date" id="dateInput" />
          <div class="filter-tabs" role="tablist">
            <button type="button" class="filter-tab active" data-filter="all">All</button>
            <button type="button" class="filter-tab" data-filter="Present">Present</button>
            <button type="button" class="filter-tab" data-filter="Absent">Absent</button>
          </div>
        </div>

        <div class="table-wrap">
          <table>
            <thead>
              <tr>
                <th>Finger ID</th>
                <th>Roll No</th>
                <th>Student Name</th>
                <th>Dept</th>
                <th>Status</th>
                <th>Check-in Time</th>
                <th>Actions</th>
              </tr>
            </thead>
            <tbody id="rosterBody"></tbody>
          </table>
        </div>
      </section>

      <aside class="card">
        <div class="card-header">
          <div class="card-title">Live Scan Activity</div>
          <button type="button" class="btn-sm" id="clearFeedBtn">Clear</button>
        </div>
        <div class="feed-list" id="feedList">
          <div class="empty-state">No scans yet in this session.</div>
        </div>
      </aside>
    </div>
  </div>

  <!-- Enroll Student Modal -->
  <div class="modal-backdrop" id="enrollModal">
    <div class="modal" role="dialog" aria-modal="true" aria-labelledby="enrollModalTitle">
      <div class="modal-head">
        <strong id="enrollModalTitle">Register &amp; Enroll Student Fingerprint</strong>
        <button type="button" class="btn-sm" id="closeEnrollBtn">&times;</button>
      </div>
      <div class="modal-body">
        <div id="enrollFormWrap">
          <div class="form-group">
            <label for="stuName">Student Full Name *</label>
            <input type="text" id="stuName" placeholder="e.g. Aarav Patel" maxlength="40" />
          </div>
          <div class="form-row">
            <div class="form-group">
              <label for="stuRoll">Roll No / Enrollment ID *</label>
              <input type="text" id="stuRoll" placeholder="e.g. 24CS015" maxlength="24" />
            </div>
            <div class="form-group">
              <label for="stuFingerId">Finger ID (0 = Auto)</label>
              <input type="number" id="stuFingerId" min="0" max="200" value="0" />
            </div>
          </div>
          <div class="form-group">
            <label for="stuDept">Department / Class</label>
            <input type="text" id="stuDept" placeholder="e.g. Computer Engineering" maxlength="24" />
          </div>
          <div class="error-msg" id="enrollFormErr"></div>
        </div>

        <div id="enrollWizardWrap" style="display:none;">
          <p style="font-size:0.86rem; color:var(--muted);">
            Enrolling <strong id="wizStudentLabel"></strong> on Finger ID <strong id="wizIdLabel"></strong>
          </p>
          <div class="steps-box">
            <div class="step-item" id="wizStep1"><span class="step-num">1</span><span>Place finger firmly on the R307S sensor</span></div>
            <div class="step-item" id="wizStep2"><span class="step-num">2</span><span>First scan captured — lift your finger</span></div>
            <div class="step-item" id="wizStep3"><span class="step-num">3</span><span>Place the SAME finger again to confirm</span></div>
            <div class="step-item" id="wizStep4"><span class="step-num">4</span><span>Fingerprint template saved &amp; student active</span></div>
          </div>
          <div id="wizStatusMsg" style="font-size:0.86rem; font-weight:600;"></div>
        </div>
      </div>
      <div class="modal-foot">
        <button type="button" id="cancelEnrollBtn">Cancel</button>
        <button type="button" class="btn-primary" id="startEnrollBtn">Start Fingerprint Scan</button>
      </div>
    </div>
  </div>

  <!-- Connect ESP32 IP Modal -->
  <div class="modal-backdrop" id="ipModal">
    <div class="modal" role="dialog" aria-modal="true">
      <div class="modal-head">
        <strong>Connect to ESP32 Device</strong>
        <button type="button" class="btn-sm" id="closeIpBtn">&times;</button>
      </div>
      <div class="modal-body">
        <div class="form-group">
          <label for="espIpInput">ESP32 Base URL (leave empty when opened directly from ESP32)</label>
          <input type="text" id="espIpInput" placeholder="e.g. http://192.168.1.42 or http://192.168.4.1" />
        </div>
        <p style="font-size:0.8rem; color:var(--muted);">
          When opened directly from the ESP32 IP, it connects automatically. Use this setting only if you opened <code>dashboard/index.html</code> from another host.
        </p>
      </div>
      <div class="modal-foot">
        <button type="button" id="clearIpBtn">Use Current Host</button>
        <button type="button" class="btn-primary" id="saveIpBtn">Connect</button>
      </div>
    </div>
  </div>

  <script>
    (function () {
      const STORAGE_THEME = "bioattend_theme";
      const STORAGE_BASE = "bioattend_esp32_base";

      const todayStr = () => {
        const d = new Date();
        const off = d.getTimezoneOffset();
        const local = new Date(d.getTime() - off * 60000);
        return local.toISOString().slice(0, 10);
      };

      const nowTimeStr = () => new Date().toTimeString().slice(0, 8);

      const el = (id) => document.getElementById(id);

      const state = {
        apiBase: "",  // "" when hosted on ESP32; "http://x.x.x.x" if configured
        selectedDate: todayStr(),
        filterStatus: "all",
        search: "",
        students: [],
        lastEventId: 0,
        feed: [],
        enrolling: false,
        enrollSessionId: 0,
        flashFingerId: null,
        timeSynced: false,
        pollTimer: null
      };

      // ---------------- Theme ----------------
      const applyTheme = (t) => {
        document.documentElement.setAttribute("data-theme", t);
        localStorage.setItem(STORAGE_THEME, t);
      };
      applyTheme(localStorage.getItem(STORAGE_THEME) || "light");
      el("themeBtn").onclick = () => {
        const cur = document.documentElement.getAttribute("data-theme");
        applyTheme(cur === "dark" ? "light" : "dark");
      };

      function loadApiBase() {
        const savedBase = localStorage.getItem(STORAGE_BASE) || "";
        state.apiBase = savedBase.replace(/\/+$/, "");
      }

      function setConnectionBadge(kind, text, sensorText) {
        const dot = el("connDot");
        dot.className = "dot" + (kind === "offline" ? " offline" : "");
        el("connText").textContent = text;
        el("sensorPill").textContent = sensorText;
      }

      // ---------------- Rendering ----------------
      function escapeHtml(str) {
        return String(str || "")
          .replace(/&/g, "&amp;")
          .replace(/</g, "&lt;")
          .replace(/>/g, "&gt;")
          .replace(/"/g, "&quot;");
      }

      function renderSummary() {
        const total = state.students.length;
        const present = state.students.filter((s) => s.status === "Present").length;
        const absent = total - present;
        const rate = total ? Math.round((present / total) * 100) : 0;

        el("statTotal").textContent = total;
        el("statPresent").textContent = present;
        el("statAbsent").textContent = absent;
        el("statRate").textContent = rate + "%";
        el("statBar").style.width = rate + "%";
        el("statDateLabel").textContent = state.selectedDate === todayStr()
          ? "Today (" + state.selectedDate + ")"
          : state.selectedDate;
      }

      function renderTable() {
        const tbody = el("rosterBody");
        const q = state.search.trim().toLowerCase();
        const filtered = state.students.filter((s) => {
          if (state.filterStatus !== "all" && s.status !== state.filterStatus) return false;
          if (!q) return true;
          return (
            s.name.toLowerCase().includes(q) ||
            s.rollNo.toLowerCase().includes(q) ||
            (s.department || "").toLowerCase().includes(q) ||
            String(s.fingerId) === q
          );
        });

        if (!filtered.length) {
          tbody.innerHTML = `<tr><td colspan="7" class="empty-state">No matching students found. Click <strong>+ Enroll Student</strong> to register a fingerprint.</td></tr>`;
          return;
        }

        tbody.innerHTML = filtered.map((s) => {
          const isPresent = s.status === "Present";
          const flash = state.flashFingerId === s.fingerId ? "flash-row" : "";
          const badge = isPresent
            ? '<span class="badge badge-present">&#10003; Present</span>'
            : '<span class="badge badge-absent">Absent</span>';
          const toggleBtn = isPresent
            ? `<button type="button" class="btn-sm" data-action="mark-absent" data-id="${s.fingerId}">Unmark</button>`
            : `<button type="button" class="btn-sm" data-action="mark-present" data-id="${s.fingerId}">Mark Present</button>`;

          return `
            <tr class="${flash}">
              <td><span class="badge badge-id">#${String(s.fingerId).padStart(2, "0")}</span></td>
              <td><strong>${escapeHtml(s.rollNo)}</strong></td>
              <td>${escapeHtml(s.name)}</td>
              <td>${escapeHtml(s.department || "—")}</td>
              <td>${badge}</td>
              <td>${escapeHtml(s.checkInTime || "—")}</td>
              <td>
                <div style="display:flex; gap:6px;">
                  ${toggleBtn}
                  <button type="button" class="btn-sm btn-danger" data-action="delete" data-id="${s.fingerId}">Delete</button>
                </div>
              </td>
            </tr>
          `;
        }).join("");
      }

      function addFeedItem(kind, title, timeText) {
        state.feed.unshift({ kind, title, timeText });
        if (state.feed.length > 30) state.feed.pop();
        const box = el("feedList");
        box.innerHTML = state.feed.map((f) => `
          <div class="feed-item ${f.kind}">
            <div>${escapeHtml(f.title)}</div>
            <div class="feed-time">${escapeHtml(f.timeText)}</div>
          </div>
        `).join("");
      }

      function showBanner(type, title, sub) {
        const b = el("scanBanner");
        b.className = "scan-banner" + (type ? " " + type : "");
        el("scanTitle").textContent = title;
        el("scanSub").textContent = sub;
      }

      function renderAll() {
        renderSummary();
        renderTable();
      }

      // ---------------- API / Data Refresh ----------------
      async function syncClockIfNeeded() {
        if (state.timeSynced) return;
        try {
          const body = new URLSearchParams({
            date: todayStr(),
            time: nowTimeStr(),
            epoch: String(Math.floor(Date.now() / 1000))
          });
          const res = await fetch(state.apiBase + "/api/time", { method: "POST", body });
          if (res.ok) state.timeSynced = true;
        } catch (_) {}
      }

      async function fetchState() {
        try {
          await syncClockIfNeeded();
          const res = await fetch(`${state.apiBase}/api/state?date=${encodeURIComponent(state.selectedDate)}`);
          if (!res.ok) throw new Error("HTTP " + res.status);
          const data = await res.json();

          state.students = data.students || [];
          const s = data.sensor || {};
          setConnectionBadge(
            "live",
            `ESP32 Live (${s.ip || location.host || "Connected"})`,
            (s.connected ? `R307S: ${s.templateCount}/${s.capacity} (Lv ${s.securityLevel})` : "R307S: Disconnected") +
              (s.googleSheets ? " • Sheets ON" : "")
          );

          if (data.lastEvent && data.lastEvent.id && data.lastEvent.id !== state.lastEventId) {
            state.lastEventId = data.lastEvent.id;
            const ev = data.lastEvent;
            if (ev.type === "present") {
              state.flashFingerId = ev.fingerId;
              setTimeout(() => { state.flashFingerId = null; }, 1500);
              showBanner("present", `${ev.name} (${ev.rollNo}) marked Present!`, `Finger #${ev.fingerId} • Confidence ${ev.confidence} • Time ${ev.time}`);
              addFeedItem("present", `${ev.name} (${ev.rollNo}) marked Present`, `${ev.time} • Conf ${ev.confidence}`);
            } else if (ev.type === "already_present") {
              showBanner("present", `${ev.name} (${ev.rollNo}) already Present today`, `First scanned earlier • Finger #${ev.fingerId} • ${ev.time}`);
            } else if (ev.type === "unknown") {
              showBanner("warning", "Unregistered fingerprint detected", "Ask the student to register using + Enroll Student.");
              addFeedItem("warn", "Unknown fingerprint scanned", ev.time || nowTimeStr());
            } else if (ev.type === "enroll_success") {
              showBanner("present", ev.message, "Student can now touch the sensor to mark attendance.");
              addFeedItem("enroll", ev.message, ev.time || nowTimeStr());
            } else if (ev.type === "error") {
              showBanner("error", "Sensor communication issue", ev.message);
            }
          }

          if (state.enrolling && data.enroll && data.enroll.sessionId === state.enrollSessionId) {
            updateWizardUI(data.enroll);
          }

          renderAll();
        } catch (err) {
          setConnectionBadge("offline", "ESP32 Unreachable", "Check Wi-Fi / IP");
          renderAll();
        }
      }

      // ---------------- Enrollment Flow ----------------
      function setWizardStep(stepNum, stateName, msg) {
        const ids = ["wizStep1", "wizStep2", "wizStep3", "wizStep4"];
        ids.forEach((id, idx) => {
          const item = el(id);
          const n = idx + 1;
          item.className = "step-item";
          if (stateName === "error" && n === stepNum) item.classList.add("fail");
          else if (stateName === "success" || n < stepNum) item.classList.add("done");
          else if (n === stepNum) item.classList.add("active");
        });
        el("wizStatusMsg").textContent = msg || "";
      }

      function updateWizardUI(enroll) {
        const s = enroll.state;
        if (s === "waiting_finger_1") {
          setWizardStep(1, "active", enroll.message || "Waiting for first finger placement...");
        } else if (s === "waiting_remove") {
          setWizardStep(2, "active", enroll.message || "Lift finger off the sensor...");
        } else if (s === "waiting_finger_2") {
          setWizardStep(3, "active", enroll.message || "Place the SAME finger again...");
        } else if (s === "success") {
          setWizardStep(4, "success", enroll.message || "Enrollment complete!");
          el("cancelEnrollBtn").textContent = "Done";
          state.enrolling = false;
          fetchState();
        } else if (s === "error") {
          setWizardStep(enroll.step || 1, "error", enroll.message || "Enrollment failed.");
          el("startEnrollBtn").style.display = "inline-flex";
          el("startEnrollBtn").textContent = "Retry";
          el("startEnrollBtn").disabled = false;
          state.enrolling = false;
        }
      }

      function openEnrollModal() {
        el("enrollFormErr").textContent = "";
        el("enrollFormWrap").style.display = "block";
        el("enrollWizardWrap").style.display = "none";
        el("startEnrollBtn").style.display = "inline-flex";
        el("startEnrollBtn").textContent = "Start Fingerprint Scan";
        el("startEnrollBtn").disabled = false;
        el("cancelEnrollBtn").textContent = "Cancel";
        el("stuName").value = "";
        el("stuRoll").value = "";
        el("stuDept").value = "";
        el("stuFingerId").value = "0";
        el("enrollModal").classList.add("open");
        el("stuName").focus();
      }

      async function closeEnrollModal() {
        if (state.enrolling) {
          try { await fetch(state.apiBase + "/api/enroll/cancel", { method: "POST" }); } catch (_) {}
        }
        state.enrolling = false;
        el("enrollModal").classList.remove("open");
      }

      async function startEnrollment() {
        const name = el("stuName").value.trim();
        const rollNo = el("stuRoll").value.trim();
        const department = el("stuDept").value.trim();
        const fingerId = parseInt(el("stuFingerId").value || "0", 10);

        if (!name || !rollNo) {
          el("enrollFormErr").textContent = "Please enter both Student Name and Roll No.";
          return;
        }
        el("enrollFormErr").textContent = "";

        el("startEnrollBtn").disabled = true;
        try {
          const body = new URLSearchParams({ name, rollNo, department, fingerId: String(fingerId) });
          const res = await fetch(state.apiBase + "/api/enroll/start", { method: "POST", body });
          const data = await res.json();
          if (!res.ok || !data.ok) {
            el("enrollFormErr").textContent = data.error || "Could not start enrollment.";
            el("startEnrollBtn").disabled = false;
            return;
          }
          el("enrollFormWrap").style.display = "none";
          el("enrollWizardWrap").style.display = "block";
          el("startEnrollBtn").style.display = "none";
          el("wizStudentLabel").textContent = `${name} (${rollNo})`;
          el("wizIdLabel").textContent = `#${data.fingerId}`;
          state.enrollSessionId = data.sessionId || 0;
          state.enrolling = true;
          setWizardStep(1, "active", "Place student's finger on the R307S sensor...");
        } catch (err) {
          el("enrollFormErr").textContent = "ESP32 connection failed.";
          el("startEnrollBtn").disabled = false;
        }
      }

      // ---------------- Student & Attendance Actions ----------------
      async function markStudent(fingerId, status) {
        const body = new URLSearchParams({
          fingerId: String(fingerId),
          date: state.selectedDate,
          status
        });
        await fetch(state.apiBase + "/api/attendance/mark", { method: "POST", body });
        fetchState();
      }

      async function deleteStudent(fingerId) {
        const st = state.students.find((x) => x.fingerId === fingerId);
        if (!confirm(`Delete ${st ? st.name : "ID #" + fingerId} and erase fingerprint #${fingerId}?`)) return;

        const body = new URLSearchParams({ fingerId: String(fingerId) });
        await fetch(state.apiBase + "/api/students/delete", { method: "POST", body });
        fetchState();
      }

      async function resetSelectedDate() {
        if (!confirm(`Reset all attendance marks for ${state.selectedDate}?`)) return;
        const body = new URLSearchParams({ scope: "date", date: state.selectedDate });
        await fetch(state.apiBase + "/api/database/reset", { method: "POST", body });
        fetchState();
      }

      function exportCsv() {
        const rows = [["Date", "Finger ID", "Roll No", "Student Name", "Department", "Status", "Check-in Time"]];
        state.students.forEach((s) => {
          rows.push([
            state.selectedDate,
            s.fingerId,
            s.rollNo,
            s.name,
            s.department || "",
            s.status,
            s.checkInTime || ""
          ]);
        });
        const csv = "\uFEFF" + rows.map((r) => r.map((v) => `"${String(v).replace(/"/g, '""')}"`).join(",")).join("\r\n");
        const blob = new Blob([csv], { type: "text/csv;charset=utf-8;" });
        const url = URL.createObjectURL(blob);
        const a = document.createElement("a");
        a.href = url;
        a.download = `attendance_${state.selectedDate}.csv`;
        a.click();
        URL.revokeObjectURL(url);
      }

      // ---------------- Event Listeners ----------------
      el("openEnrollBtn").onclick = openEnrollModal;
      el("closeEnrollBtn").onclick = closeEnrollModal;
      el("cancelEnrollBtn").onclick = closeEnrollModal;
      el("startEnrollBtn").onclick = startEnrollment;

      el("searchInput").oninput = (e) => {
        state.search = e.target.value;
        renderTable();
      };

      el("dateInput").value = state.selectedDate;
      el("dateInput").onchange = (e) => {
        state.selectedDate = e.target.value || todayStr();
        fetchState();
      };

      document.querySelectorAll(".filter-tab").forEach((btn) => {
        btn.onclick = () => {
          document.querySelectorAll(".filter-tab").forEach((b) => b.classList.remove("active"));
          btn.classList.add("active");
          state.filterStatus = btn.dataset.filter;
          renderTable();
        };
      });

      el("rosterBody").onclick = (e) => {
        const btn = e.target.closest("button[data-action]");
        if (!btn) return;
        const id = parseInt(btn.dataset.id, 10);
        const action = btn.dataset.action;
        if (action === "mark-present") markStudent(id, "Present");
        else if (action === "mark-absent") markStudent(id, "Absent");
        else if (action === "delete") deleteStudent(id);
      };

      el("exportCsvBtn").onclick = exportCsv;
      el("clearDayBtn").onclick = resetSelectedDate;
      el("clearFeedBtn").onclick = () => {
        state.feed = [];
        el("feedList").innerHTML = '<div class="empty-state">Activity log cleared.</div>';
      };

      // ESP32 IP Modal
      el("connectIpBtn").onclick = () => {
        el("espIpInput").value = state.apiBase;
        el("ipModal").classList.add("open");
      };
      el("closeIpBtn").onclick = () => el("ipModal").classList.remove("open");
      el("clearIpBtn").onclick = () => {
        localStorage.removeItem(STORAGE_BASE);
        state.apiBase = "";
        state.timeSynced = false;
        el("ipModal").classList.remove("open");
        fetchState();
      };
      el("saveIpBtn").onclick = () => {
        const raw = el("espIpInput").value.trim().replace(/\/+$/, "");
        if (!raw) {
          el("clearIpBtn").click();
          return;
        }
        const normalized = /^https?:\/\//i.test(raw) ? raw : "http://" + raw;
        localStorage.setItem(STORAGE_BASE, normalized);
        state.apiBase = normalized;
        state.timeSynced = false;
        el("ipModal").classList.remove("open");
        fetchState();
      };

      // ---------------- Boot ----------------
      loadApiBase();
      fetchState();
      state.pollTimer = setInterval(fetchState, 650);
    })();
  </script>
</body>
</html>

)ESP32_UI_EOF";
