#!/usr/bin/env python3
"""Replay the Previous SVN repository into git, one git commit per SVN revision.

Stateless: every replayed commit carries a git-svn-id line, and whatever SVN
has that git doesn't is replayed on top of the existing branches. Nothing is
ever force-pushed. Needs git and the Subversion command line tools.
See README.md for the rules it follows.
"""
import argparse
import datetime as dt
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.parse
import xml.etree.ElementTree as ET

SVN_URL = "https://svn.code.sf.net/p/previous/code"
GIT_URL = "https://github.com/rhetorica/previous"
ACTIVE_DAYS = 365       # mirror a new SVN branch if it changed this recently
LOCAL_COPY_AT = 50      # this many missing revisions: replay from a local copy
PUSH_CHUNK = 200        # commits per push, to keep each upload small


def run(cmd, tries=1, **kw):
    for attempt in range(1, tries + 1):
        p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **kw)
        if p.returncode == 0:
            return p.stdout
        err = p.stderr.decode(errors="replace").strip()
        if attempt < tries:
            print(f"retrying after: {err}", file=sys.stderr)
            time.sleep(10 * attempt)
    raise RuntimeError(f"{' '.join(cmd[:4])} ... failed: {err}")


class Svn:
    def __init__(self, url):
        self.url = url
        self.tries = 1 if url.startswith("file:") else 4

    def at(self, path, rev):
        return f"{self.url}{urllib.parse.quote(path)}@{rev}"

    def xml(self, *args):
        return ET.fromstring(run(["svn", "--non-interactive", *args, "--xml"], self.tries))

    def head(self):
        entry = self.xml("info", self.url).find("entry")
        return int(entry.get("revision")), entry.findtext("repository/uuid")

    def branches(self, rev):
        """Name -> date of last change, for each directory in /branches."""
        root = self.xml("list", self.at("/branches", rev))
        return {e.findtext("name"): e.findtext("commit/date")
                for e in root.iter("entry") if e.get("kind") == "dir"}

    def history(self, path, rev):
        """Oldest-first [(path at that revision, rev, author, date, message)],
        followed through copies and renames."""
        out = []
        for e in self.xml("log", "-v", self.at(path, rev)).iter("logentry"):
            out.append((path, int(e.get("revision")), e.findtext("author") or "unknown",
                        e.findtext("date"), e.findtext("msg") or ""))
            copies = [(p.text, p.get("copyfrom-path")) for p in e.iter("path")
                      if p.get("copyfrom-path")
                      and (path == p.text or path.startswith(p.text.rstrip("/") + "/"))]
            if copies:
                to, frm = max(copies, key=lambda c: len(c[0]))
                path = frm.rstrip("/") + path[len(to):]
        return out[::-1]

    def export(self, path, rev, dest):
        shutil.rmtree(dest, ignore_errors=True)
        run(["svn", "export", "-q", "--non-interactive", "--ignore-keywords",
             "--ignore-externals", "--force", self.at(path, rev), dest], self.tries)


class Git:
    def __init__(self, url, tmp):
        self.dir = os.path.join(tmp, "git")
        self.tree_dir = os.path.join(tmp, "tree")
        self.index = os.path.join(tmp, "index")
        run(["git", "clone", "-q", "--no-checkout", url, self.dir], 4)
        # Store SVN's bytes exactly, whatever attributes the tree declares.
        with open(os.path.join(self.dir, ".git", "info", "attributes"), "w") as f:
            f.write("* -text -ident -filter -working-tree-encoding\n")

    def __call__(self, *args, tries=1, **kw):
        out = run(["git", "-C", self.dir, "-c", "core.autocrlf=false",
                   "-c", "commit.gpgsign=false", *args], tries, **kw)
        return out.decode(errors="replace").strip()

    def heads(self):
        out = self("for-each-ref", "--format=%(refname:lstrip=3) %(objectname)",
                   "refs/remotes/origin")
        return {n: s for n, s in (l.split() for l in out.splitlines()) if n != "HEAD"}

    def commit(self, tree, parents, message, author=None, date=None):
        env = dict(os.environ)
        if author:      # same committer as author, so a re-import gives the same hashes
            for who in ("AUTHOR", "COMMITTER"):
                env[f"GIT_{who}_NAME"] = author
                env[f"GIT_{who}_EMAIL"] = f"{author}@users.sourceforge.net"
                env[f"GIT_{who}_DATE"] = date
        args = [a for p in parents for a in ("-p", p)]
        return self("commit-tree", tree, *args, input=message.encode(), env=env)

    def write_tree(self):
        if os.path.exists(self.index):
            os.remove(self.index)
        env = dict(os.environ, GIT_INDEX_FILE=self.index, GIT_WORK_TREE=self.tree_dir,
                   GIT_DIR=os.path.join(self.dir, ".git"))
        # Run from inside the export so that "." means the exported tree.
        run(["git", "-c", "core.autocrlf=false", "-c", "core.safecrlf=false",
             "add", "-A", "-f", "."], cwd=self.tree_dir, env=env)
        return run(["git", "write-tree"], cwd=self.tree_dir, env=env).decode().strip()


def git_name(svn_branch):
    return re.sub(r"^branch[_-]", "", svn_branch)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--svn", default=SVN_URL)
    ap.add_argument("--git", default=GIT_URL)
    ap.add_argument("--dry-run", action="store_true", help="replay, but don't push")
    opt = ap.parse_args()
    os.environ["LC_ALL"] = "C.UTF-8"    # svn refuses non-ASCII names and text without it
    with tempfile.TemporaryDirectory(prefix="previous-mirror-") as tmp:
        return sync(opt, tmp)


def sync(opt, tmp):
    svn = Svn(opt.svn)
    head, uuid = svn.head()
    git = Git(opt.git, tmp)
    heads = git.heads()
    print(f"SVN is at r{head}")

    # Every revision already in git: (svn path, revision) -> commit.
    ident = re.compile(rf"^git-svn-id: {re.escape(SVN_URL)}(\S*)@(\d+) ", re.M)
    done = {}
    for rec in git("log", "--all", "--format=%H%n%B%x00").split("\0"):
        sha, _, body = rec.strip().partition("\n")
        m = ident.search(body)
        if m:
            done[m[1], int(m[2])] = sha

    cutoff = (dt.datetime.now(dt.timezone.utc) - dt.timedelta(days=ACTIVE_DAYS)).isoformat()
    found = svn.branches(head)
    todo = {git_name(b): f"/branches/{b}" for b, date in found.items()
            if date > cutoff or git_name(b) in heads}
    # Trunk goes last: its first push has to be the finished history, and by
    # then most of that has already gone up with the branches.
    todo["trunk"] = "/trunk"

    problems = []
    histories = {name: svn.history(path, head) for name, path in todo.items()}
    missing = {(p, r) for h in histories.values() for p, r, *_ in h} - done.keys()
    print(f"{len(missing)} revision(s) to replay on {', '.join(todo)}")

    source = svn
    if len(missing) >= LOCAL_COPY_AT and not opt.svn.startswith("file:"):
        print("copying the SVN repository locally first")
        repo = os.path.join(tmp, "svn")
        run(["svnadmin", "create", repo])
        run(["bash", "-c", 'set -o pipefail; svnrdump dump -q "$1" | svnadmin load -q "$2"',
             "-", opt.svn, repo])
        source = Svn("file://" + repo)

    for name, history in histories.items():
        old = heads.get(name)
        last = None     # newest SVN revision on the git branch
        if old:
            for body in git("log", "--first-parent", "--format=%B%x00", old).split("\0"):
                m = ident.search(body)
                if m:
                    last = m[1], int(m[2])
                    break
        if last and last not in {(p, r) for p, r, *_ in history}:
            problems.append(f"{name}: git has {last[0]}@{last[1]}, which is not in the SVN "
                            "branch's history (was it deleted and recreated?); left alone")
            continue

        tip, new = None, []
        for path, rev, author, date, msg in history:
            key = path, rev
            if key not in done:
                source.export(path, rev, git.tree_dir)
                body = (msg.strip() or f"r{rev} (no log message)") + \
                    f"\n\ngit-svn-id: {SVN_URL}{path}@{rev} {uuid}\n"
                done[key] = git.commit(git.write_tree(), [tip] if tip else [], body, author, date)
                new.append(done[key])
                if len(new) % 100 == 0:
                    print(f"{name}: r{rev}", flush=True)
            tip = done[key]
            if key == last:     # keep any later git-only commit, such as the import merge
                tip = old
        if old and not last:
            tip = git.commit(git("rev-parse", tip + "^{tree}"), [tip, old],
                             "Start mirroring Previous from SourceForge SVN\n\n"
                             "Joins the imported SVN history to the placeholder commit.\n")
        if tip == old:
            print(f"{name}: up to date")
            continue
        if not opt.dry_run:
            chunks = new[PUSH_CHUNK - 1::PUSH_CHUNK] if not old else []
            for sha in [*chunks, tip]:
                git("push", "-q", "origin", f"{sha}:refs/heads/{name}", tries=4)
        print(f"{name}: {'would be' if opt.dry_run else 'now'} at r{history[-1][1]} "
              f"({len(new)} new, {tip[:10]})")
        for path, rev, author, date, msg in history[-min(len(new), 30):] if new else []:
            print(f"  r{rev} {date[:10]} {author}: {(msg.strip() or '-').splitlines()[0]}")

    for name in heads.keys() - todo.keys() - {"mirror-tools"}:
        problems.append(f"{name}: no longer in SVN /branches; the git branch was kept")
    for p in problems:
        print("ATTENTION", p)
    return 0


if __name__ == "__main__":
    sys.exit(main())
