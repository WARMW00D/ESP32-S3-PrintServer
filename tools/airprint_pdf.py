#!/usr/bin/env python3
"""Render an actual PDF on the PC and print it as Apple Raster (URF) via IPP.

Install: python -m pip install pymupdf
Usage: python tools/airprint_pdf.py 192.168.4.1 document.pdf --color --dpi 300
This is a test client, not native PDF support in firmware.
"""
import argparse
import http.client
import struct
import tempfile
from pathlib import Path
from ipp_smoke import attribute, request, show

MAX_BODY = 128 * 1024 * 1024

def encode_row(row, bpp):
    """URF PackBits runs in whole pixels, never bytes of RGB components."""
    out = bytearray()
    pos = 0
    size = len(row)
    while pos < size:
        pixel = row[pos:pos+bpp]
        limit = min(128, (size-pos)//bpp)
        if row[pos:pos+limit*bpp] == pixel*limit:
            out.append(limit-1)
            out.extend(pixel)
            pos += limit*bpp
            continue
        run = 1
        while run < limit and row[pos+run*bpp:pos+(run+1)*bpp] == pixel:
            run += 1
        if run > 1:
            out.append(run-1)
            out.extend(pixel)
            pos += run*bpp
            continue
        start = pos
        pos += bpp
        while pos < size and (pos-start)//bpp < 128:
            if pos+bpp < size and row[pos:pos+bpp] == row[pos+bpp:pos+2*bpp]:
                break
            pos += bpp
        n = (pos-start)//bpp
        out.append(0 if n == 1 else 257-n)
        out.extend(row[start:pos])
    return out

def write_pdf_urf(pdf, dest, dpi, color):
    try:
        import pymupdf as fitz
    except ImportError:
        raise SystemExit("Install PDF renderer: python -m pip install pymupdf")
    w,h = (2480,3508) if dpi == 300 else (4960,7016)
    bpp = 3 if color else 1
    margin = dpi//4
    with fitz.open(pdf) as doc:
        if not doc.is_pdf or doc.needs_pass or not (1 <= len(doc) <= 1000):
            raise ValueError("A readable PDF with 1..1000 pages is required")
        dest.write(b"UNIRAST\0" + struct.pack(">I",len(doc)))
        for i,page in enumerate(doc,1):
            # Fit arbitrary page sizes/orientations to portrait A4, retaining
            # 6.35 mm printable margins (same geometry as the firmware).
            scale = min((w-2*margin-2)/page.rect.width,
                        (h-2*margin-2)/page.rect.height)
            pix = page.get_pixmap(matrix=fitz.Matrix(scale,scale),
                    colorspace=fitz.csRGB if color else fitz.csGRAY,alpha=False)
            if pix.n != bpp or pix.width > w-2*margin or pix.height > h-2*margin:
                raise ValueError("Unexpected rendered page geometry")
            header = bytearray(32)
            header[:4] = bytes((8*bpp,1 if color else 0,1,4))
            struct.pack_into(">III",header,12,w,h,dpi)
            dest.write(header)
            left = (w-pix.width)//2
            top = (h-pix.height)//2
            prefix = b"\xff"*(left*bpp)
            suffix = b"\xff"*((w-left-pix.width)*bpp)
            white = b"\xff"*(w*bpp)
            samples = pix.samples_mv
            last = None
            repeat = 0
            for y in range(h):
                if top <= y < top+pix.height:
                    offset = (y-top)*pix.stride
                    row = prefix + bytes(samples[offset:offset+pix.width*bpp]) + suffix
                else:
                    row = white
                if row == last and repeat < 256:
                    repeat += 1
                    continue
                if repeat:
                    dest.write(bytes((repeat-1,)))
                    dest.write(encode_row(last,bpp))
                last,repeat = row,1
            if repeat:
                dest.write(bytes((repeat-1,)))
                dest.write(encode_row(last,bpp))
            del samples,pix
            print(f"Rendered page {i}/{len(doc)}; URF {dest.tell():,} bytes",flush=True)
            if dest.tell() > MAX_BODY-8192:
                raise ValueError("Encoded job exceeds current firmware 128 MiB body limit")

def chunks(f):
    while True:
        data = f.read(65536)
        if not data:
            return
        yield data

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host",help="ESP32 IP, use - for offline conversion with --output")
    parser.add_argument("pdf",type=Path)
    parser.add_argument("--color",action="store_true")
    parser.add_argument("--dpi",type=int,choices=(300,600),default=300)
    parser.add_argument("--content-length",action="store_true",help="send fixed-length HTTP instead of chunked")
    parser.add_argument("--output",type=Path,help="save URF only, without printing")
    args = parser.parse_args()
    with tempfile.TemporaryFile() as raster:
        write_pdf_urf(args.pdf,raster,args.dpi,args.color)
        length = raster.tell()
        raster.seek(0)
        if args.output:
            with args.output.open("wb") as target:
                for data in chunks(raster):
                    target.write(data)
            return
        if args.host == "-":
            parser.error("ESP32 IP required for printing")
        body = request(args.host,2)
        body += attribute(0x49,"document-format","image/urf")
        body += attribute(0x42,"job-name",args.pdf.name)+b"\x02"
        body += attribute(0x44,"media","iso_a4_210x297mm")
        body += attribute(0x44,"sides","one-sided")
        body += attribute(0x44,"print-color-mode","color" if args.color else "monochrome")
        body += attribute(0x32,"printer-resolution",struct.pack(">IIB",args.dpi,args.dpi,3))+b"\x03"
        if len(body)+length > MAX_BODY:
            raise ValueError("IPP body too large")
        headers={"Content-Type":"application/ipp","Connection":"close"}
        def parts():
            yield body
            yield from chunks(raster)
        if args.content_length:
            headers["Content-Length"]=str(length+len(body))
        conn=http.client.HTTPConnection(args.host,631,timeout=600)
        try:
            conn.request("POST","/ipp/print",parts(),headers,encode_chunked=not args.content_length)
            response=conn.getresponse()
            data=response.read()
            print("HTTP",response.status,response.reason)
            if response.status != 200: raise SystemExit(1)
            raise SystemExit(0 if show(data)<0x0400 else 1)
        finally:
            conn.close()

if __name__=="__main__":
    main()
