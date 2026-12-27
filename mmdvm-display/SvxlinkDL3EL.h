#pragma once
#include "DashboardJson.h"

namespace DL3EL {
using DashboardJson::Object;
using DashboardJson::child;
using DashboardJson::field;

using DashboardJson::Array;
using DashboardJson::items;
using DashboardJson::missing;
using DashboardJson::objects;
using DashboardJson::values;

static void status(const Object& root) {
  Object system = child(root, "system");
  Object tg = child(root, "tg");
  svxlinkCallsign = field(root, "callsign");
  svxlinkNetworkName = field(root, "network_name");
  if (!svxlinkNetworkName.length()) svxlinkNetworkName = field(root, "reflector_host");
  svxlinkRadioStatus = field(root, "radio_status");
  svxlinkReflectorStatus = field(root, "reflector_status");
  svxlinkModeText = field(system, "mode");
  svxlinkLastReboot = field(system, "reboot");
  svxlinkSystemText = field(system, "process");
  svxlinkLat = field(root, "hs_lat");
  svxlinkLon = field(root, "hs_lon");
  svxlinkDefaultTg = field(tg, "default");
  svxlinkActiveTg = field(tg, "active");
  svxlinkMonitorTgs = "";
  values(items(tg, "monitor"), [](const String& v) {
    if (svxlinkMonitorTgs.length()) svxlinkMonitorTgs += " ";
    svxlinkMonitorTgs += v;
  });
  svxlinkLogicCount = 0;
  values(items(root, "logics"), [](const String& v) {
    if (svxlinkLogicCount < SVXLINK_MAX_LOGICS) svxlinkLogics[svxlinkLogicCount++] = v;
  });
  svxlinkModuleCount = 0;
  objects(items(root, "modules"), [](const Object& module) {
    if (svxlinkModuleCount >= SVXLINK_MAX_MODULES) return;
    auto& dst = svxlinkModules[svxlinkModuleCount++];
    dst.name = field(module, "name");
    dst.active = field(module, "active") == "true";
  });
}

static bool parse(const String& payload) {
  lastError = "Check /display/display-json.php";
  const char* json = payload.c_str();
  if (payload.startsWith("Starting APRS ")) {
    json = strchr(json, '{');
    if (!json) return false;
  }
#if DISPLAY_BACKEND_IS_DESKTOP
  Object root(json);
  size_t pos = desktopDataJsonSkipWs(root, 0);
  if (pos == root.size() || root[pos] != '{') return false;
#else
  DynamicJsonDocument filter(2048);
  for (const char* key : {"ok","api","callsign","network_name","radio_status","reflector_status",
                          "reflector_host","hs_lat","hs_lon","system","modules","logics","last_heard"})
    filter[key] = true;
  for (const char* key : {"default","active","monitor"}) filter["tg"][key] = true;
  DynamicJsonDocument doc(24576);
  auto err = deserializeJson(doc, json, DeserializationOption::Filter(filter));
  if (err) { lastError = String("DL3EL JSON: ") + err.c_str(); return false; }
  Object root = doc.as<JsonObjectConst>();
#endif
  Array heard = items(root, "last_heard");
  if (field(root, "ok") != "true" || missing(heard)) return false;
  const String oldRadio = svxlinkRadioStatus, oldTg = svxlinkActiveTg;
  status(root);
  int count = 0;
  bool changed = false;
  bool live = false;
  objects(heard, [&](const Object& item) {
    if (count >= MAX_HEARD) return;
    HeardRecord r;
    String call = field(item, "callsign");
    if (!call.length()) call = field(item, "station");
    r.callsign = normalizeHamCallsign(call);
    if (!r.callsign.length()) return;
    r.timeUtc = field(item, "time_local");
    if (!r.timeUtc.length()) r.timeUtc = field(item, "time");
    r.name = field(item, "fname");
    r.mode = "SVXLink";
    r.src = field(item, "src");
    if (!r.src.length()) r.src = "SVXRef";
    r.target = field(item, "target");
    if (!r.target.length() && field(item, "talkgroup").length()) r.target = "TG " + field(item, "talkgroup");
    r.targetName = field(item, "target_name");
    if (!r.targetName.length()) r.targetName = field(item, "talkgroup_name");
    r.valid = true;
    applyRadioIdCacheToRecord(r, false);
    if (!count) live = field(item, "tx").equalsIgnoreCase("ON") &&
      !svxlinkRadioStatus.equalsIgnoreCase("Listening") && !svxlinkSystemText.equalsIgnoreCase("Stopped");
    if (!sameRecord(heardList[count], r)) changed = true;
    heardList[count++] = r;
  });
  if (count != heardCount) changed = true;
  if (count < heardCount) lastHeardPageIndex = 0;
  for (int i = count; i < heardCount; ++i) heardList[i] = HeardRecord();
  heardCount = count;
  if (live) {
    if (!sameRecord(liveRecord, heardList[0])) {
      updateSessionInfoFromRecord(heardList[0]);
      changed = true;
    }
    liveRecord = heardList[0];
    liveRecordMillis = millis();
  } else {
    liveRecord = HeardRecord();
    liveRecordMillis = 0;
  }
  if (changed && count) queueRadioIdLookupForRecord(heardList[0]);
  if (changed || oldRadio != svxlinkRadioStatus || oldTg != svxlinkActiveTg) noteScreenActivity(false);
  svxlinkLastSuccessMillis = millis();
  lastError = "";
  setFooterText(count ? "SVXLink updated" : "SVXLink connected, no calls", false);
  requestRedraw();
  return true;
}
}
