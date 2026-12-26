"""公開するプラグインを実際のはじむで検証する。"""
import pathlib, subprocess, sys, tempfile, zipfile, csv
import xml.etree.ElementTree as ET

pkg=sys.argv[1]
exe=pathlib.Path(sys.argv[2]).resolve()
base=pathlib.Path.cwd()
src=base/pkg if (base/pkg/"example.jp").exists() else base
with tempfile.TemporaryDirectory() as tmp:
    d=pathlib.Path(tmp)
    payload=bytes(range(256))*4096
    (d/"input.bin").write_bytes(payload)
    (d/"data.csv").write_bytes('id,label\r\n2,"a,b"\r\n1,"日\n本"\r\n'.encode())
    (d/"bad.csv").write_bytes(b'a,b\n"oops')
    code=(src/"example.jp").read_text(encoding="utf-8")
    import os, contextlib, threading, http.server, json
    resources=contextlib.ExitStack()
    if pkg=="serial" and os.name!="nt":
        import pty
        master,slave=pty.openpty()
        resources.callback(os.close,master)
        resources.callback(os.close,slave)
        code=code.replace('P["open"]("invalid",9600)',f'P["open"]("{os.ttyname(slave)}",9600)')
        code=code.replace('表示(P["last_error"]() != "")','表示(P["send"](port,"hello")==5)\n表示(P["receive"](port,2000))\n表示(P["close"](port))')
        def peer():
            import select
            if select.select([master],[],[],5)[0] and os.read(master,5)==b"hello":
                os.write(master,b"world")
        threading.Thread(target=peer,daemon=True).start()
    if pkg=="browser":
        requests=[]
        class Driver(http.server.BaseHTTPRequestHandler):
            def respond(self):
                body=self.rfile.read(int(self.headers.get("Content-Length",0)))
                requests.append((self.command,self.path,json.loads(body) if body else None))
                value={"/session":{"sessionId":"abc"},"/session/abc/title":"Bridge",
                    "/session/abc/element":{"element-6066-11e4-a52e-4f735466cecf":"a.1"},
                    "/session/abc/element/a.1/text":"Hajimu"}.get(self.path)
                self.send_response(200)
                self.end_headers()
                self.wfile.write(json.dumps({"value":value}).encode())
            do_GET=do_POST=do_DELETE=respond
        server=resources.enter_context(http.server.HTTPServer(("127.0.0.1",0),Driver))
        threading.Thread(target=server.serve_forever,daemon=True).start()
        resources.callback(server.shutdown)
        code=code.replace("4444",str(server.server_port))
    file=d/"run.jp"
    file.write_text(code.replace("./hajimu_",base.as_posix()+"/hajimu_"),encoding="utf-8")
    with resources:
        r=subprocess.run([exe,file],cwd=d,timeout=90,capture_output=True,encoding="utf-8")
    expected=(src/"expected.txt").read_text(encoding="utf-8").splitlines()
    if pkg=="serial" and os.name!="nt": expected+=["world","真"]
    if pkg=="browser":
        assert requests[1]==("POST","/session/abc/url",{"url":"https://example.org/"})
        assert requests[3]==("POST","/session/abc/element",{"using":"css selector","value":"#q"})
        assert requests[4]==("POST","/session/abc/element/a.1/value",{"text":"hello"})
        assert requests[6]==("POST","/session/abc/element/a.1/click",{})
        assert requests[-1]==("DELETE","/session/abc",None)
    if pkg=="camera":
        assert (d/"shot.png").read_bytes().startswith(b"\x89PNG")
    if pkg=="pdf":
        data=(d/"report.pdf").read_bytes()
        assert data.startswith(b"%PDF") and b"%%EOF" in data
        assert not list(d.glob(".hjp-*"))
    if r.returncode or r.stdout.splitlines()!=expected:
        raise RuntimeError((r.returncode,r.stdout[:600],r.stderr[:900],expected))
    if pkg=="python":
        file.write_text(file.read_text(encoding="utf-8").splitlines()[0]+"\nP[\"version\"]()\n表示(P[\"last_error\"]() != \"\")\n",encoding="utf-8")
        bad=subprocess.run([exe,file],cwd=d,timeout=10,capture_output=True,encoding="utf-8",
                           env=dict(os.environ,HAJIMU_PYTHON_LIBRARY="missing"))
        assert bad.returncode==0 and bad.stdout.strip()=="真",bad
    if pkg=="zip":
        assert (d/"copy.bin").read_bytes()==payload
        with zipfile.ZipFile(d/"a.zip") as z:
            assert z.read("sub/file.bin")==payload and z.testzip() is None
    if pkg=="test":
        root=ET.parse(d/"result.xml").getroot()
        assert root.get("failures")=="1" and len(root.findall("testcase"))==5
    if pkg=="dataframe":
        with (d/"out.csv").open(encoding="utf-8",newline="") as f:
            assert list(csv.reader(f))==[["id","label"],["2","a,b"],["1","日\n本"]]
    if pkg=="plot":
        for file in ["bar","line","scatter","hist","series"]:
            assert ET.parse(d/(file+".svg")).getroot().tag.endswith("}svg")
        png=(d/"axes.png").read_bytes()
        assert png[:8]==bytes.fromhex("89504e470d0a1a0a") and png[16:24]==bytes.fromhex("00000398000001cc")
        assert "A &amp; B" in (d/"series.svg").read_text(encoding="utf-8")
    assert not list(d.glob(".hjp-*"))
    print("PASS",pkg)
