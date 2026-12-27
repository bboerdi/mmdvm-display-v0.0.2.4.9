#pragma once
#include "DashboardJson.h"

namespace PiStarOS {
using DashboardJson::Object;
using DashboardJson::child;
using DashboardJson::field;

static String mhz(const String& hz) {
  double n = atof(hz.c_str());
  return n > 0 ? String(n >= 100000 ? n / 1000000.0 : n, 6) : String("");
}

static void station(const Object& config) {
  String rx = mhz(field(config, "rxFrequency"));
  String tx = mhz(field(config, "txFrequency"));
  if (rx.length() && rx != hotspotRxFreq) { hotspotRxFreq = rx; requestRedraw(); }
  if (tx.length() && tx != hotspotTxFreq) { hotspotTxFreq = tx; requestRedraw(); }
  Object modes = child(config, "modes");
  const char* keys[] = {"DMR", "D-Star", "YSF", "P25", "NXDN", "POCSAG"};
  ModeStatus* states[] = {&modeDMR, &modeDSTAR, &modeYSF, &modeP25, &modeNXDN, &modePOCSAG};
  for (int i = 0; i < 6; i++) {
    String value = field(modes, keys[i]);
    if (i == 1 && !value.length()) value = field(modes, "DSTAR");
    ModeStatus next;
    next.known = value.length() > 0;
    next.enabled = value == "true" || value == "1";
    if (!modeStatusEqual(*states[i], next)) { *states[i] = next; requestRedraw(); }
  }
}

struct Row {
  HeardRecord record;
  String stamp;
  bool active = false;
};

static void insert(Row* rows, int& count, const Object& obj) {
  Row row;
  HeardRecord& r = row.record;
  r.callsign = normalizeHamCallsign(field(obj, "callsign"));
  if (!r.callsign.length()) return;
  r.valid = true;
  row.stamp = field(obj, "timestamp");
  String when = row.stamp.substring(0, 19);
  when.replace('T', ' ');
  r.timeUtc = normalizeHeardTimeDisplay(when);
  r.mode = field(obj, "mode");
  r.src = field(obj, "source");
  if (r.src.equalsIgnoreCase("network")) r.src = "Net";
  if (r.src.equalsIgnoreCase("rf")) r.src = "RF";
  r.timeslot = normalizeDmrTimeslot(field(obj, "slot"));
  r.target = field(obj, "target");
  String duration = field(obj, "duration");
  if (duration.length()) r.duration = String(atof(duration.c_str()), 1);
  r.ber = field(obj, "ber");
  r.loss = field(obj, "loss");
  r.rssi = field(obj, "rssi");
  Object extra = child(obj, "extra");
  r.name = field(extra, "name");
  r.country = field(extra, "from");
  r.targetName = field(extra, "tgName");
  String dg = field(extra, "dgId");
  if (dg.length() && dg != "0") r.target += " DG-ID:" + dg;
  row.active = field(obj, "status") == "in_progress";
  int pos = 0;
  while (pos < count && strcmp(rows[pos].stamp.c_str(), row.stamp.c_str()) >= 0) ++pos;
  if (pos == MAX_HEARD) return;
  if (count < MAX_HEARD) ++count;
  for (int i = count - 1; i > pos; --i) rows[i] = std::move(rows[i - 1]);
  rows[pos] = std::move(row);
}

static void apply(Row* rows, int count) {
  bool changed = count != heardCount;
  int active = -1;
  bool wasDual = isDmrTimeslotLiveActive(1) && isDmrTimeslotLiveActive(2);
  clearDmrTimeslotLiveRecords();
  for (int i = 0; i < count; ++i) {
    HeardRecord& rec = rows[i].record;
    applyRadioIdCacheToRecord(rec, false);
    if (!sameRecord(heardList[i], rec)) changed = true;
    heardList[i] = rec;
    if (!rows[i].active) continue;
    if (active < 0) active = i;
    if (normalizeModeName(rec.mode) == "DMR") {
      if (rec.timeslot == "1") noteDmrTimeslotLiveRecord(1, rec);
      if (rec.timeslot == "2") noteDmrTimeslotLiveRecord(2, rec);
    }
  }
  if (wasDual != (isDmrTimeslotLiveActive(1) && isDmrTimeslotLiveActive(2))) changed = true;
  for (int i = count; i < heardCount; ++i) heardList[i] = HeardRecord();
  if (count < heardCount) lastHeardPageIndex = 0;
  heardCount = count;
  if (active >= 0) {
    const HeardRecord& rec = heardList[active];
    if (!liveRecord.valid || rec.callsign != liveRecord.callsign || rec.timeUtc != liveRecord.timeUtc ||
        rec.mode != liveRecord.mode || rec.timeslot != liveRecord.timeslot) {
      updateSessionInfoFromRecord(rec);
      noteScreenActivity(false);
      changed = true;
    }
    liveRecord = rec;
    liveRecordMillis = millis();
  } else if (liveRecord.valid) {
    liveRecord = HeardRecord();
    liveRecordMillis = 0;
    changed = true;
  }
  if (changed) {
    if (count) queueRadioIdLookupForRecord(heardList[0]);
    requestRedraw();
  }
  setFooterText(count ? "Pi-Star OS activity updated" : "Pi-Star OS connected, no activity", true);
}

static bool parse(const String& payload) {
  const char* keys[] = {"entries", "activity"};
  int count = 0;
  std::unique_ptr<Row[]> rows(new (std::nothrow) Row[MAX_HEARD]);
  if (!rows) { lastError = "Pi-Star OS: low memory"; return false; }
  Object config;
#if DISPLAY_BACKEND_IS_DESKTOP
  Object json = (std::string)payload;
  size_t start = desktopDataJsonSkipWs(json, 0);
  Object arr;
  if (start < json.size() && json[start] == '[') {
    desktopDataJsonExtractContainerAt(json, start, '[', ']', arr);
  } else if (start < json.size() && json[start] == '{') {
    config = child(json, "config");
    for (auto key : keys) if (desktopDataJsonGetArray(json, key, arr)) break;
  }
  if (arr.empty()) { lastError = "Pi-Star OS: missing activity array"; return false; }
  size_t pos = 0;
  Object entry;
  while (desktopDataJsonNextObject(arr, pos, entry)) insert(rows.get(), count, entry);
#else
  DynamicJsonDocument doc(32768);
  auto err = deserializeJson(doc, payload);
  if (err) { lastError = String("Pi-Star OS: ") + err.c_str(); return false; }
  config = doc["config"].as<JsonObjectConst>();
  JsonArrayConst arr = doc.as<JsonArrayConst>();
  for (auto key : keys) {
    if (!arr.isNull()) break;
    arr = doc[key].as<JsonArrayConst>();
  }
  if (arr.isNull()) { lastError = "Pi-Star OS: missing activity array"; return false; }
  for (JsonObjectConst entry : arr) insert(rows.get(), count, entry);
#endif
  station(config);
  apply(rows.get(), count);
  return true;
}
}
