# Linux packages and GitHub releases

## First release version

The initial version is **v0.0.1**, intended as an experimental GitHub pre-release only after the project owner explicitly authorizes publication. Use semantic version tags:

- `v0.0.1` — first package release.
- `v0.0.2` — compatible patch release.
- `v0.1.0` — compatible feature/minor release.
- `v1.0.0` — only after the project owner approves a stable compatibility contract.

The repository default branch is `main`; references to "master" in older instructions mean `main`.

## Release workflow

Workflow: [`.github/workflows/release-packages.yml`](../.github/workflows/release-packages.yml)

It supports two entry points:

1. Push a version tag matching `vMAJOR.MINOR.PATCH`.
2. Run **Release Linux packages** manually from the `main` branch and enter the version (defaults to `v0.0.1`). The workflow creates the annotated tag and continues the same run.

The workflow refuses a manual run from a non-main branch and refuses a tag whose commit is not contained in `main`. It builds from the tag, not from an uncommitted workspace. The publish job is gated on both architecture builds and the native Fedora 45 package lifecycle test.

## Package matrix

| Architecture | Debian / Ubuntu | RPM |
|---|---|---|
| x86_64 | `amd64` .deb — Ubuntu 24.04 | Not shipped; Fedora 45 lifecycle test passed, binary release blocked pending licensing/runtime review |
| ARM 64-bit | `arm64` .deb — Ubuntu 24.04 ARM runner | Not shipped; aarch64 RPM remains unqualified |

The Ubuntu architecture jobs build both DEB and RPM packages so the RPM metadata and package-manager mechanics can be exercised. Only the DEB packages are uploaded for release. The Ubuntu-generated RPMs are not published: their FFmpeg 6/OpenCV 4.6 SONAME requirements do not match Fedora 45, and the Ubuntu RPM install test uses `--nodeps` only for package-manager mechanics, not dependency qualification.

A separate Fedora 45 x86_64 job builds an RPM against Fedora's native runtime libraries and uses DNF with dependency checks enabled. It tests install, upgrade, downgrade, configuration preservation, systemd unit parsing and erase. The exact Fedora release, repository package versions/licences and RPM runtime requirements are attached as `FEDORA45-BUILD-INFO.txt` to a release run. The temporary Fedora RPM itself is not published.

**Distribution blocker:** Fedora 45's `ffmpeg-free-devel` build is GPL-3.0-or-later. The test RPM must not be distributed until the combined-binary licensing and runtime codec feature set have been reviewed. The Fedora build requires FFmpeg 9 SONAMEs (`libavcodec.so.63`, `libavformat.so.63`, `libavutil.so.61`, `libswscale.so.10`), OpenCV 4.13 SONAMEs and glibc 2.38. This is not the same ABI as the Ubuntu-built package. aarch64 RPM and RHEL/other RPM distributions remain unqualified.

The DEB packages target Ubuntu 24.04-era libraries and currently require a glibc 2.38 baseline plus the FFmpeg 6/OpenCV 4.6 runtime set. Other Debian/Ubuntu versions and libc baselines are not yet qualified.

## Installation and service

Packages install:

- `/usr/bin/fpv-streamer`
- `/usr/lib/systemd/system/fpv-streamer.service`
- `/etc/wbstreamingserver.conf` (preserved as a conffile on upgrades)
- license and README documentation

The package creates a dedicated `wbstreamer` system user and adds it to the `video` group when present. The systemd service is installed but **not automatically enabled or started**. Review the configuration and device permissions first.

Example Debian/Ubuntu commands:

```sh
sudo apt install ./wbstreamingserver_0.0.1_amd64.deb
sudoedit /etc/wbstreamingserver.conf
sudo systemctl enable --now fpv-streamer.service
systemctl status fpv-streamer.service
```

No RPM install command is published because no RPM binary is currently cleared for distribution. Do not install the temporary Fedora test RPM on a production host.

## Release qualification status

The packaging lifecycle and Fedora 45 dependency/install checks pass in hosted CI, but the RPM distribution gate remains open pending licensing/runtime codec review. aarch64 RPM and RHEL remain unqualified. The DEB packages have x86_64 and aarch64 CI install/upgrade/rollback coverage; physical camera capture, WFB-NG/RF reliability, hardware encoders, A733 NPU acceleration and web-management exposure remain separate qualification gates.

No release tag or GitHub Release has been created in this development cycle. Keep v0.0.1 experimental until the project owner authorizes publication and all critical production-readiness blockers are resolved.

## Maintainer checklist

- [ ] PR merged into `main`; mainline CI green.
- [ ] Release workflow validates the exact mainline tag.
- [ ] x86_64 and aarch64 DEB build and CTest jobs pass.
- [ ] Native Fedora 45 x86_64 RPM dependency/install/upgrade/downgrade tests pass.
- [ ] Fedora FFmpeg combined-binary licensing and runtime codec feature set cleared before any RPM distribution.
- [ ] aarch64 RPM remains explicitly unpublished until native qualification.
- [ ] RHEL and other Fedora/RPM releases remain explicitly unsupported until separately qualified.
- [ ] Package file lists, service unit and configuration paths inspected.
- [ ] Install, upgrade, configuration preservation, uninstall and rollback tested in disposable environments.
- [ ] SHA256 checksums generated and verified.
- [ ] Release notes state supported and unsupported capabilities.
- [ ] Owner explicitly approves publishing the first public release.
