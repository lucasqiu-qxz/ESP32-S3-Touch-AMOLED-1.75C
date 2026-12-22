"""Build the offline Android 10+ companion with JDK 17 and Android SDK 35 on Windows."""
import hashlib
import io
import os
from pathlib import Path
import secrets
import shutil
import subprocess
import tempfile
import urllib.request
import zipfile

src=Path(__file__).resolve().parent
cache=src.parents[1]/".tools"/"android"
cache.mkdir(exist_ok=True,parents=True)
java=Path(os.environ["JAVA_HOME"])/"bin"
sdk=cache/"android-15"
platform=cache/"android-35/android.jar"
zxing=cache/"zxing.jar"
out=src/"RoundLink.apk"


def download(url, digest):
    with urllib.request.urlopen(url,timeout=180) as res:
        data=res.read()
    alg="sha1" if len(digest)==40 else "sha256"
    if hashlib.new(alg,data).hexdigest()!=digest:
        raise ValueError("Unexpected archive checksum")
    return data


def tools():
    # Checksums from Google's repository2-3.xml
    archives=[("platform-35_r02.zip","0bb560a90a7a2cbd0dd8348224d518b638fe7949",platform),
              ("build-tools_r35_windows.zip","af059bb67cf7786f45ee0db85e2d24985df1b4b6",sdk/"lib/apksigner.jar")]
    for archive,checksum,file in archives:
        if file.exists():
            continue
        data=download("https://dl.google.com/android/repository/"+archive,checksum)
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            for name in z.namelist():
                if name.endswith(("android.jar","aapt2.exe","zipalign.exe","lib/d8.jar","lib/apksigner.jar","libwinpthread-1.dll","NOTICE.txt")):
                    z.extract(name,cache)
    h="8d8064c1636fdaef7189dd9055c7d59950a8940a12f2293956446ec3c109fd82"
    if not zxing.exists() or hashlib.sha256(zxing.read_bytes()).hexdigest()!=h:
        zxing.write_bytes(download("https://repo.maven.apache.org/maven2/com/google/zxing/core/3.5.3/core-3.5.3.jar",h))


def run(*args):
    subprocess.run(list(map(str,args)),check=True)


tools()
with tempfile.TemporaryDirectory(dir=cache) as temp:
    d=Path(temp)
    classes=d/"classes"
    classes.mkdir()
    run(java/"javac.exe","-encoding","UTF-8","-source","8","-target","8",
        "-classpath",str(platform)+os.pathsep+str(zxing),"-d",classes,*sorted(src.glob("*.java")))
    with zipfile.ZipFile(d/"app.jar","w") as z:
        for f in classes.rglob("*.class"):
            z.write(f,f.relative_to(classes))
    run(java/"java.exe","-cp",sdk/"lib/d8.jar","com.android.tools.r8.D8","--min-api","29",
        "--lib",platform,"--output",d,d/"app.jar",zxing)
    run(sdk/"aapt2.exe","compile","--dir",src/"res","-o",d/"res.zip")
    run(sdk/"aapt2.exe","link","-I",platform,"--manifest",src/"AndroidManifest.xml","-o",d/"base.apk",d/"res.zip")
    with zipfile.ZipFile(d/"base.apk","a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(d/"classes.dex","classes.dex")
        z.writestr("assets/NOTICE.txt","ZXing core 3.5.3, Copyright ZXing authors. Apache License 2.0. https://github.com/zxing/zxing\n")
        z.write(src/"LICENSE-ZXing.txt","assets/LICENSE-ZXing.txt")
    run(sdk/"zipalign.exe","-f","4",d/"base.apk",d/"aligned.apk")
    key=cache/"development.p12"
    password=cache/"development.secret"
    if not key.exists():
        password.write_text(secrets.token_hex(24),encoding="ascii")
        os.environ["DIAL_LOCAL_KEY"]=password.read_text()
        run(java/"keytool.exe","-genkeypair","-keystore",key,"-storetype","PKCS12","-storepass:env","DIAL_LOCAL_KEY",
            "-alias","roundlink","-dname","CN=RoundLink Local Development","-keyalg","RSA","-keysize","3072","-validity","10000")
    os.environ["DIAL_LOCAL_KEY"]=password.read_text()
    signer=[java/"java.exe","-jar",sdk/"lib/apksigner.jar"]
    run(*signer,"sign","--ks",key,"--ks-pass","env:DIAL_LOCAL_KEY","--out",d/"signed.apk",d/"aligned.apk")
    run(*signer,"verify","--verbose",d/"signed.apk")
    run(sdk/"zipalign.exe","-c","4",d/"signed.apk")
    shutil.copyfile(d/"signed.apk",out)
    print(out,hashlib.sha256(out.read_bytes()).hexdigest())
