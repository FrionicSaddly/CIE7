import argparse
import re
from pathlib import Path


RESOURCE_CLASSES = {
    ".xob": "TXOCommonClass",
    ".edds": "SourceTextureClass",
    ".emat": "EMATResourceClass",
    ".anm": "ANMResourceClass",
    ".agr": "AGRResourceClass",
    ".agf": "AGFResourceClass",
    ".asi": "ASIResourceClass",
    ".ast": "ASTResourceClass",
    ".aw": "AWResourceClass",
}


PATTERN = re.compile(r'Wrong GUID(?:/name)? for resource @\"\{([0-9A-Fa-f]{16})\}([^"]+)\"')


def meta_text(guid: str, rel: str, cls: str) -> str:
    return (
        "MetaFileClass {\n"
        f" Name \"{{{guid.upper()}}}{rel}\"\n"
        " Configurations {\n"
        f"  {cls} PC {{\n"
        "  }\n"
        f"  {cls} XBOX_ONE : PC {{\n"
        "  }\n"
        f"  {cls} XBOX_SERIES : PC {{\n"
        "  }\n"
        f"  {cls} PS4 : PC {{\n"
        "  }\n"
        f"  {cls} PS5 : PC {{\n"
        "  }\n"
        f"  {cls} HEADLESS : PC {{\n"
        "  }\n"
        " }\n"
        "}\n"
    )


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("project_root")
    parser.add_argument("log")
    args = parser.parse_args()

    root = Path(args.project_root)
    log_text = Path(args.log).read_text(errors="ignore")
    fixed = 0
    missing = 0
    seen = set()

    for guid, rel in PATTERN.findall(log_text):
        if guid.upper() == "0000000000000000":
            continue
        rel = rel.replace("\\", "/")
        key = (guid.upper(), rel)
        if key in seen:
            continue
        seen.add(key)

        target = root / rel
        cls = RESOURCE_CLASSES.get(target.suffix.lower())
        if not cls or not target.exists():
            missing += 1
            print(f"skip {rel}")
            continue

        target.with_name(target.name + ".meta").write_text(meta_text(guid, rel, cls), encoding="utf-8")
        fixed += 1
        print(f"{guid.upper()} {rel}")

    print(f"fixed={fixed} missing={missing}")


if __name__ == "__main__":
    main()
