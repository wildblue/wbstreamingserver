#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
OUTPUT_DIR="${OUTPUT_DIR:-$ROOT_DIR/dist}"
VERSION="${PACKAGE_VERSION:?Set PACKAGE_VERSION without the leading v}"
ARCH="${PACKAGE_ARCH:?Set PACKAGE_ARCH to amd64 or arm64}"
BUILD_DEB="${BUILD_DEB:-1}"
[[ "$BUILD_DEB" == "0" || "$BUILD_DEB" == "1" ]] || { echo "BUILD_DEB must be 0 or 1" >&2; exit 2; }
PACKAGE="wbstreamingserver"
BIN="$BUILD_DIR/fpv-streamer"

[[ -x "$BIN" ]] || { echo "Missing compiled executable: $BIN" >&2; exit 1; }
[[ "$VERSION" =~ ^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$ ]] || {
  echo "Invalid package version: $VERSION" >&2; exit 2;
}
case "$ARCH" in
  amd64) DEB_ARCH=amd64; RPM_ARCH=x86_64 ;;
  arm64) DEB_ARCH=arm64; RPM_ARCH=aarch64 ;;
  *) echo "Unsupported package architecture: $ARCH" >&2; exit 2 ;;
esac

rm -rf "$OUTPUT_DIR"
mkdir -p "$OUTPUT_DIR"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
ROOT="$WORK/root"
mkdir -p "$ROOT/usr/bin" "$ROOT/usr/lib/systemd/system" "$ROOT/etc" "$ROOT/usr/share/doc/$PACKAGE"
install -m 0755 "$BIN" "$ROOT/usr/bin/fpv-streamer"
install -m 0644 "$ROOT_DIR/packaging/fpv-streamer.service" "$ROOT/usr/lib/systemd/system/fpv-streamer.service"
install -m 0644 "$ROOT_DIR/packaging/wbstreamingserver.conf" "$ROOT/etc/wbstreamingserver.conf"
install -m 0644 "$ROOT_DIR/LICENSE" "$ROOT/usr/share/doc/$PACKAGE/copyright"
install -m 0644 "$ROOT_DIR/README.md" "$ROOT/usr/share/doc/$PACKAGE/README.md"

if [[ "$BUILD_DEB" == "1" ]]; then
DEBIAN="$ROOT/DEBIAN"
mkdir -p "$DEBIAN"
mkdir -p "$WORK/debian"
cat > "$WORK/debian/control" <<'EOF'
Source: wbstreamingserver
Section: video
Priority: optional
Maintainer: wildblue Development
Standards-Version: 4.6.2

Package: wbstreamingserver
Architecture: any
Description: FPV video streaming server
 Linux video capture, encoding and RTP/UDP streaming service.
EOF
DEPENDS="$(cd "$WORK" && dpkg-shlibdeps -O -e "$ROOT/usr/bin/fpv-streamer" 2>"$WORK/shlibdeps.log" | sed -n 's/^shlibs:Depends=//p' | head -n1)"
if [[ -z "$DEPENDS" ]]; then
  cat "$WORK/shlibdeps.log" >&2
  echo "dpkg-shlibdeps did not produce runtime dependencies" >&2
  exit 1
fi
cat > "$DEBIAN/control" <<EOF
Package: $PACKAGE
Version: $VERSION
Section: video
Priority: optional
Architecture: $DEB_ARCH
Maintainer: wildblue Development
Depends: $DEPENDS
Description: FPV video streaming server
 Linux video capture, encoding and RTP/UDP streaming service.
EOF
printf '%s\n' '/etc/wbstreamingserver.conf' > "$DEBIAN/conffiles"
cat > "$DEBIAN/preinst" <<'EOF'
#!/bin/sh
set -e
if ! getent group wbstreamer >/dev/null; then addgroup --system wbstreamer; fi
if ! getent passwd wbstreamer >/dev/null; then
  adduser --system --ingroup wbstreamer --no-create-home --home /var/lib/wbstreamer --disabled-login wbstreamer
fi
if getent group video >/dev/null; then adduser wbstreamer video || true; fi
exit 0
EOF
cat > "$DEBIAN/postinst" <<'EOF'
#!/bin/sh
set -e
if command -v systemctl >/dev/null 2>&1; then systemctl daemon-reload || true; fi
exit 0
EOF
cat > "$DEBIAN/prerm" <<'EOF'
#!/bin/sh
set -e
if [ "$1" = remove ] && command -v systemctl >/dev/null 2>&1; then
  systemctl stop fpv-streamer.service || true
fi
exit 0
EOF
cat > "$DEBIAN/postrm" <<'EOF'
#!/bin/sh
set -e
if command -v systemctl >/dev/null 2>&1; then systemctl daemon-reload || true; fi
if [ "$1" = purge ]; then
  if getent passwd wbstreamer >/dev/null; then deluser wbstreamer || true; fi
  if getent group wbstreamer >/dev/null; then delgroup wbstreamer || true; fi
fi
exit 0
EOF
chmod 0755 "$DEBIAN/preinst" "$DEBIAN/postinst" "$DEBIAN/prerm" "$DEBIAN/postrm"
dpkg-deb --build --root-owner-group "$ROOT" "$OUTPUT_DIR/${PACKAGE}_${VERSION}_${DEB_ARCH}.deb"

fi
RPM_TOP="$WORK/rpmbuild"
mkdir -p "$RPM_TOP"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
cat > "$RPM_TOP/SPECS/$PACKAGE.spec" <<'EOF'
Name: wbstreamingserver
Version: %{_version}
Release: 1%{?dist}
Summary: FPV video streaming server
License: MIT
BuildArch: %{_target_arch}
AutoReqProv: yes
%description
Linux video capture, encoding and RTP/UDP streaming service.
%install
mkdir -p %{buildroot}/usr/bin %{buildroot}/usr/lib/systemd/system %{buildroot}/etc %{buildroot}/usr/share/doc/wbstreamingserver
install -m 0755 %{_pkgroot}/usr/bin/fpv-streamer %{buildroot}/usr/bin/fpv-streamer
install -m 0644 %{_pkgroot}/usr/lib/systemd/system/fpv-streamer.service %{buildroot}/usr/lib/systemd/system/fpv-streamer.service
install -m 0644 %{_pkgroot}/etc/wbstreamingserver.conf %{buildroot}/etc/wbstreamingserver.conf
install -m 0644 %{_pkgroot}/usr/share/doc/wbstreamingserver/copyright %{buildroot}/usr/share/doc/wbstreamingserver/copyright
install -m 0644 %{_pkgroot}/usr/share/doc/wbstreamingserver/README.md %{buildroot}/usr/share/doc/wbstreamingserver/README.md
%pre
getent group wbstreamer >/dev/null || groupadd -r wbstreamer
getent passwd wbstreamer >/dev/null || useradd -r -g wbstreamer -d /var/lib/wbstreamer -s /sbin/nologin wbstreamer
if getent group video >/dev/null; then usermod -a -G video wbstreamer || :; fi
%post
if command -v systemctl >/dev/null 2>&1; then systemctl daemon-reload || :; fi
%preun
if [ "$1" -eq 0 ] && command -v systemctl >/dev/null 2>&1; then systemctl stop fpv-streamer.service || :; fi
%postun
if [ "$1" -eq 0 ]; then
  if getent passwd wbstreamer >/dev/null; then userdel wbstreamer || :; fi
  if getent group wbstreamer >/dev/null; then groupdel wbstreamer || :; fi
fi
if command -v systemctl >/dev/null 2>&1; then systemctl daemon-reload || :; fi
%files
%config(noreplace) /etc/wbstreamingserver.conf
/usr/bin/fpv-streamer
/usr/lib/systemd/system/fpv-streamer.service
/usr/share/doc/wbstreamingserver/copyright
/usr/share/doc/wbstreamingserver/README.md
EOF
rpmbuild -bb --define "_topdir $RPM_TOP" --define "_version $VERSION" --define "_target_arch $RPM_ARCH" --define "_pkgroot $ROOT" "$RPM_TOP/SPECS/$PACKAGE.spec"
find "$RPM_TOP/RPMS" -type f -name '*.rpm' -exec cp {} "$OUTPUT_DIR/" \;
shopt -s nullglob
rpms=("$OUTPUT_DIR"/*.rpm)
[[ ${#rpms[@]} -eq 1 ]] || { echo "RPM build did not produce exactly one package" >&2; exit 1; }
echo "Created:"
ls -lh "$OUTPUT_DIR"
