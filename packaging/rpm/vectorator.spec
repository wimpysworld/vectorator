%global debug_package %{nil}
%undefine _strict_symbol_defs_build
%undefine _ld_as_needed

%{!?pkg_version: %global pkg_version 0.10.0}

Name:           vectorator
Version:        %{pkg_version}
Release:        1
Summary:        Configurable vector window decorator plugin for Wayfire

License:        MIT
URL:            https://vectorator.wimpys.world
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  meson >= 0.59.0
BuildRequires:  ninja-build
BuildRequires:  gcc-c++
BuildRequires:  pkgconf-pkg-config
BuildRequires:  gettext
BuildRequires:  wayfire-devel >= 0.10.0
BuildRequires:  wayfire-devel < 0.11.0
BuildRequires:  cairo-devel
BuildRequires:  librsvg2-devel
BuildRequires:  glm-devel
BuildRequires:  libdrm-devel
BuildRequires:  mesa-libGL-devel
BuildRequires:  libxkbcommon-devel

Requires:       wayfire >= 0.10.0
Requires:       wayfire < 0.11.0

%description
Vectorator is a configurable vector window decoration plugin for the Wayfire
Wayland compositor. It renders crisp SVG titlebar buttons, configurable
borders, shadows, and titlebar layouts.

%prep
%autosetup -n %{name}-%{version}

%build
%meson -Db_lundef=false
%meson_build

%install
%meson_install

%files
%license LICENSE
%{_libdir}/wayfire/libvectorator.so
%{_datadir}/wayfire/metadata/vectorator.xml
%{_datadir}/wcm/icons/plugin-vectorator.svg
%dir %{_datadir}/vectorator
%dir %{_datadir}/vectorator/buttons
%{_datadir}/vectorator/buttons/*.svg
%{_datadir}/locale/*/LC_MESSAGES/wf-plugin-vectorator.mo

%changelog
* Fri Nov 27 2026 Martin Wimpress <code@wimpy.world> - 0.10.0-1
- Initial Fedora RPM package for Vectorator
