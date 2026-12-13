#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>
#include <Adafruit_Fingerprint.h>
#include <time.h>
#include <vector>

#include "config.h"
#include "types.h"
#include "web_ui.h"

// =============================================================================
// Hardware & Server Instances
// =============================================================================
HardwareSerial sensorSerial(2);
Adafruit_Fingerprint finger(&sensorSerial);
WebServer server(80);

// =============================================================================
// Global State
// =============================================================================
std::vector<Student> students;
std::vector<AttendanceMark> todayMarks;

OperatingMode opMode = MODE_ATTENDANCE;
EnrollStepState enrollStep = ENROLL_IDLE;
uint32_t enrollSessionId = 0;
Student enrollTarget;
String enrollMessage = "";
unsigned long enrollStepStartedMs = 0;

bool sensorConnected = false;
uint16_t sensorCapacity = 127;
uint16_t sensorTemplateCount = 0;
uint8_t sensorSecurityLevel = FINGER_SECURITY_LEVEL;

bool fingerCleared = true;
unsigned long lastPollMs = 0;

// Clock tracking (NTP or Browser Sync, timezone-independent civil calendar math)
bool clockSynced = false;
int64_t baseWallEpoch = 0;
unsigned long clockSyncMillis = 0;
String cachedTodayDate = "1970-01-01";

// Live Scan Event Notification
uint32_t lastEventId = 0;
String lastEventType = "";
String lastEventMessage = "";
uint16_t lastEventFingerId = 0;
String lastEventRoll = "";
String lastEventName = "";
String lastEventTime = "";
uint16_t lastEventConf = 0;

String activeWifiMode = "AP";
String activeIp = "192.168.4.1";

// =============================================================================
// Helpers: String, JSON, Time
// =============================================================================
String sanitizeField(String s) {
  s.trim();
  s.replace("|", " ");
  s.replace(",", " ");
  s.replace("\r", " ");
  s.replace("\n", " ");
  s.replace("\"", "'");
  return s;
}

String jsonEscape(const String& input) {
  String out;
  out.reserve(input.length() + 8);
  for (size_t i = 0; i < input.length(); i++) {
    char c = input.charAt(i);
    if (c == '"') out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (c == '\t') out += "\\t";
    else out += c;
  }
  return out;
}

int64_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097LL + (int64_t)doe - 719468LL;
}

void civilFromDays(int64_t z, int& y, int& m, int& d) {
  z += 719468LL;
  int64_t era = (z >= 0 ? z : z - 146096LL) / 146097LL;
  unsigned doe = (unsigned)(z - era * 146097LL);
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  y = (int)yoe + (int)(era * 400);
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  unsigned mp = (5 * doy + 2) / 153;
  d = (int)(doy - (153 * mp + 2) / 5 + 1);
  m = (int)(mp + (mp < 10 ? 3 : -9));
  y += (m <= 2);
}

void setClockFromYmdHms(int yr, int mo, int dy, int hr, int mn, int sc) {
  int64_t days = daysFromCivil(yr, mo, dy);
  baseWallEpoch = days * 86400LL + (int64_t)hr * 3600LL + (int64_t)mn * 60LL + (int64_t)sc;
  clockSyncMillis = millis();
  clockSynced = true;
}

void getCurrentDateTime(String& outDate, String& outTime) {
  if (!clockSynced) {
    outDate = "1970-01-01";
    unsigned long s = millis() / 1000;
    char buf[16];
    snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", (s / 3600) % 24, (s / 60) % 60, s % 60);
    outTime = String(buf);
    return;
  }
  int64_t nowEpoch = baseWallEpoch + (int64_t)((millis() - clockSyncMillis) / 1000UL);
  int64_t days = nowEpoch / 86400LL;
  int64_t rem = nowEpoch % 86400LL;
  if (rem < 0) { rem += 86400LL; days -= 1; }
  int yr, mo, dy;
  civilFromDays(days, yr, mo, dy);
  int hr = (int)(rem / 3600LL);
  int mn = (int)((rem % 3600LL) / 60LL);
  int sc = (int)(rem % 60LL);
  char dBuf[16];
  char tBuf[16];
  snprintf(dBuf, sizeof(dBuf), "%04d-%02d-%02d", yr, mo, dy);
  snprintf(tBuf, sizeof(tBuf), "%02d:%02d:%02d", hr, mn, sc);
  outDate = String(dBuf);
  outTime = String(tBuf);
}

void emitEvent(const String& type, const String& msg, uint16_t fid = 0, const String& roll = "", const String& name = "", uint16_t conf = 0) {
  lastEventId++;
  lastEventType = type;
  lastEventMessage = msg;
  lastEventFingerId = fid;
  lastEventRoll = roll;
  lastEventName = name;
  lastEventConf = conf;
  String d;
  getCurrentDateTime(d, lastEventTime);
}

String fingerprintErrorText(uint8_t code) {
  switch (code) {
    case FINGERPRINT_PACKETRECIEVEERR: return "Communication error with R307S sensor.";
    case FINGERPRINT_IMAGEFAIL:        return "Image capture failed; clean sensor window.";
    case FINGERPRINT_IMAGEMESS:        return "Unclear fingerprint image; press flatter.";
    case FINGERPRINT_FEATUREFAIL:      return "Could not extract fingerprint features.";
    case FINGERPRINT_INVALIDIMAGE:     return "Invalid fingerprint image.";
    case FINGERPRINT_ENROLLMISMATCH:   return "Two scans did not match; try again.";
    case FINGERPRINT_BADLOCATION:      return "Invalid fingerprint storage ID.";
    case FINGERPRINT_FLASHERR:         return "Sensor flash write error.";
    case FINGERPRINT_NOTFOUND:         return "No matching fingerprint found.";
    case FINGERPRINT_BADPACKET:        return "Bad packet; check TX/RX wiring and baud rate.";
    default:                           return "Sensor error code " + String(code);
  }
}

// =============================================================================
// Optional Google Sheets Sync (Apps Script Webhook)
// =============================================================================
bool isGoogleSheetsEnabled() {
  return strlen(GOOGLE_SCRIPT_URL) > 0;
}

void syncToGoogleSheets(const String& dateStr, const Student& s, const String& timeStr, uint16_t conf, const String& status) {
  if (!isGoogleSheetsEnabled() || WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure(); // Apps Script uses rotating Google root CAs

  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(4500);

  if (!http.begin(client, GOOGLE_SCRIPT_URL)) {
    Serial.println("[GSHEETS] Failed to initialize HTTPS connection.");
    return;
  }

  http.addHeader("Content-Type", "application/json");
  String payload = "{";
  payload += "\"date\":\"" + jsonEscape(dateStr) + "\",";
  payload += "\"fingerId\":" + String(s.fingerId) + ",";
  payload += "\"rollNo\":\"" + jsonEscape(s.rollNo) + "\",";
  payload += "\"name\":\"" + jsonEscape(s.name) + "\",";
  payload += "\"department\":\"" + jsonEscape(s.department) + "\",";
  payload += "\"time\":\"" + jsonEscape(timeStr) + "\",";
  payload += "\"confidence\":" + String(conf) + ",";
  payload += "\"status\":\"" + jsonEscape(status) + "\"";
  payload += "}";

  int code = http.POST(payload);
  Serial.printf("[GSHEETS] POST status: %d\n", code);
  http.end();
}

// =============================================================================
// LittleFS Storage: Students & Attendance CSV
// =============================================================================
const char* STUDENTS_FILE = "/students.db";
const char* ATTENDANCE_FILE = "/attendance.csv";

void loadStudentsFromFS() {
  students.clear();
  if (!LittleFS.exists(STUDENTS_FILE)) return;

  File f = LittleFS.open(STUDENTS_FILE, "r");
  if (!f) return;

  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;

    int p1 = line.indexOf('|');
    int p2 = line.indexOf('|', p1 + 1);
    int p3 = line.indexOf('|', p2 + 1);
    if (p1 < 0 || p2 < 0) continue;

    Student s;
    s.fingerId = (uint16_t)line.substring(0, p1).toInt();
    s.rollNo = line.substring(p1 + 1, p2);
    if (p3 >= 0) {
      s.name = line.substring(p2 + 1, p3);
      s.department = line.substring(p3 + 1);
    } else {
      s.name = line.substring(p2 + 1);
      s.department = "";
    }
    if (s.fingerId > 0) students.push_back(s);
  }
  f.close();
}

void saveStudentsToFS() {
  File f = LittleFS.open(STUDENTS_FILE, "w");
  if (!f) return;
  for (const auto& s : students) {
    f.printf("%u|%s|%s|%s\n", s.fingerId, s.rollNo.c_str(), s.name.c_str(), s.department.c_str());
  }
  f.close();
}

void loadMarksForDate(const String& targetDate, std::vector<AttendanceMark>& outMarks) {
  outMarks.clear();
  if (!LittleFS.exists(ATTENDANCE_FILE)) return;

  File f = LittleFS.open(ATTENDANCE_FILE, "r");
  if (!f) return;

  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() == 0 || line.startsWith("date,")) continue;

    int c1 = line.indexOf(',');
    int c2 = line.indexOf(',', c1 + 1);
    int c3 = line.indexOf(',', c2 + 1);
    int c4 = line.indexOf(',', c3 + 1);
    int c5 = line.indexOf(',', c4 + 1);
    int c6 = line.indexOf(',', c5 + 1);
    if (c1 < 0 || c2 < 0 || c5 < 0) continue;

    String dateStr = line.substring(0, c1);
    if (dateStr != targetDate) continue;

    AttendanceMark m;
    m.date = dateStr;
    m.fingerId = (uint16_t)line.substring(c1 + 1, c2).toInt();
    m.rollNo = line.substring(c2 + 1, c3);
    m.timeStr = (c6 >= 0) ? line.substring(c5 + 1, c6) : line.substring(c5 + 1);
    m.confidence = (c6 >= 0) ? (uint16_t)line.substring(c6 + 1).toInt() : 0;

    bool replaced = false;
    for (auto& existing : outMarks) {
      if (existing.rollNo.equalsIgnoreCase(m.rollNo)) {
        existing = m;
        replaced = true;
        break;
      }
    }
    if (!replaced) outMarks.push_back(m);
  }
  f.close();
}

void appendAttendanceRecord(const String& dateStr, const Student& s, const String& timeStr, uint16_t conf) {
  bool needHeader = !LittleFS.exists(ATTENDANCE_FILE);
  File f = LittleFS.open(ATTENDANCE_FILE, "a");
  if (!f) return;
  if (needHeader) {
    f.println("date,fingerId,rollNo,name,department,time,confidence");
  }
  f.printf("%s,%u,%s,%s,%s,%s,%u\n",
           dateStr.c_str(), s.fingerId, s.rollNo.c_str(),
           s.name.c_str(), s.department.c_str(), timeStr.c_str(), conf);
  f.close();
}

void removeAttendanceRecords(const String& targetDate, int targetFingerId) {
  if (!LittleFS.exists(ATTENDANCE_FILE)) return;

  File src = LittleFS.open(ATTENDANCE_FILE, "r");
  File dst = LittleFS.open("/attendance_tmp.csv", "w");
  if (!src || !dst) {
    if (src) src.close();
    if (dst) dst.close();
    return;
  }

  while (src.available()) {
    String line = src.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;
    if (line.startsWith("date,")) {
      dst.println(line);
      continue;
    }

    int c1 = line.indexOf(',');
    int c2 = line.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) continue;

    String dateStr = line.substring(0, c1);
    int fid = line.substring(c1 + 1, c2).toInt();

    bool matchDate = (dateStr == targetDate);
    bool matchId = (targetFingerId < 0 || fid == targetFingerId);
    if (matchDate && matchId) continue;

    dst.println(line);
  }
  src.close();
  dst.close();

  LittleFS.remove(ATTENDANCE_FILE);
  LittleFS.rename("/attendance_tmp.csv", ATTENDANCE_FILE);
}

int findStudentIndexById(uint16_t fingerId) {
  for (size_t i = 0; i < students.size(); i++) {
    if (students[i].fingerId == fingerId) return (int)i;
  }
  return -1;
}

int findStudentIndexByRoll(const String& rollNo) {
  for (size_t i = 0; i < students.size(); i++) {
    if (students[i].rollNo.equalsIgnoreCase(rollNo)) return (int)i;
  }
  return -1;
}

const AttendanceMark* findMarkForStudent(const std::vector<AttendanceMark>& list, const Student& s) {
  for (const auto& m : list) {
    if (m.rollNo.equalsIgnoreCase(s.rollNo)) return &m;
  }
  return nullptr;
}

void ensureTodayCacheFresh() {
  String curDate, curTime;
  getCurrentDateTime(curDate, curTime);
  if (curDate != cachedTodayDate) {
    cachedTodayDate = curDate;
    loadMarksForDate(cachedTodayDate, todayMarks);
  }
}

void recordPresent(const Student& s, uint16_t conf) {
  ensureTodayCacheFresh();
  String curDate, curTime;
  getCurrentDateTime(curDate, curTime);

  const AttendanceMark* existing = findMarkForStudent(todayMarks, s);
  if (existing != nullptr) {
    emitEvent("already_present",
              s.name + " (" + s.rollNo + ") already Present today",
              s.fingerId, s.rollNo, s.name, conf);
    return;
  }

  AttendanceMark m;
  m.date = curDate;
  m.fingerId = s.fingerId;
  m.rollNo = s.rollNo;
  m.timeStr = curTime;
  m.confidence = conf;
  todayMarks.push_back(m);

  appendAttendanceRecord(curDate, s, curTime, conf);
  emitEvent("present",
            s.name + " (" + s.rollNo + ") marked Present at " + curTime,
            s.fingerId, s.rollNo, s.name, conf);
  Serial.printf("[ATTENDANCE] Present: #%u %s (%s) conf=%u at %s\n",
                s.fingerId, s.name.c_str(), s.rollNo.c_str(), conf, curTime.c_str());

  syncToGoogleSheets(curDate, s, curTime, conf, "Present");
}

// =============================================================================
// Sensor Initialization & Non-Blocking Polling
// =============================================================================
void initFingerprintSensor() {
  sensorSerial.begin(SENSOR_BAUD, SERIAL_8N1, SENSOR_RX_PIN, SENSOR_TX_PIN);
  delay(300);

  if (finger.verifyPassword()) {
    sensorConnected = true;
    finger.setSecurityLevel(FINGER_SECURITY_LEVEL);
    if (finger.getParameters() == FINGERPRINT_OK) {
      sensorCapacity = finger.capacity > 0 ? finger.capacity : MAX_TEMPLATE_ID;
      sensorSecurityLevel = finger.security_level;
    }
    if (finger.getTemplateCount() == FINGERPRINT_OK) {
      sensorTemplateCount = finger.templateCount;
    }
    Serial.printf("[R307S] Connected! Capacity=%u, Stored=%u, Security=%u\n",
                  sensorCapacity, sensorTemplateCount, sensorSecurityLevel);
  } else {
    sensorConnected = false;
    Serial.println("[R307S] ERROR: Sensor not detected. Check VCC, GND, GPIO16(TX), GPIO17(RX).");
  }
}

uint16_t pickNextFreeFingerId() {
  uint16_t limit = sensorCapacity < MAX_TEMPLATE_ID ? sensorCapacity : MAX_TEMPLATE_ID;
  for (uint16_t id = 1; id <= limit; id++) {
    if (findStudentIndexById(id) >= 0) continue;
    if (sensorConnected && finger.loadModel(id) == FINGERPRINT_OK) continue;
    return id;
  }
  return 0;
}

void handleAttendanceTick() {
  if (!sensorConnected) return;

  uint8_t p = finger.getImage();
  if (p == FINGERPRINT_NOFINGER) {
    fingerCleared = true;
    return;
  }
  if (p != FINGERPRINT_OK) return;
  if (!fingerCleared) return;

  fingerCleared = false;

  p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) {
    emitEvent("error", fingerprintErrorText(p));
    return;
  }

  // Normal full-database search for broad R307S compatibility
  p = finger.fingerSearch(1);
  if (p == FINGERPRINT_OK) {
    int idx = findStudentIndexById(finger.fingerID);
    if (idx >= 0) {
      recordPresent(students[idx], finger.confidence);
    } else {
      emitEvent("unknown",
                "Sensor ID #" + String(finger.fingerID) + " is not linked to any student.",
                finger.fingerID, "", "", finger.confidence);
    }
  } else if (p == FINGERPRINT_NOTFOUND) {
    emitEvent("unknown", "Unregistered fingerprint detected.");
  } else {
    emitEvent("error", fingerprintErrorText(p));
  }
}

void failEnrollment(const String& reason) {
  enrollStep = ENROLL_ERROR;
  enrollMessage = reason;
  opMode = MODE_ATTENDANCE;
  fingerCleared = false;
  Serial.println("[ENROLL] Failed: " + reason);
}

void handleEnrollmentTick() {
  if (!sensorConnected) {
    failEnrollment("R307S sensor is disconnected.");
    return;
  }

  if (millis() - enrollStepStartedMs > ENROLL_STEP_TIMEOUT_MS) {
    failEnrollment("Timed out waiting for finger action (30s).");
    return;
  }

  uint8_t p = finger.getImage();

  if (enrollStep == ENROLL_WAIT_1) {
    if (p == FINGERPRINT_NOFINGER) return;
    if (p != FINGERPRINT_OK) {
      failEnrollment(fingerprintErrorText(p));
      return;
    }
    p = finger.image2Tz(1);
    if (p != FINGERPRINT_OK) {
      failEnrollment(fingerprintErrorText(p));
      return;
    }
    enrollStep = ENROLL_WAIT_REMOVE;
    enrollStepStartedMs = millis();
    enrollMessage = "First scan captured! Lift your finger off the sensor.";
    return;
  }

  if (enrollStep == ENROLL_WAIT_REMOVE) {
    if (p == FINGERPRINT_NOFINGER) {
      enrollStep = ENROLL_WAIT_2;
      enrollStepStartedMs = millis();
      enrollMessage = "Place the SAME finger firmly on the sensor.";
    }
    return;
  }

  if (enrollStep == ENROLL_WAIT_2) {
    if (p == FINGERPRINT_NOFINGER) return;
    if (p != FINGERPRINT_OK) {
      failEnrollment(fingerprintErrorText(p));
      return;
    }
    p = finger.image2Tz(2);
    if (p != FINGERPRINT_OK) {
      failEnrollment(fingerprintErrorText(p));
      return;
    }
    p = finger.createModel();
    if (p != FINGERPRINT_OK) {
      failEnrollment(fingerprintErrorText(p));
      return;
    }
    p = finger.storeModel(enrollTarget.fingerId);
    if (p != FINGERPRINT_OK) {
      failEnrollment(fingerprintErrorText(p));
      return;
    }

    students.push_back(enrollTarget);
    saveStudentsToFS();
    if (finger.getTemplateCount() == FINGERPRINT_OK) {
      sensorTemplateCount = finger.templateCount;
    }

    enrollStep = ENROLL_SUCCESS;
    enrollMessage = "Enrolled " + enrollTarget.name + " on Finger ID #" + String(enrollTarget.fingerId) + "!";
    opMode = MODE_ATTENDANCE;
    fingerCleared = false;
    emitEvent("enroll_success", enrollMessage, enrollTarget.fingerId, enrollTarget.rollNo, enrollTarget.name, 0);
    Serial.println("[ENROLL] " + enrollMessage);
  }
}

// =============================================================================
// HTTP Handlers & CORS
// =============================================================================
void sendCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void sendJson(int code, const String& body) {
  sendCorsHeaders();
  server.send(code, "application/json", body);
}

String enrollStateName(EnrollStepState st) {
  switch (st) {
    case ENROLL_WAIT_1:      return "waiting_finger_1";
    case ENROLL_WAIT_REMOVE: return "waiting_remove";
    case ENROLL_WAIT_2:      return "waiting_finger_2";
    case ENROLL_SUCCESS:     return "success";
    case ENROLL_ERROR:       return "error";
    default:                 return "idle";
  }
}

void handleRoot() {
  sendCorsHeaders();
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleApiState() {
  ensureTodayCacheFresh();
  String curDate, curTime;
  getCurrentDateTime(curDate, curTime);

  String reqDate = server.hasArg("date") ? server.arg("date") : curDate;
  if (reqDate.length() == 0) reqDate = curDate;

  std::vector<AttendanceMark> requestedMarks;
  const std::vector<AttendanceMark>* marksPtr = &todayMarks;
  if (reqDate != cachedTodayDate) {
    loadMarksForDate(reqDate, requestedMarks);
    marksPtr = &requestedMarks;
  }

  String json;
  json.reserve(2048);
  json += "{";
  json += "\"date\":\"" + jsonEscape(reqDate) + "\",";
  json += "\"serverTime\":\"" + jsonEscape(curTime) + "\",";
  json += "\"mode\":\"" + String(opMode == MODE_ENROLL ? "enroll" : "attendance") + "\",";

  json += "\"sensor\":{";
  json += "\"connected\":" + String(sensorConnected ? "true" : "false") + ",";
  json += "\"templateCount\":" + String(sensorTemplateCount) + ",";
  json += "\"capacity\":" + String(sensorCapacity) + ",";
  json += "\"securityLevel\":" + String(sensorSecurityLevel) + ",";
  json += "\"googleSheets\":" + String(isGoogleSheetsEnabled() ? "true" : "false") + ",";
  json += "\"wifiMode\":\"" + activeWifiMode + "\",";
  json += "\"ip\":\"" + activeIp + "\"";
  json += "},";

  json += "\"lastEvent\":{";
  json += "\"id\":" + String(lastEventId) + ",";
  json += "\"type\":\"" + jsonEscape(lastEventType) + "\",";
  json += "\"message\":\"" + jsonEscape(lastEventMessage) + "\",";
  json += "\"fingerId\":" + String(lastEventFingerId) + ",";
  json += "\"rollNo\":\"" + jsonEscape(lastEventRoll) + "\",";
  json += "\"name\":\"" + jsonEscape(lastEventName) + "\",";
  json += "\"time\":\"" + jsonEscape(lastEventTime) + "\",";
  json += "\"confidence\":" + String(lastEventConf);
  json += "},";

  json += "\"enroll\":{";
  json += "\"sessionId\":" + String(enrollSessionId) + ",";
  json += "\"state\":\"" + enrollStateName(enrollStep) + "\",";
  json += "\"step\":" + String((int)enrollStep) + ",";
  json += "\"fingerId\":" + String(enrollTarget.fingerId) + ",";
  json += "\"name\":\"" + jsonEscape(enrollTarget.name) + "\",";
  json += "\"rollNo\":\"" + jsonEscape(enrollTarget.rollNo) + "\",";
  json += "\"message\":\"" + jsonEscape(enrollMessage) + "\"";
  json += "},";

  json += "\"students\":[";
  for (size_t i = 0; i < students.size(); i++) {
    const Student& s = students[i];
    const AttendanceMark* mark = findMarkForStudent(*marksPtr, s);
    if (i > 0) json += ",";
    json += "{";
    json += "\"fingerId\":" + String(s.fingerId) + ",";
    json += "\"rollNo\":\"" + jsonEscape(s.rollNo) + "\",";
    json += "\"name\":\"" + jsonEscape(s.name) + "\",";
    json += "\"department\":\"" + jsonEscape(s.department) + "\",";
    json += "\"status\":\"" + String(mark ? "Present" : "Absent") + "\",";
    json += "\"checkInTime\":\"" + jsonEscape(mark ? mark->timeStr : "") + "\",";
    json += "\"confidence\":" + String(mark ? mark->confidence : 0);
    json += "}";
  }
  json += "]}";

  sendJson(200, json);
}

void handleApiTime() {
  String d = server.arg("date");
  String t = server.arg("time");
  if (d.length() == 10 && t.length() >= 8) {
    int yr = d.substring(0, 4).toInt();
    int mo = d.substring(5, 7).toInt();
    int dy = d.substring(8, 10).toInt();
    int hr = t.substring(0, 2).toInt();
    int mn = t.substring(3, 5).toInt();
    int sc = t.substring(6, 8).toInt();
    if (yr >= 2020 && mo >= 1 && mo <= 12 && dy >= 1 && dy <= 31) {
      setClockFromYmdHms(yr, mo, dy, hr, mn, sc);
      ensureTodayCacheFresh();
      sendJson(200, "{\"ok\":true}");
      return;
    }
  }
  sendJson(400, "{\"ok\":false,\"error\":\"Invalid date/time format\"}");
}

void handleEnrollStart() {
  if (!sensorConnected) {
    sendJson(503, "{\"ok\":false,\"error\":\"R307S fingerprint sensor is not connected.\"}");
    return;
  }
  if (opMode == MODE_ENROLL) {
    sendJson(409, "{\"ok\":false,\"error\":\"Another enrollment is already in progress.\"}");
    return;
  }

  String name = sanitizeField(server.arg("name"));
  String rollNo = sanitizeField(server.arg("rollNo"));
  String dept = sanitizeField(server.arg("department"));
  int requestedId = server.arg("fingerId").toInt();

  if (name.length() == 0 || rollNo.length() == 0) {
    sendJson(400, "{\"ok\":false,\"error\":\"Name and Roll No are required.\"}");
    return;
  }
  if (findStudentIndexByRoll(rollNo) >= 0) {
    sendJson(409, "{\"ok\":false,\"error\":\"Roll No is already registered.\"}");
    return;
  }

  uint16_t fid = 0;
  uint16_t limit = sensorCapacity < MAX_TEMPLATE_ID ? sensorCapacity : MAX_TEMPLATE_ID;
  if (requestedId > 0) {
    if (requestedId > limit) {
      sendJson(400, "{\"ok\":false,\"error\":\"Finger ID exceeds configured limit.\"}");
      return;
    }
    if (findStudentIndexById((uint16_t)requestedId) >= 0) {
      sendJson(409, "{\"ok\":false,\"error\":\"Finger ID is already assigned to another student.\"}");
      return;
    }
    fid = (uint16_t)requestedId;
  } else {
    fid = pickNextFreeFingerId();
    if (fid == 0) {
      sendJson(507, "{\"ok\":false,\"error\":\"No free fingerprint slots available.\"}");
      return;
    }
  }

  enrollTarget.fingerId = fid;
  enrollTarget.name = name;
  enrollTarget.rollNo = rollNo;
  enrollTarget.department = dept;

  opMode = MODE_ENROLL;
  enrollSessionId++;
  enrollStep = ENROLL_WAIT_1;
  enrollStepStartedMs = millis();
  enrollMessage = "Place student's finger on the R307S sensor...";

  sendJson(200, "{\"ok\":true,\"sessionId\":" + String(enrollSessionId) + ",\"fingerId\":" + String(fid) + ",\"state\":\"waiting_finger_1\"}");
}

void handleEnrollCancel() {
  opMode = MODE_ATTENDANCE;
  enrollStep = ENROLL_IDLE;
  enrollMessage = "";
  fingerCleared = false;
  sendJson(200, "{\"ok\":true}");
}

void handleAttendanceMark() {
  uint16_t fid = (uint16_t)server.arg("fingerId").toInt();
  String dateStr = server.arg("date");
  String status = server.arg("status");

  int idx = findStudentIndexById(fid);
  if (idx < 0 || dateStr.length() != 10) {
    sendJson(400, "{\"ok\":false,\"error\":\"Invalid student or date.\"}");
    return;
  }

  String curDate, curTime;
  getCurrentDateTime(curDate, curTime);

  if (status == "Present") {
    removeAttendanceRecords(dateStr, fid);
    appendAttendanceRecord(dateStr, students[idx], curTime, 0);
    if (dateStr == cachedTodayDate) {
      loadMarksForDate(cachedTodayDate, todayMarks);
    }
    emitEvent("present", students[idx].name + " (" + students[idx].rollNo + ") marked Present manually",
              fid, students[idx].rollNo, students[idx].name, 0);
    syncToGoogleSheets(dateStr, students[idx], curTime, 0, "Present (Manual)");
  } else {
    removeAttendanceRecords(dateStr, fid);
    if (dateStr == cachedTodayDate) {
      loadMarksForDate(cachedTodayDate, todayMarks);
    }
  }

  sendJson(200, "{\"ok\":true}");
}

void handleStudentDelete() {
  uint16_t fid = (uint16_t)server.arg("fingerId").toInt();
  int idx = findStudentIndexById(fid);
  if (idx < 0) {
    sendJson(404, "{\"ok\":false,\"error\":\"Student not found.\"}");
    return;
  }

  if (sensorConnected) {
    finger.deleteModel(fid);
    if (finger.getTemplateCount() == FINGERPRINT_OK) {
      sensorTemplateCount = finger.templateCount;
    }
  }

  students.erase(students.begin() + idx);
  saveStudentsToFS();
  ensureTodayCacheFresh();
  sendJson(200, "{\"ok\":true}");
}

void handleDatabaseReset() {
  String scope = server.arg("scope");
  String dateStr = server.arg("date");

  if (scope == "date" && dateStr.length() == 10) {
    removeAttendanceRecords(dateStr, -1);
    if (dateStr == cachedTodayDate) todayMarks.clear();
    sendJson(200, "{\"ok\":true}");
    return;
  }

  if (scope == "all") {
    if (sensorConnected) finger.emptyDatabase();
    students.clear();
    todayMarks.clear();
    LittleFS.remove(STUDENTS_FILE);
    LittleFS.remove(ATTENDANCE_FILE);
    sensorTemplateCount = 0;
    sendJson(200, "{\"ok\":true}");
    return;
  }

  sendJson(400, "{\"ok\":false,\"error\":\"Invalid reset scope.\"}");
}

void handleOptionsOrNotFound() {
  if (server.method() == HTTP_OPTIONS) {
    sendCorsHeaders();
    server.send(204);
    return;
  }
  sendJson(404, "{\"ok\":false,\"error\":\"Endpoint not found\"}");
}

// =============================================================================
// Wi-Fi Setup (STA with Automatic SoftAP Fallback)
// =============================================================================
void initWiFi() {
  String ssid = String(WIFI_SSID);
  if (ssid.length() > 0 && ssid != "YOUR_WIFI_SSID") {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
      delay(350);
      Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
      activeWifiMode = "STA";
      activeIp = WiFi.localIP().toString();
      Serial.println("[WiFi] Connected! Open dashboard at: http://" + activeIp);

      configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, "pool.ntp.org", "time.nist.gov");
      struct tm timeinfo;
      if (getLocalTime(&timeinfo, 2500)) {
        setClockFromYmdHms(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                           timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
        Serial.println("[TIME] Synced via NTP.");
      }
      return;
    }
    Serial.println("[WiFi] STA connection failed; switching to SoftAP mode.");
  }

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  activeWifiMode = "AP";
  activeIp = WiFi.softAPIP().toString();
  Serial.println("[WiFi] Hotspot active!");
  Serial.printf("       SSID: %s | Password: %s\n", AP_SSID, AP_PASS);
  Serial.println("       Open dashboard at: http://" + activeIp);
}

// =============================================================================
// SETUP & LOOP
// =============================================================================
void setup() {
  Serial.begin(MONITOR_BAUD);
  delay(400);
  Serial.println("\n=== SMART-ATTENDANCE-SYSTEM (ESP32 + R307S) ===");

  if (!LittleFS.begin(true)) {
    Serial.println("[FS] LittleFS mount failed!");
  } else {
    loadStudentsFromFS();
    Serial.printf("[FS] Loaded %u registered students.\n", (unsigned int)students.size());
  }

  initFingerprintSensor();
  initWiFi();
  ensureTodayCacheFresh();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/state", HTTP_GET, handleApiState);
  server.on("/api/time", HTTP_POST, handleApiTime);
  server.on("/api/enroll/start", HTTP_POST, handleEnrollStart);
  server.on("/api/enroll/cancel", HTTP_POST, handleEnrollCancel);
  server.on("/api/attendance/mark", HTTP_POST, handleAttendanceMark);
  server.on("/api/students/delete", HTTP_POST, handleStudentDelete);
  server.on("/api/database/reset", HTTP_POST, handleDatabaseReset);
  server.onNotFound(handleOptionsOrNotFound);

  server.begin();
  Serial.println("[HTTP] Dashboard server ready on port 80.");
  if (isGoogleSheetsEnabled()) {
    Serial.println("[GSHEETS] Live Google Sheets sync is ENABLED.");
  }
}

void loop() {
  server.handleClient();

  if (millis() - lastPollMs >= FINGER_POLL_INTERVAL_MS) {
    lastPollMs = millis();
    if (opMode == MODE_ENROLL) {
      handleEnrollmentTick();
    } else {
      handleAttendanceTick();
    }
  }
}
