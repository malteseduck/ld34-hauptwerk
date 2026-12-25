#!/usr/bin/env python3
"""Condense this computer's Claude Code transcripts about organ builds into readable timelines.

  python toolkit/digest.py                     organ projects (hauptwerk, ld34, rodgers, organ)
  python toolkit/digest.py --match rodgers     only transcripts with this word in the folder name or text
  python toolkit/digest.py --list              show what would be read, write nothing

Writes toolkit/digest/<date>_<id>.txt, one per session. That folder is git-ignored: transcripts can
hold private details and this repo is public. Standard library only, Windows and macOS. Reads only.
"""
import argparse, collections, json, os, pathlib, re

HERE = pathlib.Path(__file__).resolve().parent
WORDS = ["hauptwerk", "ld34", "ld-34", "rodgers", "teensy"]


def cut(s, n):
    s = s.strip()
    return s if len(s) <= n else f"{s[:n * 2 // 3]} …[{len(s) - n} cut]… {s[-(n // 3):]}"


def digest(path):
    lines, count, seen, times = [], collections.Counter(), set(), []
    with open(path, encoding="utf-8", errors="replace") as f:
        for raw in f:
            try:
                d = json.loads(raw)
            except ValueError:
                continue
            if not isinstance(d, dict) or d.get("type") not in ("user", "assistant") or (d.get("uuid") and d["uuid"] in seen):
                continue
            seen.add(d.get("uuid"))
            ts = (d.get("timestamp") or "")[:16]
            if ts:
                times.append(ts)
            content = (d.get("message") or {}).get("content") or []
            for b in [{"type": "text", "text": content}] if isinstance(content, str) else content:
                kind = b.get("type")
                if kind == "text":
                    text = re.sub(r"<system-reminder>.*?</system-reminder>", "", b["text"], flags=re.S)
                    if text.strip():
                        count[d["type"]] += 1
                        lines.append(f"\n[{ts}] {d['type'].upper()}: {cut(text, 1500 if d['type'] == 'user' else 900)}")
                elif kind == "tool_use":
                    i = b.get("input") or {}
                    count["tools"] += 1
                    lines.append(f"  > {b['name']}: {i.get('description', '')} | {cut(str(i.get('command') or i.get('file_path') or json.dumps(i)), 350)}")
                elif kind == "tool_result":
                    r = b.get("content") or ""
                    if isinstance(r, list):
                        r = " ".join(x.get("text", "") for x in r if isinstance(x, dict))
                    if r.strip():
                        lines.append(f"    = {'ERR ' if b.get('is_error') else ''}{cut(r, 260)}")
    return "\n".join(lines), count, sorted(times)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--match", action="append", help="word to look for (repeatable)")
    a.add_argument("--list", action="store_true")
    a.add_argument("--root", default=os.path.join(os.environ.get("CLAUDE_CONFIG_DIR") or os.path.expanduser("~/.claude"), "projects"))
    o = a.parse_args()
    words = [w.lower() for w in o.match or WORDS]
    out, n = HERE / "digest", 0
    for p in sorted(pathlib.Path(o.root).glob("*/*.jsonl")):
        if not any(w in p.parent.name.lower() for w in words):
            body = p.read_text(encoding="utf-8", errors="replace").lower()
            if max(body.count(w) for w in words) < 20:      # a passing mention is not an organ session
                continue
        text, count, times = digest(p)
        if not times:
            continue
        n += 1
        print(f"{times[0]} to {times[-1]}  {p.stem[:8]}  {count['user']} user, {count['assistant']} assistant, {count['tools']} tools")
        if not o.list:
            out.mkdir(exist_ok=True)
            (out / f"{times[0][:10]}_{p.stem[:8]}.txt").write_text(text, encoding="utf-8")
    print(f"{n} session(s)" + ("" if o.list else f" written to {out}") if n else f"No matching transcripts under {o.root}")


if __name__ == "__main__":
    main()
