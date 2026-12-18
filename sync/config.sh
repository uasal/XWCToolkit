# sync/config.sh: the pinned inputs of a sync. Change these, and only these, to sync to a newer MagAOX.
# Every other file under sync/ says HOW to sync; this file says WHAT to sync.

# MagAOX repository and the exact commit of its dev branch to bring in.
MAGAOX_URL=https://github.com/magao-x/MagAOX.git
MAGAOX_BRANCH=dev
MAGAOX_COMMIT=561904658fdef6dd584ff4328901f92c3464f841     # dev, 2026-12-14

# The MagAOX dev commit that XWCToolkit's January 2026 import (aaf6f82) was copied from.
# Recorded once, in the first sync, so git knows which MagAOX changes XWCToolkit already has.
MAGAOX_JANUARY_BASE=d212641c7ea5bd8cfe5c580a336448e244a3f938  # = acb98678^2, 2026-01-06

# Name of the branch the sync creates, and of the folder holding this sync's XWCToolkit-side updates
# (sync/updates/<SYNC_NAME>/*.patch), if it needs any.
SYNC_NAME=stage1-dev

# Tool versions. sync/sync.py refuses to run with any other version.
GIT_FILTER_REPO_VERSION=2.47.0

# Author and committer of the commits the pipeline creates. Their dates are set to MAGAOX_COMMIT's date,
# so that the same inputs always give the same commit IDs.
SYNC_AUTHOR_NAME="XWCToolkit sync"
SYNC_AUTHOR_EMAIL="xwctk-sync@users.noreply.github.com"
