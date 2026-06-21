#!/usr/bin/env python3
"""
strip_comments.py

Recursively remove C/C++ comments (/* ... */ and //...) from source files.

python strip_comments.py . -r

"""
import sys
import os
import argparse

EXTS = {'.c', '.cpp', '.cc', '.h', '.hpp', '.hh'}

def strip_comments(text: str) -> str:
    i = 0
    n = len(text)
    out = []
    NORMAL, IN_LINE, IN_BLOCK, IN_STR, IN_CHAR = 0,1,2,3,4
    state = NORMAL
    quote = ''
    while i < n:
        ch = text[i]
        if state == NORMAL:
            if text.startswith('//', i):
                state = IN_LINE
                out.append('  ')
                i += 2
            elif text.startswith('/*', i):
                state = IN_BLOCK
                out.append('  ')
                i += 2
            elif text.startswith('R"', i):  # raw string literal R"delim(... )delim"
                j = text.find('(', i+2)
                if j == -1:
                    out.append('R"'); i += 2
                else:
                    delim = text[i+2:j]
                    close = ')' + delim + '"'
                    k = text.find(close, j+1)
                    if k == -1:
                        out.append(text[i:])
                        break
                    else:
                        raw = text[i:k+len(close)]
                        out.append(raw)
                        i = k + len(close)
            elif ch == '"':
                state = IN_STR
                quote = '"'
                out.append(ch); i += 1
            elif ch == "'":
                state = IN_CHAR
                quote = "'"
                out.append(ch); i += 1
            else:
                out.append(ch); i += 1
        elif state == IN_LINE:
            if ch == '\n':
                out.append('\n')
                state = NORMAL
                i += 1
            else:
                out.append(' ')
                i += 1
        elif state == IN_BLOCK:
            if text.startswith('*/', i):
                out.append('  ')
                i += 2
                state = NORMAL
            else:
                if ch == '\n':
                    out.append('\n')
                else:
                    out.append(' ')
                i += 1
        elif state in (IN_STR, IN_CHAR):
            if ch == '\\' and i+1 < n:
                out.append(text[i:i+2]); i += 2
            elif ch == quote:
                out.append(ch); i += 1
                state = NORMAL
            else:
                out.append(ch); i += 1
    return ''.join(out)

def process_file(path: str, inplace=True, backup=True, dry_run=False):
    try:
        with open(path, 'r', encoding='utf-8') as f:
            txt = f.read()
    except Exception:
        return False, "read-error"
    stripped = strip_comments(txt)
    if stripped == txt:
        return False, "unchanged"
    if dry_run:
        return True, "would-change"
    if backup:
        try:
            os.replace(path, path + '.bak')
            with open(path, 'w', encoding='utf-8') as f:
                f.write(stripped)
        except Exception as e:
            return False, f"write-error:{e}"
    else:
        try:
            with open(path, 'w', encoding='utf-8') as f:
                f.write(stripped)
        except Exception as e:
            return False, f"write-error:{e}"
    return True, "changed"

def walk_and_process(root: str, recurse: bool, dry_run: bool, backup: bool):
    changed = []
    for dirpath, dirnames, filenames in os.walk(root):
        for fn in filenames:
            _, ext = os.path.splitext(fn)
            if ext.lower() in EXTS:
                path = os.path.join(dirpath, fn)
                ok, reason = process_file(path, inplace=True, backup=backup, dry_run=dry_run)
                if ok:
                    changed.append((path, reason))
        if not recurse:
            break
    return changed

def main():
    p = argparse.ArgumentParser()
    p.add_argument('path', nargs='?', default='.', help='file or directory to process')
    p.add_argument('-r','--recursive', action='store_true', help='recurse directories')
    p.add_argument('--dry-run', action='store_true', help='do not modify files; list changed files')
    p.add_argument('--no-backup', action='store_true', help='do not create .bak backups')
    args = p.parse_args()

    target = args.path
    if os.path.isdir(target):
        changed = walk_and_process(target, args.recursive, args.dry_run, not args.no_backup)
        for pth, why in changed:
            print(f"{pth}: {why}")
        print(f"Total changed: {len(changed)}")
    else:
        ok, why = process_file(target, inplace=True, backup=not args.no_backup, dry_run=args.dry_run)
        print(f"{target}: {why}")

if __name__ == '__main__':
    main()
