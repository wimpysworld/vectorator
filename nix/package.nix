{
  lib,
  stdenv,
  meson,
  ninja,
  pkg-config,
  gettext,
  wayfire,
  glm,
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
    glm
    cairo
    librsvg
    libdrm
    libglvnd
    libxkbcommon
  ];

  mesonFlags = [
    "-Dplugindir=lib/wayfire"
    "-Dmetadatadir=share/wayfire/metadata"
    "-Dicondir=share/wayfire/icons"
  ];

  meta = {
    description = "Configurable vector window decorator plugin for Wayfire";
    homepage = "https://vectorator.wimpys.world";
    license = lib.licenses.mit;
    platforms = lib.platforms.linux;
  };
}
