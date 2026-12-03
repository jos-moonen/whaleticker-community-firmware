"""Re-run the unchanged v2.8.1 behaviour checks with the tested paths from this checkout."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile


def original_lines(text, start, end):
    return "\n".join(text.splitlines()[start-1:end])


def function(source, signature):
    start = source.index(signature)
    return source[start:source.index("\n}",start)+2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout", type=Path)
    parser.add_argument("zig", type=Path)
    args = parser.parse_args()
    src = args.checkout/"source/src"
    def source(name):
        return (src/(name+".cpp")).read_text(encoding="utf-8")
    def digest(text):
        return hashlib.sha256(text.encode("utf-8")).hexdigest()
    # Protect the 2.8.2 reference used by the original 18-case, fixture-based test.
    # Whole files stay stable except for the display, where only scheduling is pinned.
    reference_files = {
        "gecko": "0ebb81f6bbb39bc201f48a907d0cc8488c23860c7f9731cf6862c76449cc3266",
        "settings": "30fd16c82301a642ce2adee38fdfdd381fac7fa4cab543501d9995e1f3ee0705",
        "handler": "b84d3d6ff49bff37d83a11c7882f25a48f40cef69930cd7e447a0f726bd98888",
        "utils": "859908de8f90af2c5886740fcbebe4041de72e6dc9f5e0204a96a8d7874ad7c5",
    }
    reference_routines = {
        "void Display::nextCoinID()": "5ba0b02e7d7c0eaafa4ab5b5677cab67fff470758eaeeb18372850702b2140e1",
        "void Display::showMultipleCoins()": "a4e0361852ec2d752bb3c6fe3908d6dc1bb34bdfaef77e663d0758ee01947cfc",
    }
    for name,expected in reference_files.items():
        assert digest(source(name))==expected, f"Unexpected changes in {name}.cpp"
    display=source("display")
    for signature,expected in reference_routines.items():
        assert digest(function(display,signature))==expected, signature+" scheduling changed"
    gecko=source("gecko")
    handler=source("handler")
    settings=source("settings")
    inputs={
        "boot":original_lines(gecko,519,523),
        "web":original_lines(handler,235,238).replace("} else if","if",1)+"\n    }",
        "choose":original_lines(gecko,188,195),
        "rotate":function(display,"void Display::showMultipleCoins()"),
        "next":function(display,"void Display::nextCoinID()"),
        "interval":function(source("utils"),"bool doInterval("),
    }
    inputs["settings"]=settings[settings.index("String Settings::getGeckoServer(bool "):
        settings.index("\n}",settings.index("String& Settings::getProxyServer()"))+2]
    original=(Path(__file__).parent/"pc.cpp").read_bytes()
    assert hashlib.sha256(original).hexdigest()=="eb834de2ac0d82f921974f54dbd459ab4263174631f9393b5e64933ffae0de76"
    cpp=original.decode("utf-8")
    for key,body in inputs.items():
        marker="// @"+key
        assert cpp.count(marker)==1
        cpp=cpp.replace(marker,body)
    with tempfile.TemporaryDirectory(prefix="ticker-regression-") as tmp:
        stage=Path(tmp); file=stage/"fixture.cpp"; out=stage/"fixture.wasm"
        file.write_text(cpp,encoding="utf-8")
        subprocess.run([args.zig,"c++","-target","wasm32-freestanding","-std=c++11","-Oz","-nostdlib",
                        "-fno-exceptions","-fno-rtti","-Wl,--no-entry","-Wl,--export=check",file,
                        "-o",out],check=True)
        node="""const m=new WebAssembly.Module(require('fs').readFileSync(process.argv[1]));
                console.log(JSON.stringify(Array.from({length:18},(_,i)=>new WebAssembly.Instance(m).exports.check(i))));"""
        result=json.loads(subprocess.check_output(["node","-e",node,out],text=True))
    assert result==[1]*18,result
    print("18/18 original v2.8.1 behaviour checks passed on the supplied checkout.")
    print("Original fixture SHA256:",hashlib.sha256(original).hexdigest())

if __name__=="__main__":
    main()
