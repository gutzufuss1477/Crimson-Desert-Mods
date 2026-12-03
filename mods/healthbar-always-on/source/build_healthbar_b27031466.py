"""Package Healthbar 6.2 from a previous Nexus archive and three clean retail HUD files."""
import argparse
import json
import re
import zipfile
from pathlib import Path

from build_healthbar_b26949954 import archive, attributes, replace, sha, string, strings


VARIANTS = {
    "Classic Single Target": ("d401316f37a8cd3153c47ea42a1659e845f5d6fcd23d4ced1fce45cb732db79a", "A framed red bar follows the game's single-target selection."),
    "Vanilla Multitarget": ("0bea59819972ea0d1f421cb5558adbe5005bc46cd7dcba66e70b66e6d9aca680", "Framed red bars stay visible on multiple living enemies when you switch targets."),
    "Caites Multitarget": ("ed611153f796488d86a8131c0176e28745031d7a397abcba19b89f822d7fd376", "Thin red bars stay visible on multiple living enemies when you switch targets."),
}
HTML = "subtitletagview.html"
DOCUMENT = "subtitletagview_game.uibinary"
COMPONENT = "subtitletagview_component_game.uibinary"
RETAIL = {
    HTML: "baed8bd9f140e37fdf56a50b4f2fe66c9239ce6d836a3b7fdc76868bf9c4de5e",
    DOCUMENT: "da1394902dffb23671f1ac7d13486fdcc9eb2e6c3b8ba308f6c66d35204de9fa",
    COMPONENT: "3e7fcbb9d606b20b875dee9dabebe117dabdfa56dc62bae2764edd3f158dcd5f",
}
HIDE = b".headup-hp-stat-wrap.cpp-hide { display: none; opacity: 0; animation: none; }"


def style(markup):
    block, = re.findall(rb"<style>(.*?)</style>", markup, re.S)
    return string(block)


def build(previous, retail, helper, output):
    digest = sha(previous.read_bytes())
    (label, behavior), = [(label, entry[1]) for label, entry in VARIANTS.items() if entry[0] == digest]
    with zipfile.ZipFile(previous) as source:
        files = {name: source.read(name) for name in source.namelist()}
    clean = {name: (retail / name).read_bytes() for name in RETAIL}
    if any(sha(data) != RETAIL[name] for name, data in clean.items()):
        raise ValueError("Expected the three clean HUD files from Steam build 27031466")

    paths = {Path(name).name: name for name in files}
    markup = files[paths[HTML]]
    nodes = clean[COMPONENT]
    if label != "Classic Single Target":
        force_visible = b" { display: flex; opacity: 1; animation: none; }"
        for selector in (b".headup-hp-stat-wrap.cpp-hide", b".cpp-head-up #HPGauge", b".cpp-head-up.cpp-hide #HPGauge"):
            markup = replace(markup, [(selector + force_visible, b"")])
        gauge = b'<widget id="HPGauge" css="headup-hp-stat-wrap" component="CharacterStat.StatusProgressingGaugebar" statName="Hp">'
        native_gauge = gauge.replace(b'wrap"', b'wrap !cpp-none"')[:-1] + b' selector-show-layer-list="#HPGauge">'
        markup = replace(markup, [(gauge, native_gauge)])
        classes = ("!cpp-none", "cpp-head-up", "fit-all", "no-pickable")
        nodes = replace(nodes, [(strings(classes), strings(classes[1:])),
                                attributes(nodes, ("selector-show-layer-list", ".cpp-head-up"))])
    markup = replace(markup, [(b"</style>", HIDE + b"\r\n</style>")])
    files[paths[HTML]] = markup
    files[paths[DOCUMENT]] = replace(clean[DOCUMENT], [(style(clean[HTML]), style(markup))])
    files[paths[COMPONENT]] = nodes
    plugin = helper.read_bytes()
    if sha(markup).encode() not in plugin:
        raise ValueError("The helper does not recognize the packaged HUD")
    files.pop("Healthbar Multitarget.asi", None)
    files["Healthbar Visibility.asi"] = plugin
    files["LICENSE.txt"] = (Path(__file__).parent / "native/LICENSE.txt").read_bytes().replace(b"\r\n", b"\n")
    manifest = json.loads(files["Healthbar.json"])
    manifest["modinfo"].update(version="6.2", description="Enemy health bars with actor-specific death cleanup for Steam build 27031466.")
    files["Healthbar.json"] = (json.dumps(manifest, indent=2) + "\n").encode()
    files["README.txt"] = (
        f"Healthbar Always On 6.2 | {label}\nCrimson Desert 2.06.01 | Steam build 27031466 | DMM 5.5.0\n\n"
        f"{behavior} When an enemy dies, its bar disappears.\n\n"
        "1. Close the game and unmount in DMM. Remove the previous Healthbar variant. "
        "If installed, disable the old Healthbar Multitarget ASI and remove any manually installed copy of that helper.\n"
        "2. Import the complete ZIP for one variant. Enable the Healthbar variant under Mods "
        "and Healthbar Visibility under ASI Mods. All three variants include and use this helper.\n"
        "3. Keep the working ASI loader and DmmRuntime.asi enabled. Mount and restart the game.\n\n"
        "To uninstall, remove the Healthbar variant and Healthbar Visibility in DMM, then remount.\n"
        "The helper checks the game build at startup. A future game update may need a new release.\n\n"
        "Blablup / gutzufuss1477. Thanks to Caites for Persistent HP Bars and the compact presentation.\n"
    ).encode()
    archive(output, files)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ("previous", "retail", "helper", "output"):
        cli.add_argument("--" + key, type=Path, required=True)
    args = cli.parse_args()
    build(args.previous, args.retail, args.helper, args.output)
