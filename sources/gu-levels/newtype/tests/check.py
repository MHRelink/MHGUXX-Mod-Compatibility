"""Run the graded module on host-side fixtures. No live game or save access."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent))
from newtype.build_test import skill_index
from newtype.catalog import compile_catalog
from newtype.charm_templates import compile_charms


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--package", type=Path, help="also inspect this installation zip")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp)
        compile_catalog(out)
        compile_charms(out)
        (out / 'skill_index.csv').write_bytes(skill_index())
        tests = out / "host-tests"
        env = dict(os.environ, OUT_DIR=str(out), RUST_MIN_STACK=str(8 << 20))
        ui = out / "libmhgu_ui.rlib"
        subprocess.run(["rustc", "--edition", "2024", "--crate-name", "mhgu_ui",
                        "--crate-type", "rlib", ROOT / "vendor/mhgu-ui/src/lib.rs",
                        "-o", ui], env=env, check=True)
        subprocess.run(["rustc", "--test", "--edition", "2024", "-O",
                        "--extern", f"mhgu_ui={ui}",
                        ROOT / "tests/host.rs", "-o", tests], env=env, check=True)
        subprocess.run([tests, "--test-threads=1"], env=env, check=True)
        if args.package:
            from package import verify
            verify(args.package, out)


if __name__ == "__main__":
    main()
