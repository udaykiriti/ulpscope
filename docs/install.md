# Installing

`cmake --install build` puts `ulpscope` and `ulpscope-check` in `bin/`, and the
demo library in `lib/ulpscope/`, where the installed GUI finds it.

```sh
sudo cmake --install build --prefix /usr/local
```

Packages build from the [v0.2.0](https://github.com/udaykiriti/ulpscope/releases/tag/v0.2.0)
tag and run the test suite while building.

**Arch Linux**

```sh
mkdir ulpscope-pkg && cd ulpscope-pkg
curl -LO https://raw.githubusercontent.com/udaykiriti/ulpscope/v0.2.0/packaging/arch/PKGBUILD
makepkg -si
```

**openSUSE**

```sh
sudo zypper install rpm-build
mkdir -p ~/rpmbuild/SOURCES
curl -L -o ~/rpmbuild/SOURCES/ulpscope-0.2.0.tar.gz \
  https://github.com/udaykiriti/ulpscope/archive/refs/tags/v0.2.0.tar.gz
curl -LO https://raw.githubusercontent.com/udaykiriti/ulpscope/v0.2.0/packaging/opensuse/ulpscope.spec
rpmbuild -ba ulpscope.spec
sudo zypper install ~/rpmbuild/RPMS/x86_64/ulpscope-0.2.0-0.x86_64.rpm
```

The spec also works as is on the Open Build Service.

[Back to the README](../README.md)
