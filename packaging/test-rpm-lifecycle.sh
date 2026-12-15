#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RPM_PATH="$1"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
UPGRADE_DIR="$(mktemp -d)"
SENTINEL="# wbstreamer-fedora-rpm-rollback-test"

if [[ "${PACKAGE_TEST_DISPOSABLE:-0}" != "1" || "$EUID" -ne 0 ]]; then
  echo "Run only as root inside an explicitly disposable Fedora container/VM." >&2
  exit 2
fi
[[ -f "$RPM_PATH" ]] || { echo "RPM package does not exist: $RPM_PATH" >&2; exit 2; }
BASE_VERSION="$(rpm -qp --qf '%{VERSION}' "$RPM_PATH")"
IFS='.' read -r VERSION_MAJOR VERSION_MINOR VERSION_PATCH <<< "$BASE_VERSION"
UPGRADE_VERSION="${UPGRADE_PACKAGE_VERSION:-$VERSION_MAJOR.$VERSION_MINOR.$((VERSION_PATCH + 1))}"

cleanup() {
  dnf -y remove wbstreamingserver >/dev/null 2>&1 || rpm -e wbstreamingserver >/dev/null 2>&1 || true
  rm -f /etc/wbstreamingserver.conf /etc/wbstreamingserver.conf.rpmnew /etc/wbstreamingserver.conf.rpmsave
  userdel wbstreamer >/dev/null 2>&1 || true
  groupdel wbstreamer >/dev/null 2>&1 || true
  rm -rf "$UPGRADE_DIR"
}
trap cleanup EXIT

assert_version() {
  local expected="$1"
  local actual
  actual="$(rpm -q --qf '%{VERSION}' wbstreamingserver)"
  [[ "$actual" == "$expected" ]] || { echo "Expected RPM $expected, found $actual" >&2; exit 1; }
}
verify_unit() {
  test -x /usr/bin/fpv-streamer
  test -f /etc/wbstreamingserver.conf
  test -f /usr/lib/systemd/system/fpv-streamer.service
  systemd-analyze verify /usr/lib/systemd/system/fpv-streamer.service
  if [[ -L /etc/systemd/system/multi-user.target.wants/fpv-streamer.service ]]; then
    echo "Package unexpectedly enabled fpv-streamer.service" >&2
    exit 1
  fi
  /usr/bin/fpv-streamer --help >/dev/null
}

echo "Fedora release: $(cat /etc/fedora-release)"
rpm -qp --requires "$RPM_PATH"
echo "Installing v0.0.1 through DNF with dependency resolution enabled"
dnf -y install --nogpgcheck "$RPM_PATH"
assert_version "$BASE_VERSION"
verify_unit
printf '%s
' "$SENTINEL" >> /etc/wbstreamingserver.conf

echo "Building native Fedora v$UPGRADE_VERSION RPM"
PACKAGE_VERSION="$UPGRADE_VERSION" PACKAGE_ARCH=amd64 BUILD_DEB=0 BUILD_DIR="$BUILD_DIR" OUTPUT_DIR="$UPGRADE_DIR"   bash "$ROOT_DIR/packaging/build-linux-packages.sh"
shopt -s nullglob
upgrade_rpms=("$UPGRADE_DIR"/wbstreamingserver-"$UPGRADE_VERSION"-1.*.rpm)
[[ ${#upgrade_rpms[@]} -eq 1 ]] || { echo "Expected one v$UPGRADE_VERSION RPM" >&2; exit 1; }

echo "Upgrading to v$UPGRADE_VERSION through DNF with dependency resolution enabled"
dnf -y install --nogpgcheck "${upgrade_rpms[0]}"
assert_version "$UPGRADE_VERSION"
grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf

echo "Downgrading to v$BASE_VERSION with RPM dependency checks still enabled"
rpm -Uvh --nosignature --oldpackage "$RPM_PATH"
assert_version "$BASE_VERSION"
grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf

echo "Removing package and checking config/account semantics"
dnf -y remove wbstreamingserver
if [[ -f /etc/wbstreamingserver.conf ]]; then
  grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf
elif [[ -f /etc/wbstreamingserver.conf.rpmsave ]]; then
  grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf.rpmsave
else
  echo "RPM erase removed modified config without preserving it" >&2
  exit 1
fi
if getent passwd wbstreamer >/dev/null || getent group wbstreamer >/dev/null; then
  echo "RPM erase left the wbstreamer system account behind" >&2
  exit 1
fi
if [[ -e /usr/lib/systemd/system/fpv-streamer.service ]]; then
  echo "RPM erase left the systemd unit behind" >&2
  exit 1
fi
echo "PASS: Fedora-native RPM dependency resolution, install, upgrade, downgrade, config preservation, systemd verification and erase."
