#pragma once

namespace DashboardJson {
#if DISPLAY_BACKEND_IS_DESKTOP
using Object = std::string;
static Object child(const Object& obj, const char* key) {
  Object out;
  desktopDataJsonGetObject(obj, key, out);
  return out;
}
static String field(const Object& obj, const char* key) {
  String v;
  if (!desktopDataJsonGetValue(obj, key, v) || v == "null") return "";
  return trimSafe(v);
}
#else
using Object = JsonObjectConst;
static Object child(Object obj, const char* key) {
  return obj[key].as<JsonObjectConst>();
}
static String field(Object obj, const char* key) {
  JsonVariantConst value = obj[key];
  if (value.isNull() || value.is<JsonObjectConst>() || value.is<JsonArrayConst>()) return "";
  return trimSafe(value.as<String>());
}
#endif

}

namespace DashboardJson {
#if DISPLAY_BACKEND_IS_DESKTOP
using Array = std::string;
static Array items(const Object& obj, const char* key) {
  Array out;
  desktopDataJsonGetArray(obj, key, out);
  return out;
}
static bool missing(const Array& a) { return a.empty(); }
template<typename Fn>
static void objects(const Array& arr, Fn fn) {
  size_t pos = 0;
  Object item;
  while (desktopDataJsonNextObject(arr, pos, item)) fn(item);
}
template<typename Fn>
static void values(const Array& arr, Fn fn) {
  size_t pos = 1;
  while ((pos = desktopDataJsonSkipWs(arr, pos)) < arr.size() && arr[pos] != ']') {
    String value;
    if (!desktopDataJsonReadValueAt(arr, pos, value, &pos)) break;
    fn(value);
    pos = desktopDataJsonSkipWs(arr, pos);
    if (pos >= arr.size() || arr[pos] != ',') break;
    ++pos;
  }
}
#else
using Array = JsonArrayConst;
static Array items(Object obj, const char* key) { return obj[key].as<JsonArrayConst>(); }
static bool missing(Array a) { return a.isNull(); }
template<typename Fn>
static void objects(Array arr, Fn fn) {
  for (JsonObjectConst item : arr) fn(item);
}
template<typename Fn>
static void values(Array arr, Fn fn) {
  for (JsonVariantConst v : arr) if (!v.isNull()) fn(v.as<String>());
}
#endif

}
