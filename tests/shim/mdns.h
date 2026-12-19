#pragma once
using esp_err_t = int;
inline unsigned mdnsRemoveCalls = 0;
inline esp_err_t mdns_service_remove(const char*,const char*) { ++mdnsRemoveCalls; return 0; }
inline esp_err_t mdns_service_subtype_add_for_host(const char*,const char*,const char*,const char*,const char*) { return 0; }


inline std::string mdnsLastInstance;
inline esp_err_t mdns_service_add(const char* name,const char*,const char*,uint16_t,void*,size_t) { mdnsLastInstance=name;return 0; }
