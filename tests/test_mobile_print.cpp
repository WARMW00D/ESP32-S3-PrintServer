#include <cstring>
#include <cassert>
#include <iostream>
#include <fstream>
#include "MobilePrint.h"
#include "PrinterDiscovery.h"
using namespace mobileprint;
std::vector<uint8_t> printed;
bool usbReady=true, usbOk=true, flushOk=true, active=false;
size_t writes=0;
bool writer(const uint8_t *p,size_t n) { if(!usbOk)return false;++writes;printed.insert(printed.end(),p,p+n);return true; }
// Decode PwgRaster's PCL rows: ESC*b#Y skips white rows, ESC*b#W carries one
// PackBits (method 2) row that PCL zero-fills to the full width.
std::vector<std::vector<uint8_t>> pclRows(const std::vector<uint8_t>&pcl,size_t width){
  std::vector<std::vector<uint8_t>> rows;size_t i=0;
  while(i+3<pcl.size()){
    if(pcl[i]==27&&pcl[i+1]=='*'&&pcl[i+2]=='b'){
      size_t j=i+3;unsigned n=0;while(j<pcl.size()&&isdigit(pcl[j]))n=n*10+(pcl[j++]-'0');
      assert(j<pcl.size());char c=char(pcl[j]);
      if(c=='Y'){for(unsigned k=0;k<n;++k)rows.emplace_back(width,0);i=j+1;continue;}
      if(c=='M'){assert(n==2);i=j+1;continue;}
      if(c=='W'){std::vector<uint8_t> row;size_t p=j+1,end=p+n;assert(end<=pcl.size());
        while(p<end){uint8_t ctl=pcl[p++];assert(ctl!=128);if(ctl<128){row.insert(row.end(),pcl.begin()+p,pcl.begin()+p+ctl+1);p+=ctl+1;}else row.insert(row.end(),size_t(257-ctl),pcl[p++]);}
        assert(p==end&&row.size()<=width&&!row.empty());row.resize(width,0);rows.push_back(row);i=end;continue;}
    }
    ++i;
  }
  return rows;
}
bool ready(){return usbReady;}
bool flush(){return flushOk;}
void activity(bool v){active=v;}
void put32(std::vector<uint8_t> &v,size_t p,uint32_t n){for(int i=3;i>=0;--i){v[p+i]=n;n>>=8;}}
std::vector<uint8_t> page(uint32_t depth=1,uint32_t color=18,uint32_t dpi=300,bool duplex=false,bool tumble=false) {
  std::vector<uint8_t> p(1796);
  put32(p,272,duplex?1:0);put32(p,276,dpi);put32(p,280,dpi);put32(p,340,1);put32(p,368,tumble?1:0);
  const uint32_t width=dpi==600?4960:2480,height=dpi==600?7016:3508;
  put32(p,372,width);put32(p,376,height);put32(p,384,depth);put32(p,388,depth);
  const uint32_t count=(width*depth+7)/8;
  put32(p,392,count);put32(p,400,color);put32(p,420,1);
  for(unsigned y=0;y<height;) {
    unsigned repeat=std::min(256u,height-y);p.push_back(repeat-1);
    unsigned left=count;
    while(left){unsigned run=std::min(128u,left);p.push_back(run-1);p.push_back(color==3?0:255);left-=run;}
    y+=repeat;
  }
  return p;
}
std::vector<uint8_t> raster(uint32_t depth=1,uint32_t color=18,uint32_t dpi=300,bool duplex=false,bool tumble=false){std::vector<uint8_t> v={'R','a','S','2'};auto p=page(depth,color,dpi,duplex,tumble);v.insert(v.end(),p.begin(),p.end());return v;}
void decode(const std::vector<uint8_t>&v,PwgRaster&d){for(uint8_t b:v){while(d.pending())assert(d.drain());assert(d.feed(b));}while(d.pending())assert(d.drain());}
Response request(uint16_t op,uint32_t jobId=0){Request q;q.id=42;Response r(q,op);r.text(0x45,"printer-uri","ipp://192.168.4.1:631/ipp/print");if(jobId)r.integer("job-id",jobId);return r;}
std::shared_ptr<Socket> send(const std::vector<uint8_t>&body,bool chunked=false,bool expect=false) {
  auto p=std::make_shared<Socket>();
  std::string h="POST /ipp/print HTTP/1.1\r\nContent-Type: application/ipp\r\n";
  h+=chunked?"Transfer-Encoding: chunked\r\n":"Content-Length: "+std::to_string(body.size())+"\r\n";
  if(expect) h+="Expect: 100-continue\r\n";
  h+="\r\n";
  p->input.assign(h.begin(),h.end());
  if(chunked){for(size_t pos=0;pos<body.size();){size_t n=std::min(size_t(113),body.size()-pos);char b[32];int l=snprintf(b,sizeof(b),"%zx\r\n",n);p->input.insert(p->input.end(),b,b+l);p->input.insert(p->input.end(),body.begin()+pos,body.begin()+pos+n);p->input.push_back('\r');p->input.push_back('\n');pos+=n;}const char *end="0\r\n\r\n";p->input.insert(p->input.end(),end,end+strlen(end));}
  else p->input.insert(p->input.end(),body.begin(),body.end());
  WiFiServer::incoming.push_back(p);return p;
}
void run(Server &s,const std::shared_ptr<Socket>&p){for(unsigned i=0;i<30000&&p->open;++i){s.poll();++testMillis;}assert(!p->open);}
uint16_t responseStatus(const Socket&p){std::string s(p.output.begin(),p.output.end());size_t pos=s.find("HTTP/1.1 200 OK");assert(pos!=s.npos);pos=s.find("\r\n\r\n",pos)+4;assert(pos+8<=s.size());return be16(p.output.data()+pos+2);}
std::vector<uint8_t> printBody(){auto r=request(PrintJob);r.end();auto v=raster();r.bytes.insert(r.bytes.end(),v.begin(),v.end());return r.bytes;}
std::vector<uint8_t> makeUrf(bool color, unsigned pages=1) {
 std::vector<uint8_t> f={'U','N','I','R','A','S','T',0,0,0,0,(uint8_t)pages};
 for(unsigned p=0;p<pages;p++){
  std::vector<uint8_t> h(32);h[0]=color?24:8;h[1]=color?1:0;h[2]=1;h[3]=4;put32(h,12,2480);put32(h,16,3508);put32(h,20,300);
  f.insert(f.end(),h.begin(),h.end());
  for(unsigned y=0;y<3508;){unsigned r=std::min(256u,3508-y);f.push_back(r-1);for(unsigned x=0;x<2480;){unsigned n=std::min(128u,2480-x);f.push_back(n-1);f.push_back(255);if(color){f.push_back(0);f.push_back(0);}x+=n;}y+=r;}
 }
 return f;
}

int main(int argc,char **argv){
  PwgRaster d(writer);decode(raster(),d);assert(d.finish());assert(d.pages()==1);
  std::string pcl(printed.begin(),printed.end());assert(pcl.find("@PJL ENTER LANGUAGE=PCL")!=pcl.npos);assert(pcl.find("\033*r2330S")!=pcl.npos);
  // Every emitted row of an all-white image must remain white after polarity conversion.
  // An all-white page needs no raster rows at all: compression mode 2 is set and every row is skipped.
  assert(pcl.find("\033*b2M")!=pcl.npos);assert(pclRows(printed,292).empty());assert(pcl.find("\033*rB\f")!=pcl.npos);
  printed.clear();d.reset();decode(raster(1,3),d);assert(d.finish());
  d.reset();decode(raster(8,18),d);assert(d.finish());
  // DeviceK all-black must stay black, with unused trailing PCL bits cleared.
  printed.clear();d.reset();auto black=raster(1,3);
  for(size_t i=4+1796;i<black.size();){++i;for(int run=0;run<3;++run){++i;black[i++]=255;}}
  writes=0;decode(black,d);assert(d.finish());
  {auto rows=pclRows(printed,292);assert(rows.size()==3358);
   for(auto&r:rows){for(size_t k=0;k<291;++k)assert(r[k]==255);assert(r[291]==0xc0);}}
  // Rows are compressed and USB writes are batched instead of two per row.
  assert(printed.size()<3358*20);assert(writes<3358/10);
  // 600 dpi uses genuine double-sized input, doubled crop and matching PCL units.
  printed.clear();d.reset();decode(raster(8,18,600),d);assert(d.finish());
  pcl.assign(printed.begin(),printed.end());
  assert(pcl.find("\033&u600D\033*p0X\033*p150Y\033*t600R")!=pcl.npos);
  assert(pcl.find("\033*r4660S\033*r6716T")!=pcl.npos);
  assert(pclRows(printed,583).empty());
  // Mixed page: white rows are skipped with Raster Y Offset, black rows land on the same output row.
  {printed.clear();d.reset();std::vector<uint8_t> v={'R','a','S','2'};auto p=page(8,18);p.resize(1796);
   for(unsigned y=0;y<3508;++y){p.push_back(0);uint8_t g=(y>=1000&&y<1010)?0:255;unsigned left=2480;while(left){unsigned run=std::min(128u,left);p.push_back(run-1);p.push_back(g);left-=run;}}
   v.insert(v.end(),p.begin(),p.end());decode(v,d);assert(d.finish());auto rows=pclRows(printed,292);
   assert(rows.size()==1010-75);
   for(size_t y=0;y<rows.size();++y){bool black=y>=1000-75;for(size_t k=0;k<291;++k)assert(rows[y][k]==(black?255:0));assert(rows[y][291]==(black?0xc0:0));}}
  // Independent device ID parsing and SNMP v1 / v2c GET, GETNEXT and malformed packets.
  {
    using namespace printerdiscovery;
    const char* text="MFG:HP;MDL:CP2025;CMD:PCL;";
    Bytes raw={0,uint8_t(strlen(text)+2)};raw.insert(raw.end(),text,text+strlen(text));
    assert(deviceId(raw.data(),raw.size())==text);
    assert(modelFromId(text)=="CP2025");assert(modelFromId("MFG:HP;MODEL: HP Color LaserJet CP2025 ;")=="HP Color LaserJet CP2025");
    assert(deviceId(raw.data(),raw.size()-1).empty());
    const Oid key={1,3,6,1,4,1,2699,1,2,1,2,1,1,3,1};
    auto query=[&](uint8_t op,const Oid& k,uint8_t ver){
      Bytes pair=oid(k);append(pair,tlv(5,{}));
      Bytes pdu=integer(42);append(pdu,integer(0));append(pdu,integer(0));append(pdu,tlv(0x30,tlv(0x30,pair)));
      Bytes message=integer(ver);append(message,str("public"));append(message,tlv(op,pdu));return tlv(0x30,message);
    };
    Info info={"CP2025","123",text,true,false,0x18};
    // Replay the Windows TCP/IP port monitor's PPM discovery queries.
    // Parse the entire response; a wrong ASN.1 tag caused Windows to stop
    // after ppmPrinterNumberOfPorts without requesting the IEEE1284 ID.
    auto check=[&](uint8_t op,const Oid& requested,const Oid& expected,uint8_t valueTag,const Bytes& expectedValue) {
      auto q=query(op,requested,0);auto reply=respond(q.data(),q.size(),info);
      View root{reply.data(),reply.size()},msg{},ver{},community{},pdu{},req{},err{},idx{},list{},vb{},oidValue{},value{};
      assert(root.get(0x30,msg)&&!root.n&&msg.get(2,ver)&&msg.get(4,community)&&msg.get(0xA2,pdu)&&!msg.n);
      assert(pdu.get(2,req)&&req.n==1&&req.p[0]==42&&pdu.get(2,err)&&err.n==1&&err.p[0]==0&&pdu.get(2,idx)&&idx.n==1&&idx.p[0]==0);
      assert(pdu.get(0x30,list)&&!pdu.n&&list.get(0x30,vb)&&!list.n&&vb.get(6,oidValue));
      Oid actual;assert(parseOid(oidValue,actual)&&actual==expected);
      assert(vb.get(valueTag,value)&&!vb.n&&Bytes(value.p,value.p+value.n)==expectedValue);
    };
    const Oid ppmRoot={1,3,6,1,4,1,2699,1,2};
    const Oid lang={1,3,6,1,4,1,2699,1,2,1,1,1,0};
    const Oid printers={1,3,6,1,4,1,2699,1,2,1,1,2,0};
    const Oid name={1,3,6,1,4,1,2699,1,2,1,2,1,1,2,1};
    const Oid ports={1,3,6,1,4,1,2699,1,2,1,2,1,1,4,1};
    const Oid preferred={1,3,6,1,4,1,2699,1,2,1,2,1,1,5,1};
    const Oid protocol={1,3,6,1,4,1,2699,1,2,1,3,1,1,5,1,1};
    const Oid target={1,3,6,1,4,1,2699,1,2,1,3,1,1,6,1,1};
    check(0xA1,ppmRoot,lang,4,{'e','n'});
    check(0xA0,printers,printers,0x42,{1});
    check(0xA0,name,name,4,{'C','P','2','0','2','5'});
    check(0xA0,ports,ports,0x42,{1});
    check(0xA0,key,key,4,Bytes(text,text+strlen(text)));
    check(0xA0,preferred,preferred,2,{1});
    check(0xA0,protocol,protocol,2,{11});
    check(0xA0,target,target,2,{0x23,0x8c});
    for(uint8_t ver : {0,1}) {
      auto q=query(0xA0,key,ver);auto reply=respond(q.data(),q.size(),info);
      assert(std::search(reply.begin(),reply.end(),text,text+strlen(text))!=reply.end());
      assert(respond(q.data(),q.size()-1,info).empty());
      auto next=key;next.back()=0;q=query(0xA1,next,ver);reply=respond(q.data(),q.size(),info);
      assert(std::search(reply.begin(),reply.end(),text,text+strlen(text))!=reply.end());
      q=query(0xA3,key,ver);assert(respond(q.data(),q.size(),info).empty());
      q=query(0xA0,{1,3,6,1,2,1,1,2,0},ver);reply=respond(q.data(),q.size(),info);
      assert(!reply.empty());
      if(ver==1){
        Bytes pair=oid(next);append(pair,tlv(5,{}));
        Bytes pdu=integer(42);append(pdu,integer(0));append(pdu,integer(1));append(pdu,tlv(0x30,tlv(0x30,pair)));
        Bytes message=integer(1);append(message,str("public"));append(message,tlv(0xA5,pdu));q=tlv(0x30,message);
        reply=respond(q.data(),q.size(),info);
        assert(std::search(reply.begin(),reply.end(),text,text+strlen(text))!=reply.end());
      }
    }
  }
  // Independent PCL method 3 round trip, including extension bytes,
  // identical rows, maximum replacement length and output budget.
  {std::vector<uint8_t> seed(13980, 255), in=seed, packed(seed.size()*2);
   for(size_t offset : {size_t(0),size_t(30),size_t(31),size_t(286),size_t(541),size_t(13971)}) {
    in=seed; for(size_t i=offset;i<offset+9;++i)in[i]=uint8_t(i);
    size_t n=deltaRow(in.data(),seed.data(),seed.size(),packed.data(),packed.size());
    assert(n<=packed.size());
    auto back=seed;size_t p=0,at=0;
    while(p<n){uint8_t cmd=packed[p++];size_t off=cmd&31;
     if(off==31){uint8_t ext;do{assert(p<n);ext=packed[p++];off+=ext;}while(ext==255);}
     at+=off;size_t count=(cmd>>5)+1;assert(at+count<=back.size()&&p+count<=n);
     for(size_t j=0;j<count;++j)back[at++]=packed[p++];
    }
    assert(back==in);assert(deltaRow(in.data(),seed.data(),seed.size(),packed.data(),n-1)>n-1);
   }
   assert(deltaRow(seed.data(),seed.data(),seed.size(),packed.data(),packed.size())==2);
   assert(packed[0]==0&&packed[1]==255);
  }
  // PackBits round trip on random rows of every length up to a 600 dpi row.
  {std::vector<uint8_t> out(583+583/128+1);srand(7);
   for(unsigned t=0;t<4000;++t){std::vector<uint8_t> in(1+t%583);for(auto&b:in)b=rand()%3?uint8_t(t%5?0:255):uint8_t(rand());
    size_t n=packBits(in.data(),in.size(),out.data());assert(n<=in.size()+in.size()/128+1);
    std::vector<uint8_t> back;size_t q=0;while(q<n){uint8_t c=out[q++];assert(c!=128);if(c<128){back.insert(back.end(),out.begin()+q,out.begin()+q+c+1);q+=c+1;}else back.insert(back.end(),size_t(257-c),out[q++]);}
    assert(back==in);}}
  d.reset();decode(raster(1,3,600),d);assert(d.finish());
  d.reset();decode(raster(1,18,600),d);assert(d.finish());
  // PCL duplex modes for HP P2015d: long-edge (1) and short-edge (2).
  printed.clear(); d.reset(); d.setDuplex("two-sided-long-edge"); decode(raster(),d); assert(d.finish());
  pcl.assign(printed.begin(),printed.end()); assert(pcl.find("\033&l1S")!=pcl.npos);
  printed.clear(); d.reset(); d.setDuplex("two-sided-short-edge"); decode(raster(),d); assert(d.finish());
  pcl.assign(printed.begin(),printed.end()); assert(pcl.find("\033&l2S")!=pcl.npos);
  printed.clear(); d.reset(); d.setDuplex("two-sided-long-edge"); decode(raster(1,18,300,true),d); assert(d.finish());
  d.reset();auto multi=raster();auto second=page();multi.insert(multi.end(),second.begin(),second.end());decode(multi,d);assert(d.finish()&&d.pages()==2);
  d.reset();auto truncated=raster();truncated.pop_back();for(uint8_t b:truncated){while(d.pending())assert(d.drain());assert(d.feed(b));}assert(!d.finish());
  d.reset();auto wrong=raster();put32(wrong,4+276,1200);bool rejected=false;for(uint8_t b:wrong){if(!d.feed(b)){rejected=true;break;}}assert(rejected);
  d.reset();auto badRun=raster();badRun[4+1796+1]=128;rejected=false;for(uint8_t b:badRun){if(!d.feed(b)){rejected=true;break;}}assert(rejected);
  d.reset();usbOk=false;rejected=false;for(uint8_t b:raster()){while(d.pending() && !rejected)if(!d.drain())rejected=true;if(rejected||!d.feed(b)){rejected=true;break;}}while(d.pending()&&!rejected)if(!d.drain())rejected=true;assert(rejected || !d.finish());assert(d.usbError());usbOk=true;
  auto r=request(ValidateJob);r.integer("copies",2);r.end();RequestParser parser;int result=0;for(uint8_t b:r.bytes)result=parser.feed(b);assert(result==1&&parser.request().status==AttributesUnsupported);
  r=request(ValidateJob);r.text(0x44,"sides","two-sided-long-edge");r.end();parser.reset();for(uint8_t b:r.bytes)result=parser.feed(b);assert(result==1&&parser.request().status==Ok&&parser.request().sides=="two-sided-long-edge");
  r=request(ValidateJob);r.text(0x49,"document-format","application/pdf");r.end();parser.reset();for(uint8_t b:r.bytes)result=parser.feed(b);assert(result==1&&parser.request().status==FormatUnsupported);
  // End-of-attributes byte embedded in a value must not terminate the request.
  r=request(ValidateJob);r.text(0x42,"job-name",std::string("x\3y",3));r.end();parser.reset();for(uint8_t b:r.bytes)result=parser.feed(b);assert(result==1&&parser.request().name.size()==3);
  Server server(writer,ready,flush,activity);server.begin();server.advertise("test");assert(mdnsRemoveCalls==0);
  r=request(GetPrinterAttributes);r.end();auto socket=send(r.bytes);run(server,socket);assert(responseStatus(*socket)==Ok);
  std::string attrs(socket->output.begin(),socket->output.end());assert(attrs.find("image/pwg-raster")!=attrs.npos);assert(attrs.find("image/urf")!=attrs.npos);
  socket=send(printBody(),true,true);run(server,socket);assert(responseStatus(*socket)==Ok&&!server.busy()&&!active);
  // Queries and cancellation while a document is being received.
  auto body=printBody();socket=send(body);socket->input.resize(1024);for(int i=0;i<10;++i)server.poll();assert(server.busy());
  r=request(GetPrinterAttributes);r.end();auto query=send(r.bytes);run(server,query);assert(responseStatus(*query)==Ok);
  r=request(PrintJob);r.end();query=send(r.bytes);run(server,query);assert(responseStatus(*query)==PrinterBusy);
  r=request(CancelJob,2);r.end();query=send(r.bytes);run(server,query);assert(responseStatus(*query)==Ok&&!server.busy());run(server,socket);assert(responseStatus(*socket)==NotPossible);
  // Create-Job / Send-Document is used by some Android IPP clients.
  r=request(CreateJob);r.end();query=send(r.bytes);run(server,query);assert(server.busy());
  r=request(SendDocument,3);r.boolean("last-document",true);r.end();auto v=raster();r.bytes.insert(r.bytes.end(),v.begin(),v.end());query=send(r.bytes);run(server,query);assert(responseStatus(*query)==Ok&&!server.busy());
  r=request(CreateJob);r.end();query=send(r.bytes);run(server,query);testMillis+=90001;server.poll();assert(!server.busy());
  // Body truncation and tail USB failures must never return success.
  body=printBody();body.pop_back();query=send(body);run(server,query);assert(responseStatus(*query)==BadRequest&&!server.busy());
  flushOk=false;query=send(printBody());run(server,query);assert(responseStatus(*query)==InternalError&&!server.busy());flushOk=true;
  usbReady=false;query=send(printBody());run(server,query);assert(responseStatus(*query)==ServiceUnavailable);usbReady=true;
  // Conflicting framing must be rejected before USB ownership is acquired.
  r=request(GetPrinterAttributes);r.end();query=send(r.bytes,true);
  std::string raw(query->input.begin(),query->input.end());auto split=raw.find("\r\n\r\n");raw.insert(split,"\r\nContent-Length: 100");query->input.assign(raw.begin(),raw.end());run(server,query);
  std::string badHttp(query->output.begin(),query->output.end());assert(badHttp.find("400 Bad Request")!=badHttp.npos&&!server.busy());
  // Receive timeout releases ownership and allows the next job.
  query=send(printBody());query->input.resize(1024);for(int i=0;i<10;++i)server.poll();assert(server.busy());testMillis+=30001;server.poll();assert(!server.busy());
  // USB failure midway through a raster must not be reported as completed.
  usbOk=false;query=send(printBody());run(server,query);assert(responseStatus(*query)!=Ok&&!server.busy());usbOk=true;
  if(argc>1){std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> external((std::istreambuf_iterator<char>(f)),{});assert(!external.empty());d.reset();decode(external,d);assert(d.finish());std::cout<<"External CUPS PWG fixture passed\n";}
  server.configure(true,true,false,"HP Color LaserJet CP2025 ESP32");assert(mdnsRemoveCalls==1); assert(mdnsLastInstance=="HP Color LaserJet CP2025 ESP32");
  r=request(GetPrinterAttributes);r.end();query=send(r.bytes);run(server,query);assert(responseStatus(*query)==Ok);
  attrs.assign(query->output.begin(),query->output.end()); assert(attrs.find("image/urf")!=attrs.npos && attrs.find("SRGB24")!=attrs.npos);
  r=request(PrintJob);r.text(0x49,"document-format","image/urf");r.group(2);r.text(0x44,"print-color-mode","color");r.end();v=makeUrf(true);r.bytes.insert(r.bytes.end(),v.begin(),v.end());
  printed.clear();query=send(r.bytes,true,true);run(server,query);assert(responseStatus(*query)==Ok&&!server.busy());
  pcl.assign(printed.begin(),printed.end());assert(pcl.find(std::string("\x1b*v6W\0\3\0\10\10\10",11))!=pcl.npos);
  server.configure(false,false,false,"HP LaserJet");r=request(ValidateJob);r.text(0x49,"document-format","image/urf");r.end();query=send(r.bytes);run(server,query);assert(responseStatus(*query)==FormatUnsupported);
  std::cout<<"PWG decoder, URF RGB, IPP codec, HTTP framing and job lifecycle tests passed\n";
}
