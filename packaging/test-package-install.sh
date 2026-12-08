#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEB_PATH="${1:?Usage: test-package-install.sh package.deb package.rpm}"
RPM_PATH="${2:?Usage: test-package-install.sh package.deb package.rpm}"
ARCH="${PACKAGE_ARCH:?Set PACKAGE_ARCH to amd64 or arm64}"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
UPGRADE_DIR="$(mktemp -d)"
SENTINEL="# wbstreamer-package-upgrade-preservation-test"
cleanup() {
  sudo dpkg -P wbstreamingserver >/dev/null 2>&1 || true
  sudo rpm -e wbstreamingserver >/dev/null 2>&1 || true
  sudo rm -f /etc/wbstreamingserver.conf /etc/wbstreamingserver.conf.rpmnew /etc/wbstreamingserver.conf.rpmsave
  rm -rf "$UPGRADE_DIR"
}
trap cleanup EXIT

[[ -f "$DEB_PATH" && -f "$RPM_PATH" ]] || { echo "Both DEB and RPM paths must exist" >&2; exit 2; }

echo "Testing DEB clean install"
sudo dpkg -i "$DEB_PATH"
test -x /usr/bin/fpv-streamer
test -f /etc/wbstreamingserver.conf
test -f /usr/lib/systemd/system/fpv-streamer.service
/usr/bin/fpv-streamer --help >/dev/null
printf '%s\n' "$SENTINEL" | sudo tee -a /etc/wbstreamingserver.conf >/dev/null

echo "Building a higher-version package to verify upgrade semantics"
PACKAGE_VERSION=0.0.2 PACKAGE_ARCH="$ARCH" BUILD_DIR="$BUILD_DIR" OUTPUT_DIR="$UPGRADE_DIR" \
  bash "$ROOT_DIR/packaging/build-linux-packages.sh"
sudo dpkg -i "$UPGRADE_DIR"/wbstreamingserver_0.0.2_*.deb
grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf
sudo dpkg -r wbstreamingserver
test -f /etc/wbstreamingserver.conf
sudo dpkg -P wbstreamingserver
if getent passwd wbstreamer >/dev/null; then
  echo "DEB purge left the wbstreamer system user behind" >&2
  exit 1
fi

echo "Testing RPM clean install and upgrade"
sudo rpm -Uvh --nodeps "$RPM_PATH"
test -x /usr/bin/fpv-streamer
test -f /etc/wbstreamingserver.conf
test -f /usr/lib/systemd/system/fpv-streamer.service
/usr/bin/fpv-streamer --help >/dev/null
printf '%s\n' "$SENTINEL" | sudo tee -a /etc/wbstreamingserver.conf >/dev/null
sudo rpm -Uvh --nodeps "$UPGRADE_DIR"/wbstreamingserver-0.0.2-1.*.rpm
grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf
sudo rpm -e wbstreamingserver
if [[ -f /etc/wbstreamingserver.conf ]]; then
  echo "RPM uninstall retained the modified config as expected"
elif [[ -f /etc/wbstreamingserver.conf.rpmsave ]]; then
  echo "RPM uninstall preserved the modified config as .rpmsave"
else
  echo "RPM uninstall removed the modified configuration unexpectedly" >&2
  exit 1
fi

echo "PASS: DEB and RPM clean install, binary smoke, upgrade and configuration-preservation checks."
