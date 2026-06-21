import argparse
import hashlib
from pathlib import Path


RESOURCE_CLASSES = {
    ".et": "EntityTemplateResourceClass",
    ".layout": "LayoutResourceClass",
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


def guid_for(path: str) -> str:
    return hashlib.sha1(path.lower().encode("utf-8")).hexdigest()[:16].upper()


def write_meta(path: Path, project_root: Path) -> bool:
    ext = path.suffix.lower()
    cls = RESOURCE_CLASSES.get(ext)
    if not cls:
        return False

    rel = path.relative_to(project_root).as_posix()
    meta = path.with_name(path.name + ".meta")
    if meta.exists():
        return False

    guid = guid_for(rel)
    meta.write_text(
        "MetaFileClass {\n"
        f" Name \"{{{guid}}}{rel}\"\n"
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
        "}\n",
        encoding="utf-8",
    )
    print(rel)
    return True


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("project_root")
    parser.add_argument("paths", nargs="+")
    args = parser.parse_args()

    root = Path(args.project_root)
    count = 0
    for item in args.paths:
        base = root / item
        if base.is_file():
            count += int(write_meta(base, root))
        elif base.is_dir():
            for path in base.rglob("*"):
                if path.is_file() and not path.name.endswith(".meta"):
                    count += int(write_meta(path, root))
    print(f"generated={count}")


if __name__ == "__main__":
    main()
