"""Synthetic long-path regression, no corporate fixtures or registry changes."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def io(path):
    path = path.absolute()
    if os.name == "nt":
        text = str(path)
        return Path("\\\\?\\UNC\\" + text[2:] if text.startswith("\\\\") else "\\\\?\\" + text)
    return path


def run(command, source, target, *, cwd=None, expect=0):
    args = [str(exe), command, str(source), str(target), "--json"]
    p = subprocess.run(args, cwd=cwd, capture_output=True, encoding="utf-8", errors="strict", timeout=90)
    assert p.returncode == expect, (p.returncode, p.stdout, p.stderr)
    report = json.loads(p.stdout)
    assert report["ok"] == (expect == 0), report
    return report


exe = Path(sys.argv[1]).resolve()
assert exe.is_file()
root = Path(tempfile.mkdtemp(prefix="oof-long-path-"))
try:
    ordinary = root / "ordinary"
    (ordinary / "Form").mkdir(parents=True)
    (ordinary / "Form" / "Items" / "Logo").mkdir(parents=True)
    picture = b"BM-test-picture-bytes"
    (ordinary / "Form" / "Items" / "Logo" / "Picture.bmp").write_bytes(picture)
    (ordinary / "Form.xml").write_text(
        '<Form id="1" name="Demo" ordinaryFormVersion="2.1">'
        '<PictureAssets><PictureAsset id="42" relativePath="Items/Logo/Picture.bmp" format="bmp" transparent="true"/></PictureAssets><ChildItems>'
        '<Button id="2" name="Logo"><Position/><Picture>42</Picture></Button>'
        '</ChildItems></Form>', encoding="utf-8")
    (ordinary / "Form" / "Module.bsl").write_bytes(b"// synthetic\n")
    run("build", ordinary / "Form.xml", root / "seed.bin")

    tree = root / "native"
    # Names are valid platform-style UTF-8, each component below 255 chars.
    rel = Path("Documents") / ("Документ" + "A"*110) / "Forms" / ("Форма" + "B"*105) / "Ext"
    form = tree / rel / "Form.bin"
    assert len(str(form)) > 260
    io(form.parent).mkdir(parents=True)
    shutil.copyfile(root / "seed.bin", io(form))
    input_hash = io(form).read_bytes()
    # Unrelated file goes through recursive directory walk and copy.
    aux = tree / rel / ("Note" + "C"*40 + ".txt")
    io(aux).write_text("keep", encoding="utf-8")
    decoded, built, redumped = root / "decoded", root / "built", root / "redumped"
    for cmd, src, dst in [("dump",tree,decoded),("build",decoded,built),("dump",built,redumped)]:
        r = run(cmd, src, dst)
        assert r["convertedForms"] == 1 and r.get("failedForms", 0) == 0, r
    for relpath in (rel / "Form.xml", rel / "Form" / "Module.bsl", rel / "Form" / "Items" / "Logo" / "Picture.bmp"):
        assert io(decoded / relpath).read_bytes() == io(redumped / relpath).read_bytes()
    assert io(decoded / rel / "Form" / "Items" / "Logo" / "Picture.bmp").read_bytes() == picture
    assert io(form).read_bytes() == input_hash
    assert io(redumped / aux.relative_to(tree)).read_text(encoding="utf-8") == "keep"

    # Single-form relative operands from a deep working-directory parent
    # must retain the ordinary relative spelling in the JSON output.
    single = root / "single"
    io(single).mkdir()
    relative_input = form.relative_to(root)
    single_output = Path("single") / "Form.xml"
    r = run("dump", relative_input, single_output, cwd=root)
    assert r["output"] == single_output.as_posix(), r
    assert io(single / "Form" / "Module.bsl").is_file()

    # Existing hard-link guards apply equally to long paths.
    hardlink = tree / rel / "second.bin"
    os.link(io(form), io(hardlink))
    rejected = root / "rejected"
    run("dump", tree, rejected, expect=1)
    assert not rejected.exists() and io(form).read_bytes() == input_hash
    io(hardlink).unlink()

    # Canonical ancestor traversal must stop at the real drive/share root,
    # but must still reject a target within the input tree.
    nested = tree / "nested"
    run("dump", tree, nested, expect=1)
    assert not nested.exists()
    # Explicit extended paths are accepted as well as ordinary path spelling.
    if os.name == "nt":
        explicit = single / "Explicit.xml"
        run("dump", io(form), io(explicit))
        assert io(explicit).is_file()
    # Same-file overlap guard must still reject extended input.
    run("dump", form, form, expect=1)
    assert io(form).read_bytes() == input_hash
    assert not list(root.glob(".oof-tree-*"))
    print("PASS: long Unicode paths, tree and single-form roundtrip, hard-link and overlap guards")
finally:
    shutil.rmtree(io(root))
