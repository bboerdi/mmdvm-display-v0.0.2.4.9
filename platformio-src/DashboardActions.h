#pragma once

namespace DashboardActions {
static bool parse(String command, String& action, String& value, String& expected) {
  command.trim();
  action = "dtmf";
  if (command.startsWith("echo ")) {
    int pos = command.indexOf('>');
    if (pos < 0) return false;
    String fifo = trimSafe(command.substring(pos + 1));
    if (fifo != "/tmp/svxlink_dtmf" && fifo != "/tmp/dtmf_svx") return false;
    command = trimSafe(command.substring(5, pos));
    if (command.length() >= 2 && (command[0] == '"' || command[0] == 39) &&
        command[0] == command[command.length()-1])
      command = command.substring(1, command.length()-1);
  } else {
    int pos = command.indexOf(':');
    if (pos >= 0) {
      action = command.substring(0, pos);
      command = trimSafe(command.substring(pos+1));
    }
  }
  if (!command.length() || command.length() > 64) return false;
  value = command;
  value.toUpperCase();
  for (size_t i = 0; i < value.length(); ++i) {
    char c = value[i];
    if (c >= '0' && c <= '9') continue;
    if (action != "dtmf" || !strchr("ABCD*#", c)) return false;
  }
  if (action == "dtmf") expected = value;
  else if (action == "active_tg") expected = "*91" + value + "#";
  else if (action == "link_tg") expected = "91" + value + "#";
  else if (action == "monitor_tg") expected = "94" + value + "#";
  else return false;
  return true;
}

static bool acknowledged(String body, const String& expected, bool alpine) {
  const char* key = alpine ? "cmd" : "command";
  body.trim();
#if DISPLAY_BACKEND_IS_DESKTOP
  String ok, command;
  std::string json = (std::string)body;
  return body.startsWith("{") && body.endsWith("}") &&
         desktopDataJsonGetValue(json, "ok", ok) && ok == "true" &&
         desktopDataJsonGetValue(json, key, command) && command == expected;
#else
  JsonDocument reply;
  return !deserializeJson(reply, body) && reply["ok"] == true &&
         reply[key].as<String>() == expected;
#endif
}

static bool send(const String& command, String& message) {
  String action, value, expected;
  message = "SVXLink: use dtmf: or a TG preset";
  if (!parse(command, action, value, expected)) return false;
  String url = svxlinkApiUrl();
  message = "Check SVXLink dashboard URL";
  if (!url.startsWith("https://") && !url.startsWith("http://")) return false;
  const bool alpine = cfg.svxlinkDashboard == "dc9vq";
  if (alpine && expected.length() > 32) {
    message = "DC9VQ: maximum 32 DTMF digits";
    return false;
  }
  if (alpine) url += "?a=dtmf";
  NetworkGuard guard(NETWORK_LOCK_TIMEOUT_MS);
  if (!guard) { message = "Network busy"; return false; }
  WiFiClient plain;
  WiFiClientSecure secure;
  HTTPClient http;
  http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
  http.setTimeout(HTTP_READ_TIMEOUT_MS);
  http.setReuse(false);
  http.useHTTP10(true);
  if (url.startsWith("https://")) {
    secure.setInsecure();
    if (!http.begin(secure, url)) return false;
  } else if (!http.begin(plain, url)) return false;
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  String form = alpine ? "cmd=" + urlEncodeComponent(expected)
                       : "action=" + action + "&value=" + urlEncodeComponent(value);
  int code = http.POST(form);
  bool accepted = code == 200 && http.getSize() <= 4096 && acknowledged(http.getString(), expected, alpine);
  http.end();
  if (alpine && (code == 401 || code == 403)) {
    message = "DC9VQ: display not authorized for DTMF";
    return false;
  }
  if (!accepted) {
    message = code == 200 ? String("SVXLink did not confirm DTMF") : String("SVXLink request failed: ") + String(code);
    return false;
  }
  message = "SVXLink accepted " + expected;
  lastPoll = 0;
  nextFetchHeard = false;
  return true;
}
}
