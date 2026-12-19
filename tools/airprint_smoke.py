#!/usr/bin/env python3
"""AirPrint/URF diagnostic from Windows, Linux or macOS; Python 3.

Query: python tools/airprint_smoke.py 192.168.4.1
Physical color page: python tools/airprint_smoke.py 192.168.4.1 --print --color
Discovery: pip install zeroconf; python tools/airprint_smoke.py --discover
"""
import argparse
import http.client
import struct
import time
from ipp_smoke import attribute, request, show

def urf(dpi=300, color=True):
    width, height = (2480,3508) if dpi == 300 else (4960,7016)
    channels = 3 if color else 1
    yield b"UNIRAST\0" + struct.pack(">I", 1)
    h = bytearray(32)
    h[:4] = bytes((8*channels, 1 if color else 0, 1, 4))
    struct.pack_into(">III", h, 12, width, height, dpi)
    yield h
    white = b"\xff"*channels
    palette = [b"\xff\0\0", b"\0\xff\0", b"\0\0\xff", b"\0\xff\xff", b"\xff\0\xff", b"\xff\xff\0", b"\0\0\0"]
    if not color:
        palette = [bytes((i*255//6,)) for i in range(7)]
    margin = dpi//2
    bar = (width-2*margin)//len(palette)
    for count, bands in ((margin, [(width,white)]),
                         (dpi, [(margin,white)]+[(bar,c) for c in palette]+[(width-margin-bar*7,white)]),
                         (height-margin-dpi, [(width,white)])):
        while count:
            rows = min(count,256); count -= rows
            data = bytearray([rows-1])
            for n,pixel in bands:
                while n:
                    run = min(n,128); n -= run
                    data.append(run-1); data += pixel
            yield bytes(data)

def discover():
    try:
        from zeroconf import Zeroconf, ServiceBrowser, IPVersion
    except ImportError:
        raise SystemExit("Install optional discovery dependency: python -m pip install zeroconf")
    class Listener:
        def add_service(self,z,type_,name):
            info=z.get_service_info(type_,name,timeout=2000)
            if info:
                print(name, info.parsed_addresses(), info.port, info.properties)
        def update_service(self,z,type_,name): pass
        def remove_service(self,z,type_,name): pass
    z=Zeroconf(ip_version=IPVersion.V4Only)
    b=ServiceBrowser(z,"_universal._sub._ipp._tcp.local.",Listener())
    try: time.sleep(8)
    finally: b.cancel(); z.close()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("host",nargs="?")
    p.add_argument("--discover",action="store_true")
    p.add_argument("--print",action="store_true",help="sends one physical page")
    p.add_argument("--color",action="store_true")
    p.add_argument("--dpi",type=int,choices=[300,600],default=300)
    p.add_argument("--chunked",action="store_true")
    a=p.parse_args()
    if a.discover: discover(); return
    if not a.host: p.error("provide ESP32 IP or --discover")
    body=request(a.host,2 if a.print else 11)
    if a.print:
        body+=attribute(0x49,"document-format","image/urf")+attribute(0x42,"job-name","AirPrint URF test")
        body+=b"\x02"+attribute(0x44,"media","iso_a4_210x297mm")+attribute(0x44,"sides","one-sided")
        body+=attribute(0x44,"print-color-mode","color" if a.color else "monochrome")
        body+=attribute(0x32,"printer-resolution",struct.pack(">IIB",a.dpi,a.dpi,3))
    body+=b"\x03"
    conn=http.client.HTTPConnection(a.host,631,timeout=180)
    headers={"Content-Type":"application/ipp","Connection":"close"}
    if a.chunked:
        def parts():
            yield body
            if a.print: yield from urf(a.dpi,a.color)
        conn.request("POST","/ipp/print",parts(),headers,encode_chunked=True)
    else:
        if a.print: body+=b"".join(urf(a.dpi,a.color))
        conn.request("POST","/ipp/print",body,headers)
    response=conn.getresponse(); data=response.read()
    print("HTTP",response.status,response.reason)
    if response.status!=200: raise SystemExit(1)
    print("AirPrint format advertised:",b"image/urf" in data) if not a.print else None
    status=show(data);conn.close()
    raise SystemExit(0 if status<0x0400 else 1)

if __name__=="__main__": main()
