Name:           ulpscope
Version:        0.2.0
Release:        0
Summary:        Exhaustive ULP verification of low-precision and vector math functions
License:        MIT
URL:            https://github.com/udaykiriti/ulpscope
Source0:        %{url}/archive/refs/tags/v%{version}.tar.gz#/%{name}-%{version}.tar.gz
ExclusiveArch:  x86_64
BuildRequires:  cmake >= 3.20
BuildRequires:  gcc-c++
BuildRequires:  ninja
BuildRequires:  pkgconfig
BuildRequires:  cmake(Qt6Core)
BuildRequires:  cmake(Qt6Gui)
BuildRequires:  cmake(Qt6Widgets)
BuildRequires:  pkgconfig(mpfr)

%description
ulpscope checks every input of a bf16, f16 or fp8 math function, and a seeded
sample of f32 and f64 ones, against a correctly rounded MPFR reference. It
loads the library under test with dlopen, including glibc libmvec style vector
functions, and ships a GUI (ulpscope) and a CI checker (ulpscope-check).

%prep
%autosetup -n ulpscope-%{version}

%build
%cmake -G Ninja
%cmake_build

%check
%ctest

%install
%cmake_install

%files
%license LICENSE
%doc README.md
%{_bindir}/ulpscope
%{_bindir}/ulpscope-check
%{_libdir}/ulpscope/
%{_datadir}/applications/ulpscope.desktop
%{_datadir}/icons/hicolor/scalable/apps/ulpscope.svg

%changelog
