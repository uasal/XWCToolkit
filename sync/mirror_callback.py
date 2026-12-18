# Body of git filter-repo's --file-info-callback, run by sync/sync.py for every file of every mirrored commit:
# leaves out what sync/exclude.txt lists, rewrites #include paths for XWCToolkit's folder layout, and removes
# left-out log types' lines from the per-type lists. Deterministic: same input, same output.
import fnmatch, os, posixpath, re
MAP = [(b"libMagAOX/", b"XWCTk/"), (b"flatlogs/", b"lib/flatlogs/"), (b"INDI/", b"lib/INDI/"),
       (b"libs/libtelnet/", b"lib/libtelnet/"), (b"apps/xindiserver/", b"utils/xindiserver/")]
TYPES = [l.strip()[8:].encode() for l in open(os.path.join(os.environ["SYNC_DIR"], "exclude.txt")) if l.startswith("logtype:")]
def to_new(p):
    for o, n in MAP:
        if p.startswith(o): return n + p[len(o):]
    return p
def to_old(p):
    for o, n in MAP:
        if p.startswith(n): return o + p[len(n):]
    return p
def drop_sections(src):
    # remove every   SECTION( "..." ) { ... }   block (braces balanced) whose body uses a left-out log type,
    # whatever the section is called
    pos = 0
    while True:
        m = re.compile(rb'\n[ \t]*SECTION\(\s*"[^"]*"\s*\)\s*\{').search(src, pos)
        if not m: break
        i, depth = m.end(), 1
        while depth and i < len(src):
            depth += {123: 1, 125: -1}.get(src[i], 0); i += 1
        if _TYPES_RE and _TYPES_RE.search(src, m.end(), i):
            src = src[:m.start()] + src[i:]; pos = m.start()
        else:
            pos = m.end()
    return src
_TYPES_RE = re.compile(rb'\b(' + b'|'.join(re.escape(t) for t in TYPES) + rb')\b') if TYPES else None
def drop_types(src):
    lines = src.split(b"\n"); out = []; skip_next = False; skip_break = False
    for ln in lines:
        if skip_next:
            skip_next = False; skip_break = True; continue
        if skip_break:
            skip_break = False
            if ln.strip() == b"break;":                                    # ... and the case's break
                continue
        s = ln.strip()
        hit = False
        for t in TYPES:
            T = t.upper()
            if (s.split(b" ")[:1] == [t]                                   # logCodes.dat entry
                or s.startswith(b"timespec " + t + b"::")                  # telem.cpp lastRecord
                or re.search(rb'#\s*include\s*"(types/)?' + re.escape(t) + rb'\.hpp"', s)):
                hit = True
            elif s in (b"case eventCodes::" + T + b":", b"case " + t + b"::eventCode:"):
                hit = True; skip_next = True                               # case line + its statement
        if not hit:
            out.append(ln)
    return b"\n".join(out)
_rules = [l.strip() for l in open(os.path.join(os.environ["SYNC_DIR"], "exclude.txt")) if l.strip() and not l.startswith("#")]
_globs = [r.encode() for r in _rules if not r.startswith("logtype:")]
for _g in _globs:
    if fnmatch.fnmatchcase(filename, _g):
        return (None, mode, blob_id)
for _t in TYPES:
    if filename in (b"XWCTk/logger/types/" + _t + b".hpp", b"XWCTk/logger/types/schemas/" + _t + b".fbs"):
        return (None, mode, blob_id)
if filename == b"tests/tests.list":
    cache = value.data.setdefault("c", {}); key = (blob_id, filename)
    if key not in cache:
        src = value.get_contents_by_identifier(blob_id)
        def fixline(ln):
            s = ln.strip()
            if not s.startswith(b"../"):
                return ln
            target = posixpath.normpath(posixpath.join(b"tests", s))
            new = posixpath.relpath(to_new(target), b"tests")
            return ln.replace(s, new)
        out = b"\n".join(fixline(l) for l in src.split(b"\n"))
        cache[key] = blob_id if out == src else value.insert_file_with_contents(out)
    return (filename, mode, cache[key])
if filename.endswith((b".c", b".h", b".cpp", b".hpp", b".inc", b".dat")):
    newdir = posixpath.dirname(filename); olddir = posixpath.dirname(to_old(filename))
    cache = value.data.setdefault("c", {}); key = (blob_id, filename)
    if key not in cache:
        src = value.get_contents_by_identifier(blob_id)
        def fix(m):
            target = posixpath.normpath(posixpath.join(olddir, m.group(2)))
            # MagAOX also writes some includes relative to an app folder two levels below the repository
            # root (e.g. "../../INDI/..." in libMagAOX/app/dev/). Resolved from the file, those land in a
            # top-level folder nested under libMagAOX/ (libMagAOX/INDI/, libMagAOX/libMagAOX/), which never
            # exists; read them from the root instead.
            parts = target.split(b"/")
            if len(parts) > 2 and parts[0] == b"libMagAOX" and parts[1] in (b"libMagAOX", b"INDI", b"flatlogs", b"libs"):
                target = posixpath.normpath(posixpath.join(b"apps/x", m.group(2)))
            return m.group(1) + posixpath.relpath(to_new(target), newdir) + m.group(3)
        out = re.sub(rb'(#[ \t]*include[ \t]*")(\.\.?/[^"]+)(")', fix, src)
        # A left-out file must not be #included by anything that is kept: drop those include lines.
        def keep(ln):
            m = re.match(rb'[ \t]*#[ \t]*include[ \t]*"([^"]+)"', ln)
            if not m:
                return True
            t = posixpath.normpath(posixpath.join(newdir, m.group(1)))
            return not any(fnmatch.fnmatchcase(t, g) for g in _globs)
        out = b"\n".join(l for l in out.split(b"\n") if keep(l))
        if filename.startswith(b"XWCTk/logger/") or filename.startswith(b"tests/"):
            out = drop_sections(drop_types(out))
        cache[key] = blob_id if out == src else value.insert_file_with_contents(out)
    blob_id = cache[key]
return (filename, mode, blob_id)
