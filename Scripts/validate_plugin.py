import argparse
import pathlib
import subprocess
import sys
import urllib.request
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
TOOLS = ROOT / "build" / "tools"
PLUGINVAL_URL = "https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_Windows.zip"
PLUGIN = (
    ROOT / "build" / "release" / "ArpeSeqLFOVSTPro_artefacts" / "Release" / "VST3" / "ArpeSeqLFOVST Pro.vst3"
)
STRICTNESS = "10"


def run(command):
    print(" ".join(str(part) for part in command), flush=True)
    return subprocess.run(command).returncode


def build_validator(sdk):
    build = TOOLS / "validator"
    configure = [
        "cmake", "-S", sdk, "-B", build,
        "-DSMTG_ENABLE_VSTGUI_SUPPORT=OFF",
        "-DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF",
        "-DSMTG_CREATE_PLUGIN_LINK=OFF",
    ]
    compile_target = ["cmake", "--build", build, "--config", "Release", "--target", "validator", "--parallel"]
    if run(configure) or run(compile_target):
        raise SystemExit("validator build failed")
    return next(build.rglob("validator.exe"))


def fetch_pluginval():
    folder = TOOLS / "pluginval"
    executable = folder / "pluginval.exe"
    if not executable.exists():
        folder.mkdir(parents=True, exist_ok=True)
        archive = folder / "pluginval.zip"
        urllib.request.urlretrieve(PLUGINVAL_URL, archive)
        with zipfile.ZipFile(archive) as content:
            content.extract("pluginval.exe", folder)
    return executable


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--vst3-sdk", required=True, type=pathlib.Path)
    arguments = parser.parse_args()
    if not PLUGIN.exists():
        raise SystemExit(f"plug-in not found: {PLUGIN}")
    validator = build_validator(arguments.vst3_sdk)
    results = {
        "Steinberg validator": run([validator, PLUGIN]),
        "pluginval": run([fetch_pluginval(), "--strictness-level", STRICTNESS, "--validate", PLUGIN]),
    }
    for name, code in results.items():
        print(f"{name}: {'passed' if code == 0 else f'failed with exit code {code}'}")
    return 1 if any(results.values()) else 0


if __name__ == "__main__":
    sys.exit(main())
