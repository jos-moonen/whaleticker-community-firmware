"""Verify that the application serves its own settings page after an OTA update."""
import argparse
import gzip
import os
from pathlib import Path
import subprocess
import sys
import tempfile


SERVER_STUB = r"""
#pragma once
#include <cassert>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#define F(text) text
#define PSTR(text) text
#define PROGMEM
using PGM_P = const char*;
enum HTTPMethod { HTTP_GET, HTTP_HEAD };

struct ESP8266WebServer {
    std::map<std::string,std::function<void()>> routes;
    std::map<std::string,std::string> headers;
    HTTPMethod verb = HTTP_GET;
    std::string body;
    size_t length = 0;
    void on(const char* uri, std::function<void()> handler) { routes[uri] = handler; }
    void sendHeader(const char* key, const char* value) { headers[key] = value; }
    HTTPMethod method() { return verb; }
    void setContentLength(size_t n) { length = n; }
    void send(int status, const char* type, const char* text) {
        assert(status == 200);
        headers["Content-Type"] = type;
        body = text;
    }
    void send_P(int status, const char* type, PGM_P bytes, size_t n) {
        send(status, type, "");
        length = n;
        body.assign(bytes, n);
    }
};
"""

PROBE = r"""
#include "settings_page.h"
int main() {
    ESP8266WebServer server;
    registerSettingsPage(server);
    assert(server.routes.size() == 2);
    std::string first;
    for (const char* path : {"/", "/settings.html"}) {
        server.verb = HTTP_GET;
        server.routes.at(path)();
        assert(server.headers.at("Content-Type") == "text/html; charset=utf-8");
        assert(server.headers.at("Content-Encoding") == "gzip");
        assert(server.headers.at("Cache-Control") == "no-store");
        assert(server.headers.at("Access-Control-Allow-Origin") == "*");
        assert(!server.body.empty() && server.body.size() == server.length);
        if (first.empty()) first = server.body;
        else assert(server.body == first);
        server.headers.clear();
        server.verb = HTTP_HEAD;
        server.length = 0;
        server.routes.at(path)();
        assert(server.body.empty() && server.length == first.size());
        assert(server.headers.at("Content-Encoding") == "gzip");
        server.headers.clear();
    }
    for (const char* path : {"/settings.json","/about.html","/admin.html","/btc.bmp","/action/get/version"})
        assert(server.routes.count(path) == 0);
    std::ofstream out("response.gz", std::ios::binary);
    out.write(first.data(), first.size());
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout", type=Path)
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--zig", action="store_true")
    args = parser.parse_args()
    root = args.checkout.resolve()
    page = root / "source/html/settings.html"
    expected = page.read_text(encoding="utf-8").encode("utf-8")
    assert 'registerSettingsPage(server);' in (root/"source/src/main.cpp").read_text(encoding="utf-8")
    compiler = [args.compiler]
    if args.zig:
        compiler.append("c++")
        if os.name == "nt":
            compiler.extend(["-target", "x86_64-windows-gnu"])

    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        header = tmp / "settings_page_gzip.h"
        generate = [sys.executable, str(root/"tools/embed_settings.py")]
        subprocess.run(generate + [str(page), str(header)], check=True)
        windows_page = tmp / "other-name.html"
        windows_page.write_bytes(expected.replace(b"\n", b"\r\n"))
        subprocess.run(generate + [str(windows_page), str(tmp/"second.h")], check=True)
        assert header.read_bytes() == (tmp/"second.h").read_bytes()
        (tmp/"ESP8266WebServer.h").write_text(SERVER_STUB, encoding="utf-8")
        (tmp/"probe.cpp").write_text(PROBE, encoding="utf-8")
        binary = tmp / ("probe.exe" if os.name == "nt" else "probe")
        subprocess.run(compiler + ["-std=c++14", "-I", str(tmp), "-I", str(root/"source/src"),
                                   "probe.cpp", "-o", str(binary)], cwd=tmp, check=True)
        subprocess.run([str(binary)], cwd=tmp, check=True)
        assert gzip.decompress((tmp/"response.gz").read_bytes()) == expected
    print("Both settings URLs returned the complete bundled page; HEAD and fallback routing passed.")


if __name__ == "__main__":
    main()
