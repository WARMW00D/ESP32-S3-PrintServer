#pragma once
// Read-only SNMP discovery subset (SNMPv1/v2c GET/GETNEXT, public).
// No SET, no USB I/O in request handling, bounded datagrams.
#include <stdint.h>
#include <stddef.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>

namespace printerdiscovery {
inline std::string deviceId(const uint8_t* b, size_t n) {
  if (n < 2) return {};
  size_t len=(size_t(b[0])<<8)|b[1];
  if (len<3 || len>n || len>1024) return {};
  while (len>2 && b[len-1]==0) --len;
  for(size_t i=2;i<len;++i) if(b[i]<32 || b[i]>126) return {};
  std::string id(reinterpret_cast<const char*>(b+2),len-2);
  if ((id.find("MFG:")==std::string::npos && id.find("MANUFACTURER:")==std::string::npos) ||
      (id.find("MDL:")==std::string::npos && id.find("MODEL:")==std::string::npos)) return {};
  return id;
}
using Bytes=std::vector<uint8_t>;
using Oid=std::vector<uint32_t>;
struct View {
  const uint8_t* p;
  size_t n;
  bool item(uint8_t& tag,View& v) {
    if(n<2) return false;
    tag=*p++; size_t len=*p++; n-=2;
    if(len&128) {
      size_t count=len&127; if(!count || count>2 || count>n) return false;
      len=0; while(count--){len=(len<<8)|*p++;--n;}
    }
    if(len>n) return false;
    v={p,len};p+=len;n-=len;return true;
  }
  bool get(uint8_t want,View& v){uint8_t t;return item(t,v)&&t==want;}
};
inline void append(Bytes& a,const Bytes& b){a.insert(a.end(),b.begin(),b.end());}
inline Bytes tlv(uint8_t t,const Bytes& b){
  Bytes o={t}; size_t n=b.size();
  if(n<128)o.push_back(uint8_t(n));
  else if(n<256){o.push_back(0x81);o.push_back(uint8_t(n));}
  else{o.push_back(0x82);o.push_back(uint8_t(n>>8));o.push_back(uint8_t(n));}
  append(o,b);return o;
}
inline Bytes integer(uint32_t n,uint8_t tag=2){
  Bytes b={uint8_t(n)};while((n>>=8))b.insert(b.begin(),uint8_t(n));
  if(b.front()&128)b.insert(b.begin(),0);
  return tlv(tag,b);
}
inline Bytes str(const char* s){return tlv(4,Bytes(s,s+strlen(s)));}
inline void subid(Bytes& o,uint32_t n){
  uint8_t tmp[5];size_t i=0;tmp[i++]=n&127;
  while((n>>=7))tmp[i++]=uint8_t((n&127)|128);
  while(i)o.push_back(tmp[--i]);
}
inline Bytes oid(const Oid& o){
  Bytes b;if(o.size()<2)return {};
  subid(b,o[0]*40+o[1]);for(size_t i=2;i<o.size();++i)subid(b,o[i]);return tlv(6,b);
}
inline bool parseOid(View v,Oid& o){
  uint32_t n=0;unsigned count=0;bool first=true;
  while(v.n){uint8_t b=*v.p++;--v.n;
    if(count++>=5 || n>(UINT32_MAX>>7))return false;
    n=(n<<7)|(b&127);
    if(!(b&128)){
      if(first){uint32_t a=n<40?0:n<80?1:2;o.push_back(a);o.push_back(n-a*40);first=false;}
      else o.push_back(n);
      n=0;count=0;if(o.size()>32)return false;
    }
  }
  return !first&&!count;
}
struct Info {const char* model;const char* serial;const char* id;bool ready;bool busy;int status;};
struct Entry {Oid key;Bytes value;};
inline Bytes respond(const uint8_t* data,size_t n,const Info& info){
  if(n>1472)return {};
  View in{data,n},msg{},version{},community{},pdu{},req{},error{},index{},list{};
  uint8_t op=0;
  if(!in.get(0x30,msg)||in.n||!msg.get(2,version)||version.n!=1||version.p[0]>1||
     !msg.get(4,community)||community.n!=6||memcmp(community.p,"public",6)||
     !msg.item(op,pdu)||msg.n||(op!=0xA0&&op!=0xA1)||
     !pdu.get(2,req)||!req.n||req.n>4||!pdu.get(2,error)||!pdu.get(2,index)||
     !pdu.get(0x30,list)||pdu.n)return {};
  std::vector<Entry> entries;
  auto add=[&](Oid key,Bytes value){entries.push_back({key,value});};
  auto ppm=[&](std::initializer_list<uint32_t> tail,Bytes value){Oid key={1,3,6,1,4,1,2699,1,2,1};key.insert(key.end(),tail);add(key,value);};
  add({1,3,6,1,2,1,1,1,0},str(info.model));
  add({1,3,6,1,2,1,1,5,0},str(info.model));
  add({1,3,6,1,2,1,25,3,2,1,2,1},oid({1,3,6,1,2,1,25,3,1,5}));
  add({1,3,6,1,2,1,25,3,2,1,3,1},str(info.model));
  add({1,3,6,1,2,1,25,3,2,1,5,1},integer(info.ready?2:5));
  add({1,3,6,1,2,1,25,3,5,1,1,1},integer(info.ready?(info.busy?4:3):1));
  Bytes printerError={uint8_t(info.status>=0 && (info.status&0x20)?0x40:0),0};
  if(info.status>=0 && !(info.status&0x10))printerError[0]|=0x02; // offline
  if(info.status>=0)add({1,3,6,1,2,1,25,3,5,1,2,1},tlv(4,printerError));
  add({1,3,6,1,2,1,43,5,1,1,16,1},str(info.model));
  add({1,3,6,1,2,1,43,5,1,1,17,1},str(info.serial));
  ppm({1,1,0},str("en"));ppm({1,2,0},integer(1,0x42));ppm({1,3,0},integer(1,0x42));
  ppm({2,1,1,2,1},str(info.model));ppm({2,1,1,3,1},str(info.id));
  ppm({2,1,1,4,1},integer(1));ppm({2,1,1,5,1},integer(1));ppm({2,1,1,6,1},integer(1));
  ppm({2,1,1,7,1},str("public"));ppm({2,1,1,8,1},integer(1));
  ppm({3,1,1,2,1,1},integer(info.ready?1:2));ppm({3,1,1,3,1,1},str("RAW"));
  ppm({3,1,1,4,1,1},str(""));ppm({3,1,1,5,1,1},integer(11));
  ppm({3,1,1,6,1,1},integer(9100));ppm({3,1,1,7,1,1},integer(2));
  ppm({3,1,1,8,1,1},integer(0));ppm({3,1,1,9,1,1},integer(2));
  std::sort(entries.begin(),entries.end(),[](const Entry&a,const Entry&b){return a.key<b.key;});
  Bytes result,original;unsigned vars=0,err=0,errIndex=0;
  while(list.n){
    View vb{},key{},value{};uint8_t tag;
    if(++vars>16||!list.get(0x30,vb)||!vb.get(6,key)||!vb.item(tag,value)||vb.n||tag!=5||value.n)return {};
    Oid k;if(!parseOid(key,k))return {};
    Bytes old=oid(k);append(old,tlv(5,{}));append(original,tlv(0x30,old));
    auto it=std::find_if(entries.begin(),entries.end(),[&](const Entry&e){return op==0xA1?k<e.key:k==e.key;});
    Bytes out;
    if(it==entries.end()){
      if(version.p[0]==0&&!err){err=2;errIndex=vars;}
      out=oid(k);append(out,tlv(op==0xA1?0x82:0x80,{}));
    }else{out=oid(it->key);append(out,it->value);}
    append(result,tlv(0x30,out));
  }
  if(err)result=original;
  Bytes payload=tlv(2,Bytes(req.p,req.p+req.n));append(payload,integer(err));append(payload,integer(errIndex));append(payload,tlv(0x30,result));
  Bytes response=integer(version.p[0]);append(response,str("public"));append(response,tlv(0xA2,payload));response=tlv(0x30,response);
  if(response.size()>1472)return {}; // bounded UDP reply
  return response;
}
} // namespace printerdiscovery
