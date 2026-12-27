#pragma once
#include "DashboardJson.h"

namespace DC9VQ {
using namespace DashboardJson;

static void readCall(HeardRecord& r, const Object& item, bool talker) {
  r.src = field(item, "src") == "rf" ? "RF" : "SVXRef";
  r.callsign = normalizeHamCallsign(field(item, "call"));
  if (!r.callsign.length() && r.src == "RF") r.callsign = "LOCAL";
  if (!r.callsign.length()) return;
  r.mode = "SVXLink";
  r.timeUtc = aprsFormatEpoch(field(item, talker ? "since" : "start"));
  r.duration = field(item, "dur");
  r.name = field(item, "name");
  String tg = field(item, "tg");
  if (tg.length() && tg != "0") r.target = "TG " + tg;
  r.targetName = field(item, "tgname");
  r.valid = true;
  if (r.callsign != "LOCAL") applyRadioIdCacheToRecord(r, false);
}

static bool parse(const String& payload) {
  lastError = "Check DC9VQ /dashboard/api.php";
#if DISPLAY_BACKEND_IS_DESKTOP
  Object root((std::string)payload);
  size_t pos = desktopDataJsonSkipWs(root, 0);
  if (pos == root.size() || root[pos] != '{' || root.find_last_not_of(" \t\r\n") != root.rfind('}')) return false;
#else
  JsonDocument filter, doc;
  for (const char* key : {"running","callsign","node","started","logics"}) filter["svxlink"][key] = true;
  for (const char* key : {"state","server","tg","tgname","default_tg","monitor"}) filter["reflector"][key] = true;
  filter["heard"] = true;
  filter["live"] = true;
  auto err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (err) return false;
  Object root = doc.as<JsonObjectConst>();
#endif
  Object node = child(root, "svxlink"), ref = child(root, "reflector"), live = child(root, "live");
  Array heard = items(root, "heard");
  String running = field(node, "running");
  if (missing(heard) || (running != "true" && running != "false") ||
      !field(ref, "state").length() || !field(live, "rx").length() || !field(live, "tx").length()) return false;
  const bool on = running == "true";
  bool rx = on && field(live, "rx") == "true", tx = on && field(live, "tx") == "true";
  String oldRadio = svxlinkRadioStatus, oldTg = svxlinkActiveTg, oldRef = svxlinkReflectorStatus;
  svxlinkCallsign = field(node, "callsign");
  if (!svxlinkCallsign.length()) svxlinkCallsign = field(node, "node");
  svxlinkNetworkName = field(ref, "server");
  svxlinkReflectorStatus = field(ref, "state");
  if (svxlinkReflectorStatus == "verbunden") svxlinkReflectorStatus = "Connected";
  else if (svxlinkReflectorStatus == "getrennt") svxlinkReflectorStatus = "Disconnected";
  else if (svxlinkReflectorStatus == "unbekannt") svxlinkReflectorStatus = "Unknown";
  svxlinkRadioStatus = !on ? "Stopped" : rx ? (tx ? "RX/TX" : "RX") : tx ? "TX" : "Listening";
  svxlinkSystemText = on ? "Running" : "Stopped";
  svxlinkLat = svxlinkLon = svxlinkLastReboot = svxlinkModeText = "";
  svxlinkDefaultTg = field(ref, "default_tg");
  svxlinkActiveTg = on ? field(ref, "tg") : String("");
  if (svxlinkActiveTg == "0") svxlinkActiveTg = "";
  svxlinkMonitorTgs = "";
  objects(items(ref, "monitor"), [](const Object& entry) {
    String tg = field(entry, "tg");
    if (!tg.length()) return;
    if (svxlinkMonitorTgs.length()) svxlinkMonitorTgs += " ";
    svxlinkMonitorTgs += tg;
  });
  svxlinkLogicCount = svxlinkModuleCount = 0;
  objects(items(node, "logics"), [](const Object& logic) {
    if (svxlinkLogicCount < SVXLINK_MAX_LOGICS) svxlinkLogics[svxlinkLogicCount++] = field(logic, "name");
    if (!svxlinkModeText.length()) svxlinkModeText = field(logic, "type");
    objects(items(logic, "modules"), [](const Object& mod) {
      if (svxlinkModuleCount >= SVXLINK_MAX_MODULES) return;
      auto& dst = svxlinkModules[svxlinkModuleCount++];
      dst.name = field(mod, "name");
      dst.active = field(mod, "active") == "true";
    });
  });
  int count = 0;
  bool changed = false;
  HeardRecord current;
  if (on) readCall(current, child(live, "talker"), true);
  if (current.valid && current.target == "TG " + svxlinkActiveTg) current.targetName = field(ref, "tgname");
  objects(heard, [&](const Object& item) {
    if (count >= MAX_HEARD) return;
    HeardRecord r;
    readCall(r, item, false);
    if (!r.valid) return;
    if (on && field(item, "active") == "true" && !current.valid) current = r;
    if (!sameRecord(heardList[count], r)) changed = true;
    heardList[count++] = r;
  });
  if (count != heardCount) changed = true;
  if (count < heardCount) lastHeardPageIndex = 0;
  for (int i=count; i<heardCount; ++i) heardList[i] = HeardRecord();
  heardCount = count;
  if (current.valid && !sameRecord(liveRecord, current)) {
    updateSessionInfoFromRecord(current);
    changed = true;
  }
  liveRecord = current;
  liveRecordMillis = current.valid ? millis() : 0;
  if (changed && count && heardList[0].callsign != "LOCAL") queueRadioIdLookupForRecord(heardList[0]);
  if (changed || oldRadio != svxlinkRadioStatus || oldTg != svxlinkActiveTg || oldRef != svxlinkReflectorStatus)
    noteScreenActivity(false);
  svxlinkLastSuccessMillis = millis();
  lastError = "";
  setFooterText(count ? "DC9VQ updated" : "DC9VQ connected, no calls", false);
  requestRedraw();
  return true;
}
}
