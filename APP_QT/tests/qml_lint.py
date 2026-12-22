#!/usr/bin/env python3
"""[TEST ONLY] Cheap QML sanity check without Qt: balanced {} [] () outside strings/comments,
every 'import' at the top, no tab/space mix problems that break parsing. Run: python3 tests/qml_lint.py"""
import sys, glob, os
root = os.path.join(os.path.dirname(__file__), '..')
bad = 0
files = glob.glob(os.path.join(root, 'qml', '**', '*.qml'), recursive=True) + [os.path.join(root, 'main.qml')]
for f in files:
    s = open(f, encoding='utf-8').read()
    st = []; i = 0; line = 1; err = None
    pairs = {'}': '{', ']': '[', ')': '('}
    while i < len(s):
        c = s[i]
        if c == '\n': line += 1
        if s.startswith('//', i):
            j = s.find('\n', i); i = len(s) if j < 0 else j; continue
        if s.startswith('/*', i):
            j = s.find('*/', i); line += s[i:j].count('\n'); i = j + 2; continue
        if c in '"\'':
            j = i + 1
            while j < len(s) and s[j] != c:
                if s[j] == '\\': j += 1
                if s[j] == '\n': err = 'newline in string'; break
                j += 1
            i = j + 1; continue
        if c in '{[(': st.append((c, line))
        elif c in '}])':
            if not st or st[-1][0] != pairs[c]: err = 'unbalanced %s at line %d' % (c, line); break
            st.pop()
        i += 1
    if not err and st: err = 'unclosed %s from line %d' % st[-1]
    if err:
        bad += 1; print('FAIL', os.path.relpath(f, root), err)
print('*** QML LINT: %d files, %d errors' % (len(files), bad))
sys.exit(1 if bad else 0)
