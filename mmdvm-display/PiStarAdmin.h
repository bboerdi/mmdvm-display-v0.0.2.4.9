#pragma once
#include "DashboardJson.h"
#if DISPLAY_BACKEND_IS_DESKTOP
#if defined(PISTAR_USE_CURL)
#include <curl/curl.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#endif
#else
#include <Preferences.h>
#endif

namespace PiStarAdmin {
using namespace DashboardJson;
struct Access {
  String origin, user, password, ca;
};
static Access access;
static bool importBlocked=false;

static bool decode(String text, Access& a) {
  text.replace("\r\n","\n");
  int i=text.indexOf('\n'), j=text.indexOf('\n',i+1), k=text.indexOf('\n',j+1);
  if (i<9 || j<=i+1 || k<=j+1 || text.length()>8000) return false;
  String origin=text.substring(0,i);
  if (!origin.startsWith("https://")) return false;
  for (int n=8;n<i;n++) if (!isalnum((unsigned char)origin[n]) && !strchr(".-:",origin[n])) return false;
  String ca=trimSafe(text.substring(k+1));
  if (!ca.startsWith("-----BEGIN CERTIFICATE-----") || !ca.endsWith("-----END CERTIFICATE-----") ||
      ca.indexOf("PRIVATE KEY")>=0) return false;
  a.origin=origin;
  a.user=text.substring(i+1,j);
  a.password=text.substring(j+1,k);
  a.ca=ca+"\n";
  return true;
}

static void load() {
  String raw;
#if DISPLAY_BACKEND_IS_DESKTOP
#if defined(PISTAR_USE_CURL)
  const char* home=getenv("HOME");
  if (!home || !*home) return;
  std::string path=std::string(home)+"/.config/mmdvm-display/pistar-admin.txt";
  int fd=open(path.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);
  if (fd<0) return;
  struct stat st{};
  if (!fstat(fd,&st) && S_ISREG(st.st_mode) && st.st_uid==geteuid() &&
      !(st.st_mode&0077) && st.st_size>0 && st.st_size<=8000) {
    std::string buf(st.st_size,'\0');
    if (read(fd,&buf[0],buf.size())==st.st_size) raw=String(buf);
  }
  close(fd);
#endif
#else
  Preferences prefs;
  const char* path="/pistar-admin.txt";
  if (storageExists(path)) {
    File file=storageOpen(path,FILE_READ);
    if (file && file.size()<=8000) raw=file.readString();
    file.close();
    if (!storageRemove(path)) {
      importBlocked=true;
      Serial.println("Remove pistar-admin.txt from storage and restart");
      return;
    }
    if (!prefs.begin("mcp-control",false)) return;
    if (trimSafe(raw)=="CLEAR") prefs.clear();
    else {
      Access check;
      if (!decode(raw,check) || prefs.putBytes("account",raw.c_str(),raw.length())!=raw.length()) {
        Serial.println("MCP profile import failed");
        prefs.end();
        return;
      }
    }
    prefs.end();
  }
  if (!prefs.begin("mcp-control",true)) return;
  size_t size=prefs.getBytesLength("account");
  if (size>0 && size<=8000) {
    std::unique_ptr<char[]> bytes(new (std::nothrow) char[size+1]);
    if (bytes && prefs.getBytes("account",bytes.get(),size)==size) {
      bytes[size]=0;
      raw=String(bytes.get());
    } else raw="";
  } else raw="";
  prefs.end();
#endif
  decode(raw,access);
}

static bool ready() {
  return normalizedBackend()=="pistaros" && access.origin.length() && access.origin==piStarOsOrigin();
}

struct Reply {
  int code=0;
  String body, cookie;
};
static bool validCookie(const String& pair) {
  const String prefix="__Host-pistar-";
  int eq=pair.indexOf('=');
  if (!pair.startsWith(prefix) || eq!=(int)prefix.length()+8 || pair.length()!=size_t(eq+65)) return false;
  for (size_t i=prefix.length(); i<pair.length(); ++i)
    if ((int)i!=eq && !isxdigit((unsigned char)pair[i])) return false;
  return true;
}
static void capture(Reply& r, String line) {
  int end=line.indexOf(';');
  if (end>=0) line.remove(end);
  line.trim();
  if (validCookie(line)) r.cookie=line;
}
#if DISPLAY_BACKEND_IS_DESKTOP && defined(PISTAR_USE_CURL)
static size_t readBody(char* p,size_t size,size_t n,void* arg) {
  Reply& r=*static_cast<Reply*>(arg);
  if (r.body.length()+size*n>262144) return 0;
  r.body+=String(std::string(p,size*n));
  return size*n;
}
static size_t readHeader(char* p,size_t size,size_t n,void* arg) {
  std::string h(p,size*n);
  if (h.size()>11 && !strncasecmp(h.c_str(),"Set-Cookie:",11))
    capture(*static_cast<Reply*>(arg),String(h.substr(11)));
  return size*n;
}
#endif

static void request(const char* path, const String& cookie, const String& post, Reply& r) {
  r=Reply();
  String url=access.origin+path;
  const bool login=!strcmp(path,"/login");
  const bool write=login || post.length();
  const char* mime=login?"application/x-www-form-urlencoded":"application/json";
#if DISPLAY_BACKEND_IS_DESKTOP
#if defined(PISTAR_USE_CURL)
  CURL* c=curl_easy_init();
  if (!c) return;
  curl_blob cert{(void*)access.ca.c_str(),access.ca.length(),CURL_BLOB_NOCOPY};
  curl_slist* headers=curl_slist_append(nullptr,"X-Requested-With: XMLHttpRequest");
  if (write) headers=curl_slist_append(headers,(String("Content-Type: ")+mime).c_str());
  curl_easy_setopt(c,CURLOPT_URL,url.c_str());
  curl_easy_setopt(c,CURLOPT_PROXY,"");
  curl_easy_setopt(c,CURLOPT_TIMEOUT,18L);
  curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,5L);
  curl_easy_setopt(c,CURLOPT_HTTPHEADER,headers);
  curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,readBody);
  curl_easy_setopt(c,CURLOPT_WRITEDATA,&r);
  curl_easy_setopt(c,CURLOPT_HEADERFUNCTION,readHeader);
  curl_easy_setopt(c,CURLOPT_HEADERDATA,&r);
  if (cookie.length()) curl_easy_setopt(c,CURLOPT_COOKIE,cookie.c_str());
  if (write) curl_easy_setopt(c,CURLOPT_POSTFIELDS,post.c_str());
  if (curl_easy_setopt(c,CURLOPT_CAINFO_BLOB,&cert)==CURLE_OK && curl_easy_perform(c)==CURLE_OK) {
    long status=0;
    curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&status);
    r.code=(int)status;
  }
  curl_easy_cleanup(c);
  curl_slist_free_all(headers);
#endif
#else
  WiFiClientSecure client;
  client.setCACert(access.ca.c_str());
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(18000);
  http.setReuse(false);
  if (!http.begin(client,url)) return;
  const char* keys[]={"Set-Cookie"};
  http.collectHeaders(keys,1);
  http.addHeader("X-Requested-With","XMLHttpRequest");
  if (cookie.length()) http.addHeader("Cookie",cookie);
  if (write) http.addHeader("Content-Type",mime);
  r.code=write ? http.POST(post) : http.GET();
  if (login) capture(r,http.header("Set-Cookie"));
  if (r.code==200 && http.getSize()<=262144) r.body=http.getString();
  http.end();
#endif
}

struct Mode { const char* label; const char* key; const char* gateway; const char* parrot; };
static const Mode modes[]={
  {"DMR","dmrEnable","dmrgateway",nullptr},
  {"DSTAR","dstarEnable","dstargateway",nullptr},
  {"YSF","ysfEnable","ysfgateway","ysfparrot"},
  {"P25","p25Enable","p25gateway","p25parrot"},
  {"NXDN","nxdnEnable","nxdngateway","nxdnparrot"}
};

#if DISPLAY_BACKEND_IS_DESKTOP
static String scalar(const Object& obj,const char* key) {
  size_t i=desktopDataJsonSkipWs(obj,0);
  if (i>=obj.size() || obj[i++]!='{') return "";
  while ((i=desktopDataJsonSkipWs(obj,i))<obj.size()) {
    String name,value;
    if (obj[i]!='"' || !desktopDataJsonReadStringAt(obj,i,name,&i)) return "";
    i=desktopDataJsonSkipWs(obj,i);
    if (i>=obj.size() || obj[i++]!=':') return "";
    i=desktopDataJsonSkipWs(obj,i);
    if (i>=obj.size()) return "";
    if (obj[i]=='{' || obj[i]=='[') {
      Object nested;
      if (!desktopDataJsonExtractContainerAt(obj,i,obj[i],obj[i]=='{'?'}':']',nested)) return "";
      i+=nested.size();
    } else if (!desktopDataJsonReadValueAt(obj,i,value,&i)) return "";
    if (name==key) return value=="null"?String(""):value;
    i=desktopDataJsonSkipWs(obj,i);
    if (i>=obj.size() || obj[i++]!=',') return "";
  }
  return "";
}
#else
static String scalar(Object obj,const char* key) { return field(obj,key); }
#endif

static bool plan(const String& json,const Mode& mode,bool enable,String& post,String& msg) {
  post="";
  msg="Check MCP mode configuration";
#if DISPLAY_BACKEND_IS_DESKTOP
  Object root((std::string)json);
  if (root.empty() || root.front()!='{' || root.find_last_not_of(" \r\n\t")!=root.rfind('}')) return false;
#else
  JsonDocument filter,doc;
  filter["hwInterface"]=true;
  filter["modemClass"]=true;
  for (const char* k:{"key","enabled","gatewaySwitch","modemClass","bridges"}) filter["modes"][0][k]=true;
  if (deserializeJson(doc,json,DeserializationOption::Filter(filter))) return false;
  Object root=doc.as<JsonObjectConst>();
#endif
  String hw=scalar(root,"hwInterface");
  if (hw.length() && hw!="mmdvmhost") { msg="Use MCP for this radio interface"; return false; }
  String modem=scalar(root,"modemClass");
  if (!modem.length()) modem="mmdvm";
  int matches=0;
  bool current=false,managed=false,blocked=false;
  objects(items(root,"modes"),[&](const Object& entry) {
    String key=scalar(entry,"key"), state=scalar(entry,"enabled");
    if (key==mode.key && (state=="true" || state=="false")) {
      ++matches;
      current=state=="true";
      managed=scalar(entry,"gatewaySwitch").length()>0;
      bool restricted=false,supported=false;
      values(items(entry,"modemClass"),[&](const String& v){restricted=true;if(v==modem) supported=true;});
      if (enable && restricted && !supported) blocked=true;
    }
    objects(items(entry,"bridges"),[&](const Object& bridge) {
      if (scalar(bridge,"enabled")=="true" &&
          (key==mode.key || (enable && scalar(bridge,"conflictsWith")==mode.key))) blocked=true;
    });
  });
  if (matches!=1) return false;
  if (current==enable) { msg="Already set in MCP"; return true; }
  if (blocked) { msg="Check modem or bridges in MCP"; return false; }
  post=String("{\"radio\":{\"")+mode.key+"\":\""+(enable?"1":"0")+"\"}";
  if (!managed) {
    const char* flag=enable?"true":"false";
    post+=String(",\"services\":{\"")+mode.gateway+"\":"+flag;
    if (mode.parrot) post+=String(",\"")+mode.parrot+"\":"+flag;
    post+="}";
  }
  post+="}";
  return true;
}

static bool applied(const String& json) {
#if DISPLAY_BACKEND_IS_DESKTOP
  Object obj((std::string)json);
  String errors(items(obj,"errors"));
  errors.replace(" ",""); errors.replace("\n",""); errors.replace("\t",""); errors.replace("\r","");
  if (scalar(obj,"status")!="ok" || obj.empty() || obj.front()!='{' ||
      obj.find_last_not_of(" \r\n\t")!=obj.rfind('}')) return false;
  size_t i=obj.find("\"errors\"");
  if (i==std::string::npos) return true;
  i=obj.find(':',i);
  if (i==std::string::npos) return false;
  i=desktopDataJsonSkipWs(obj,i+1);
  return i<obj.size() && (obj.compare(i,4,"null")==0 || (obj[i]=='[' && errors=="[]"));
#else
  JsonDocument doc;
  if (deserializeJson(doc,json) || doc["status"]!="ok") return false;
  return doc["errors"].isNull() || (doc["errors"].is<JsonArray>() && !doc["errors"].size());
#endif
}

static bool change(const String& label,bool enable,String& msg) {
  msg="Check Pi-Star OS access";
  if (!ready()) return false;
  const Mode* mode=nullptr;
  for (const auto& m:modes) if (label==m.label) mode=&m;
  if (!mode) return false;
  NetworkGuard guard(NETWORK_LOCK_TIMEOUT_MS);
  if (!guard) { msg="Network busy"; return false; }
  Reply r;
  request("/login","",String("username=")+urlEncodeComponent(access.user)+"&password="+urlEncodeComponent(access.password),r);
  if ((r.code!=302 && r.code!=303) || !r.cookie.length()) {
    msg=r.code==429?"MCP login rate limited":r.code<=0?"Check TLS certificate, clock and host":"MCP login failed";
    return false;
  }
  String cookie=r.cookie;
  String post;
  request("/admin/api/modes/config",cookie,"",r);
  bool ok=r.code==200 && plan(r.body,*mode,enable,post,msg);
  if (ok && post.length() && !ready()) { msg="Host changed"; ok=false; }
  if (ok && post.length()) {
    request("/admin/api/apply",cookie,post,r);
    ok=r.code==200 && applied(r.body);
    if (!ok) msg=r.code==409?"MCP configuration conflict":"Apply unconfirmed - check MCP";
    else {
      request("/admin/api/modes/config",cookie,"",r);
      ok=r.code==200 && plan(r.body,*mode,enable,post,msg) && !post.length();
      msg=ok?label+String(enable?" enabled":" disabled"):String("Verify mode in MCP");
    }
  }
  request("/logout",cookie,"{}",r);
  return ok;
}
}
