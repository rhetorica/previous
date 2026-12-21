# Mirror tools

`sync.py` keeps this repository in step with the
[Previous SVN repository](https://sourceforge.net/p/previous/code/). It lives on
its own branch, `mirror-tools`, so that the mirrored branches hold upstream's
files and nothing else.

    apt-get install -y subversion
    python3 sync.py             # --dry-run replays without pushing

| SVN | git |
| --- | --- |
| `/trunk` | `trunk` |
| `/branches/branch_NAME` | `NAME` |

- One git commit per SVN revision, with the original author, date and message.
  The `git-svn-id` line at the end of each message names the revision.
- `trunk` and every SVN branch changed in the last 365 days are mirrored, so a
  new active branch is picked up by itself. A branch already here stays mirrored.
- Files are stored byte for byte. SVN keywords are not expanded, and empty
  directories are dropped because git can't hold them.
- Each tree is exactly what SVN has. Don't commit to the mirrored branches: the
  next upstream revision would replace the change. Work in a fork.
- Nothing is force-pushed. Lines starting with `ATTENTION` in the output need a
  person: a branch was deleted, or recreated, upstream.
