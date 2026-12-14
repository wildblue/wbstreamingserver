#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEB_PATH="$1"
RPM_PATH="$2"
ARCH="${PACKAGE_ARCH:?Set PACKAGE_ARCH to amd64 or arm64}"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
UPGRADE_DIR="$(mktemp -d)"
SENTINEL="# wbstreamer-package-upgrade-preservation-test"

if [[ "${PACKAGE_TEST_DISPOSABLE:-0}" != "1" ]]; then
  echo "Refusing package install/erase tests outside an explicitly disposable runner/container." >&2
  exit 2
fi
if (( EUID == 0 )); then SUDO=(); else SUDO=(sudo); fi
[[ -f "$DEB_PATH" && -f "$RPM_PATH" ]] || { echo "Both DEB and RPM paths must exist" >&2; exit 2; }
BASE_VERSION="$(dpkg-deb -f "$DEB_PATH" Version)"
RPM_BASE_VERSION="$(rpm -qp --qf '%{VERSION}' "$RPM_PATH")"
[[ "$BASE_VERSION" == "$RPM_BASE_VERSION" ]] || {
  echo "DEB/RPM package versions differ: $BASE_VERSION vs $RPM_BASE_VERSION" >&2
  exit 1
}
IFS='.' read -r VERSION_MAJOR VERSION_MINOR VERSION_PATCH <<< "$BASE_VERSION"
UPGRADE_VERSION="${UPGRADE_PACKAGE_VERSION:-$VERSION_MAJOR.$VERSION_MINOR.$((VERSION_PATCH + 1))}"

cleanup() {
  "${SUDO[@]}" dpkg -P wbstreamingserver >/dev/null 2>&1 || true
  "${SUDO[@]}" rpm -e wbstreamingserver >/dev/null 2>&1 || true
  "${SUDO[@]}" rm -f /etc/wbstreamingserver.conf /etc/wbstreamingserver.conf.rpmnew /etc/wbstreamingserver.conf.rpmsave
  "${SUDO[@]}" userdel wbstreamer >/dev/null 2>&1 || true
  "${SUDO[@]}" groupdel wbstreamer >/dev/null 2>&1 || true
  rm -rf "$UPGRADE_DIR"
}
trap cleanup EXIT

assert_deb_version() {
  local expected="$1"
  local actual
  actual="$("${SUDO[@]}" dpkg-query -W -f='${Version}' wbstreamingserver)"
  [[ "$actual" == "$expected" ]] || { echo "Expected DEB $expected, found $actual" >&2; exit 1; }
}
assert_rpm_version() {
  local expected="$1"
  local actual
  actual="$("${SUDO[@]}" rpm -q --qf '%{VERSION}' wbstreamingserver)"
  [[ "$actual" == "$expected" ]] || { echo "Expected RPM $expected, found $actual" >&2; exit 1; }
}
verify_installed_unit() {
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

echo "Testing DEB clean install, upgrade, rollback and config preservation"
"${SUDO[@]}" dpkg -i "$DEB_PATH"
assert_deb_version "$BASE_VERSION"
verify_installed_unit
printf '%s\n' "$SENTINEL" | "${SUDO[@]}" tee -a /etc/wbstreamingserver.conf >/dev/null

echo "Building v$UPGRADE_VERSION DEB/RPM packages for upgrade and rollback tests"
PACKAGE_VERSION="$UPGRADE_VERSION" PACKAGE_ARCH="$ARCH" BUILD_DIR="$BUILD_DIR" OUTPUT_DIR="$UPGRADE_DIR" \
  bash "$ROOT_DIR/packaging/build-linux-packages.sh"
shopt -s nullglob
upgrade_debs=("$UPGRADE_DIR"/wbstreamingserver_"$UPGRADE_VERSION"_*.deb)
upgrade_rpms=("$UPGRADE_DIR"/wbstreamingserver-"$UPGRADE_VERSION"-1.*.rpm)
[[ ${#upgrade_debs[@]} -eq 1 && ${#upgrade_rpms[@]} -eq 1 ]] || {
  echo "Expected exactly one v$UPGRADE_VERSION DEB and RPM package" >&2
  exit 1
}

"${SUDO[@]}" dpkg -i "${upgrade_debs[0]}"
assert_deb_version "$UPGRADE_VERSION"
grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf
"${SUDO[@]}" dpkg -i --force-downgrade "$DEB_PATH"
assert_deb_version "$BASE_VERSION"
grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf
"${SUDO[@]}" dpkg -r wbstreamingserver
grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf
"${SUDO[@]}" dpkg -P wbstreamingserver
if getent passwd wbstreamer >/dev/null || getent group wbstreamer >/dev/null; then
  echo "DEB purge left the wbstreamer system account behind" >&2
  exit 1
fi

echo "Testing RPM clean install, upgrade and rollback mechanics on Ubuntu (dependency resolution is not qualified here)"
"${SUDO[@]}" rpm -Uvh --nodeps "$RPM_PATH"
assert_rpm_version "$BASE_VERSION"
verify_installed_unit
printf '%s\n' "$SENTINEL" | "${SUDO[@]}" tee -a /etc/wbstreamingserver.conf >/dev/null
"${SUDO[@]}" rpm -Uvh --nodeps "${upgrade_rpms[0]}"
assert_rpm_version "$UPGRADE_VERSION"
grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf
"${SUDO[@]}" rpm -Uvh --oldpackage --nodeps "$RPM_PATH"
assert_rpm_version "$BASE_VERSION"
grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf
"${SUDO[@]}" rpm -e wbstreamingserver
if [[ -f /etc/wbstreamingserver.conf ]]; then
  grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf
elif [[ -f /etc/wbstreamingserver.conf.rpmsave ]]; then
  grep -Fq "$SENTINEL" /etc/wbstreamingserver.conf.rpmsave
else
  echo "RPM uninstall removed the modified configuration unexpectedly" >&2
  exit 1
fi
if getent passwd wbstreamer >/dev/null || getent group wbstreamer >/dev/null; then
  echo "RPM erase left the wbstreamer system account behind" >&2
  exit 1
fi

echo "PASS: DEB and RPM v0.0.1 install, v$UPGRADE_VERSION upgrade, v$BASE_VERSION rollback, config preservation and systemd unit parsing."
