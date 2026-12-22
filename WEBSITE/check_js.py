#!/usr/bin/env python3
"""[TEST ONLY] Syntax check of every JS file and every inline <script> of the HTML pages (node --check)."""
import glob, os, re, subprocess, sys, tempfile
here = os.path.dirname(os.path.abspath(__file__))
bad = 0; n = 0
for f in sorted(glob.glob(os.path.join(here, '*.js')) + glob.glob(os.path.join(here, '*.html'))):
    src = open(f, encoding='utf-8').read()
    blocks = [src] if f.endswith('.js') else re.findall(r'<script(?![^>]*\bsrc=)[^>]*>(.*?)</script>', src, re.S)
    for i, b in enumerate(blocks):
        n += 1
        with tempfile.NamedTemporaryFile('w', suffix='.js', delete=False, encoding='utf-8') as t:
            t.write(b); name = t.name
        r = subprocess.run(['node', '--check', name], capture_output=True, text=True)
        os.unlink(name)
        if r.returncode:
            bad += 1; print('FAIL', os.path.basename(f), 'script', i, r.stderr.strip().splitlines()[-1] if r.stderr else '')
print('*** WEBSITE JS CHECK: %d scripts, %d errors' % (n, bad))
r = subprocess.run(['node', os.path.join(here, 'test_database.js')], capture_output=True, text=True)
print(r.stdout.strip().splitlines()[-1] if r.stdout else r.stderr)
if r.returncode: bad += 1
sys.exit(1 if bad else 0)
