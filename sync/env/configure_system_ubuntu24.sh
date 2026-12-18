#!/usr/bin/env bash
# Configure an Ubuntu 24.04 computer for XWCToolkit's apps as magao-x-setup configures MagAO-X's computers:
# users, groups, the /opt/MagAOX folders, sudo rules and shell aliases, the machine's role, shared memory for
# image streams, and a few system settings. Run once per machine, with sudo (or as root), after
# install_xwctk_deps_ubuntu24.sh. Running it again is safe: it adds what is missing and sets owners and
# permissions again.
#
#   bash sync/env/configure_system_ubuntu24.sh [--role <role>]
#
# --role <role> sets MAGAOX_ROLE for every login (/etc/profile.d/magaox_role.sh). xctrl starts the apps listed in
# /opt/MagAOX/config/proclist_<role>.txt; MagAO-X uses "workstation" for computers that are not part of the
# instrument. Without --role an existing setting is kept.
#
# Follows magao-x-setup f372a9b (2026-12-14): configure_system/setup_users_and_groups.sh,
# ensure_dirs_and_perms.sh, configure_xsup_sudoers_aliases.sh, configure_trusted_sudoers.sh,
# configure_ubuntu_24.sh and increase_fs_watcher_limits.sh, the role and journal steps of
# install/pre_provision.sh, and the /milk/shm mount of first_party/install_milk_and_cacao.sh, for a computer that
# is not one of MagAO-X's instrument computers. Differences from MagAO-X:
#  - xsup and xdev get no password: become them with 'xsupify' or 'xdevify' (or log in with an SSH key in their
#    authorized_keys). xdev is in the sudo group, as in MagAO-X, but can only use sudo once someone gives it a
#    password.
#  - The role is optional and may be any name of letters, digits, - and _ (MagAO-X asks for it, and accepts AOC,
#    RTC, ICC, TIC, TOC or workstation).
#  - /milk/shm is set up for every role, and a failed mount is reported without stopping the script (MagAO-X skips
#    it for its ci and container roles, and stops if the mount fails).
#  - The sudo rules for developers leave out MagAO-X's own directory groups (xwcl-admin, xwcl-dev), and are in
#    /etc/sudoers.d/00-trusted (MagAO-X: trusted, skipped when its setup is run by the user ubuntu, the default
#    user of cloud images). sudo uses the last rule that matches, and files in /etc/sudoers.d are read in name
#    order: read first, these rules leave existing ones in place, such as the passwordless sudo that cloud images
#    give their user.
#  - Not done: MagAO-X's per-user data folders, its instrument-only users (xbackup, guestobs) and settings
#    (firewall, cloud-init removal, power keys, not waiting for the network at boot, cpusets), and hiding the
#    login banner.
#  - The journal and file-watch settings are drop-in files in /etc/systemd/journald.conf.d and /etc/sysctl.d
#    rather than lines added to /etc/systemd/journald.conf and /etc/sysctl.conf, and the file-watch limit is only
#    ever raised (recent kernels set a higher default on computers with much memory).
#  - Group and other write permission is removed from /opt/MagAOX itself (MagAO-X only sets its owner), as setuid
#    apps require for plugins.
#  - Home folders take their user's primary group (MagAO-X: magaox), and the setgid bit is set on folders only.
#  - XWCToolkit's folders: plugins, for app packages' log plugins (owned by root and writable only by root, as
#    setuid apps require), and apps, where app packages are cloned (like source).
#  - An empty config/magaox.conf is made if there is none: apps do not start without it.
set -euo pipefail
[[ $EUID -eq 0 ]] || exec sudo bash "$0" "$@"

role=""
while [[ $# -gt 0 ]]; do
    case $1 in
        --role)
            if [[ $# -lt 2 ]]; then echo "usage: $0 [--role <role>]" >&2; exit 2; fi
            role=$2; shift 2 ;;
        *) echo "usage: $0 [--role <role>]" >&2; exit 2 ;;
    esac
done
if [[ -n $role && ! $role =~ ^[A-Za-z0-9_-]+$ ]]; then
    echo "--role: use letters, digits, - and _ only" >&2; exit 2
fi

PREFIX=/opt/MagAOX                # XWCToolkit's XWCTK_PREFIX
instrument_user=xsup              # runs the instrument's apps
dev_user=xdev                     # shared developer account
instrument_group=magaox           # people who run the apps
instrument_dev_group=magaox-dev   # people who develop them
instrument_group_gid=2000         # MagAO-X's group IDs, so files keep their group across MagAO-X machines
instrument_dev_group_gid=2001

step() { echo; echo "=== $*"; }
setgid_dirs() { find "$1" -type d -exec chmod g+rxs {} +; }   # new files in these folders take the folder's group

step "Groups"
ensure_group() { # <name> <ID>
    if getent group "$1" > /dev/null; then
        echo "group $1 exists"
    elif getent group "$2" > /dev/null; then
        groupadd "$1"; echo "group $1 created (ID $2 is already used, so with another ID)"
    else
        groupadd -g "$2" "$1"; echo "group $1 created, ID $2"
    fi
}
ensure_group "$instrument_group" "$instrument_group_gid"
ensure_group "$instrument_dev_group" "$instrument_dev_group_gid"

step "Users"
ensure_user() { # <name> <primary group>
    local user=$1 group=$2
    if getent passwd "$user" > /dev/null; then
        echo "user $user exists"
    else
        useradd --create-home --user-group --shell /bin/bash "$user"   # no password
        echo "user $user created, without a password"
    fi
    usermod -g "$group" -aG "$instrument_group" "$user"
    if getent group systemd-journal > /dev/null; then usermod -aG systemd-journal "$user"; fi   # read the system log
    install -d -m 700 -o "$user" -g "$group" "/home/$user/.ssh"
    [[ -e /home/$user/.ssh/authorized_keys ]] || install -m 600 -o "$user" -g "$group" /dev/null "/home/$user/.ssh/authorized_keys"
    chown "$user:$group" "/home/$user"
}
ensure_user "$dev_user" "$instrument_dev_group"
ensure_user "$instrument_user" "$instrument_group"
for g in sudo wheel; do
    if getent group "$g" > /dev/null; then usermod -aG "$g" "$dev_user"; break; fi
done
if [[ ! -e /home/$instrument_user/.ssh/id_ed25519 ]] && command -v ssh-keygen > /dev/null; then
    runuser -u "$instrument_user" -- ssh-keygen -t ed25519 -N "" -q -f "/home/$instrument_user/.ssh/id_ed25519"
    echo "SSH key created for $instrument_user"
fi

# The person running this script joins both groups, and git trusts the shared clones in source and apps,
# which are owned by root (as MagAO-X's setup does for its user).
if [[ -n ${SUDO_USER:-} && $SUDO_USER != root ]]; then
    usermod -aG "$instrument_group,$instrument_dev_group" "$SUDO_USER"
    echo "$SUDO_USER is in groups $instrument_group and $instrument_dev_group: log out and back in for this to take effect"
    if command -v git > /dev/null; then
        runuser -u "$SUDO_USER" -- env HOME="$(getent passwd "$SUDO_USER" | cut -d: -f6)" \
            git config --global --replace-all safe.directory '*'
    fi
fi

step "Folders in $PREFIX"
mkdir -p "$PREFIX"/{bin,calib,config,.cache,drivers/fifos,logs,rawimages,telem,secrets,source,apps,sys,vendor,plugins}
chown root:root "$PREFIX"
chmod go-w "$PREFIX"

chown -R root:"$instrument_group" "$PREFIX/calib"
chmod -R u=rwX,g=rwX,o=rX "$PREFIX/calib"
setgid_dirs "$PREFIX/calib"

# On MagAO-X's instrument computers config may be a remote (NFS) mount that its server manages
if awk -v d="$PREFIX/config" '$2 == d && ($3 ~ /^nfs/ || $3 == "autofs") { found=1 } END { exit !found }' /proc/self/mounts; then
    echo "$PREFIX/config is a remote mount: its permissions are left as they are"
else
    chown -R root:"$instrument_dev_group" "$PREFIX/config"
    chmod -R u=rwX,g=rwX,o=rX "$PREFIX/config"
    setgid_dirs "$PREFIX/config"
    if [[ ! -e $PREFIX/config/magaox.conf ]]; then
        install -m 664 -o root -g "$instrument_dev_group" /dev/null "$PREFIX/config/magaox.conf"
        echo "created an empty $PREFIX/config/magaox.conf"
    fi
fi

chown -R root:"$instrument_dev_group" "$PREFIX/.cache"
chmod -R u=rwX,g=rwX,o=rX "$PREFIX/.cache"
setgid_dirs "$PREFIX/.cache"

# not -R, so that the setuid bits of installed apps are kept
chown root:root "$PREFIX/bin"
chmod u+rwX,g+rX,o+rX "$PREFIX/bin"

chown -R root:root "$PREFIX/drivers"
chmod -R u=rwX,g=rwX,o=rX "$PREFIX/drivers"
chown -R root:"$instrument_group" "$PREFIX/drivers/fifos"

for d in logs rawimages telem; do
    chown -RP "$instrument_user:$instrument_group" "$PREFIX/$d"
    chmod -R u=rwX,g=rwX,o=rX "$PREFIX/$d"
    setgid_dirs "$PREFIX/$d"
done

chown -R root:root "$PREFIX/secrets"
chmod -R u=rwX,g=X,o=X "$PREFIX/secrets"

# u+ and g+ rather than =, as in MagAO-X: adds permissions, removes none
for d in source apps; do
    chown -R root:"$instrument_dev_group" "$PREFIX/$d"
    chmod -R u+rwX,g+rwX,o+rX "$PREFIX/$d"
    setgid_dirs "$PREFIX/$d"
done

chown -R root:root "$PREFIX/sys"
chmod -R u=rwX,g=rX,o=rX "$PREFIX/sys"

chown root:"$instrument_dev_group" "$PREFIX/vendor"
chmod u=rwX,g=rwX,o=rX "$PREFIX/vendor"
setgid_dirs "$PREFIX/vendor"

# Setuid apps load a plugin only if it and every folder above it are owned by root and writable only by root
chown -R root:root "$PREFIX/plugins"
chmod -R go-w "$PREFIX/plugins"

step "Shared memory for image streams (/milk/shm)"
# milk's ImageStreamIO keeps image streams in MILK_SHM_DIR (/milk/shm, set by install_xwctk_deps_ubuntu24.sh): a
# file system in memory, mounted at every boot, writable by the instrument group.
mkdir -p /milk/shm
if grep -q "/milk/shm" /etc/fstab; then
    echo "/milk/shm is in /etc/fstab already"
else
    echo "tmpfs /milk/shm tmpfs rw,nosuid,nodev,uid=$instrument_user,gid=$instrument_group,mode=3775 0 0" >> /etc/fstab
    echo "/milk/shm added to /etc/fstab"
fi
if ! mountpoint -q /milk/shm; then
    mount /milk/shm || echo "could not mount /milk/shm now; it is mounted at the next boot"
fi

step "Role: MAGAOX_ROLE"
if [[ -n $role ]]; then
    echo "export MAGAOX_ROLE=$role" > /etc/profile.d/magaox_role.sh
    echo "MAGAOX_ROLE=$role, for every login (/etc/profile.d/magaox_role.sh)"
elif [[ -e /etc/profile.d/magaox_role.sh ]]; then
    echo "kept: $(cat /etc/profile.d/magaox_role.sh)"
else
    echo "no role set: give --role <role>, or tell xctrl with its --role option"
fi

step "Shell aliases"
cat > /etc/profile.d/xsupify.sh <<'HERE'
#!/usr/bin/env bash
alias xsupify="/usr/bin/sudo -u xsup -i"
alias xsupdo="/usr/bin/sudo -u xsup"
alias xdevify="/usr/bin/sudo -u xdev -i"
alias xdevdo="/usr/bin/sudo -u xdev"
HERE
echo "alias teldump='logdump --dir=$PREFIX/telem --ext=.bintel'" > /etc/profile.d/teldump.sh
# Terminal windows of a desktop session are not login shells, so they would not read /etc/profile.d
if ! grep -q profile.d /etc/bash.bashrc; then
    cat >> /etc/bash.bashrc <<'HERE'
if [ -d /etc/profile.d ]; then
  for i in /etc/profile.d/*.sh; do
    if [ -r $i ]; then
      . $i
    fi
  done
  unset i
fi
HERE
    echo "/etc/bash.bashrc reads /etc/profile.d"
fi
echo "xsupify, xsupdo, xdevify, xdevdo, teldump"

step "Sudo rules"
install_sudoers() { # <name>, rules on stdin: checked with visudo before they are installed
    local scratch
    scratch=$(mktemp)
    cat > "$scratch"
    visudo -cqf "$scratch"
    install -o root -g root -m 440 "$scratch" "/etc/sudoers.d/$1"
    rm -f "$scratch"
    echo "/etc/sudoers.d/$1 installed"
}
if command -v visudo > /dev/null; then
    install_sudoers xsup <<HERE
# keep MAGAOX_ROLE set for any sudo'd command
Defaults env_keep += "MAGAOX_ROLE"
# keep entire environment when becoming $instrument_user
Defaults>$instrument_user !env_reset
Defaults>$instrument_user !secure_path
# disable password authentication to become $instrument_user
%$instrument_group ALL = ($instrument_user) NOPASSWD: ALL
%$instrument_group ALL = (root) NOPASSWD: $PREFIX/bin/write_magaox_pidfile
HERE
    admin_group=sudo
    getent group sudo > /dev/null || admin_group=wheel
    install_sudoers 00-trusted <<HERE
User_Alias TRUSTED = %$admin_group
Defaults:TRUSTED !env_reset
Defaults:TRUSTED !secure_path
# developers have sudo, with their own password
%$instrument_dev_group    ALL=(ALL)       ALL
HERE
else
    echo "sudo is not installed: no sudo rules"
fi

step "System settings"
if [[ -d /usr/share/unattended-upgrades ]]; then
    cp /usr/share/unattended-upgrades/20auto-upgrades-disabled /etc/apt/apt.conf.d/
    echo "automatic upgrades turned off"
fi
mkdir -p /etc/systemd/journald.conf.d
printf '[Journal]\nStorage=persistent\n' > /etc/systemd/journald.conf.d/50-persistent.conf
echo "the system log is kept across reboots (from the next boot)"
watches=$(cat /proc/sys/fs/inotify/max_user_watches 2>/dev/null || echo 0)
if [[ -e /etc/sysctl.d/60-inotify-watches.conf || $watches -lt 524288 ]]; then
    echo "fs.inotify.max_user_watches=524288" > /etc/sysctl.d/60-inotify-watches.conf
    sysctl -q -p /etc/sysctl.d/60-inotify-watches.conf 2>/dev/null || echo "file-watch limit set from the next boot"
    echo "file-watch limit raised to 524288 (for VS Code over SSH)"
else
    echo "file-watch limit is $watches already"
fi

step "Done"
ls -la "$PREFIX"
echo
echo "Log out and back in, so that your new groups, MAGAOX_ROLE and the aliases take effect."
