{
  lib,
  stdenv,
  meson,
  ninja,
  pkg-config,
  gettext,
  wayfire,
  cairo,
  librsvg,
  libdrm,
  libglvnd,
  libxkbcommon,
  version ? "0.0.0-dev",
  src ? lib.cleanSource ./..,
}:

stdenv.mkDerivation {
  pname = "vectorator";
  inherit version src;

  nativeBuildInputs = [
    meson
    ninja
    pkg-config
    gettext
  ];

  buildInputs = [
    wayfire
    cairo
    librsvg
    libdrm
    libglvnd
    libxkbcommon
  ];

  mesonFlags = [
    "-Dplugindir=lib/wayfire"
    "-Dmetadatadir=share/wayfire/metadata"
    "-Dicondir=share/wcm/icons"
  ];

  meta = {
    description = "Configurable vector window decorator plugin for Wayfire";
    homepage = "https://vectorator.wimpys.world";
    license = lib.licenses.mit;
    platforms = lib.platforms.linux;
  };
}
