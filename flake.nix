{
  description = "Vectorator window decorator plugin for Wayfire";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/c4412d5c82d19c01fe28bec717056ec54bcc92a4";

  outputs =
    { self, nixpkgs, ... }:
    let
      version =
        if builtins.pathExists ./nix/version then
          nixpkgs.lib.strings.trim (builtins.readFile ./nix/version)
        else
          "0.0.0-${self.shortRev or "dirty"}";

      forAllSystems = nixpkgs.lib.genAttrs [
        "aarch64-linux"
        "x86_64-linux"
      ];
    in
    {
      overlays.default = final: _prev: {
        vectorator = final.callPackage ./nix/package.nix {
          inherit version;
          src = self;
        };
      };

      packages = forAllSystems (
        system:
        let
          pkgs = import nixpkgs { inherit system; };
          vectorator = pkgs.callPackage ./nix/package.nix {
            inherit version;
            src = self;
          };
        in
        {
          inherit vectorator;
          default = vectorator;
        }
      );

      devShells = forAllSystems (
        system:
        let
          pkgs = import nixpkgs { inherit system; };
          wayfirePkgConfig = pkgs.runCommand "wayfire-pkg-config" { } ''
            mkdir -p $out/lib/pkgconfig
            substitute ${pkgs.wayfire}/lib/pkgconfig/wayfire.pc $out/lib/pkgconfig/wayfire.pc \
              --replace-fail 'metadatadir=''${prefix}/share/wayfire/metadata' 'metadatadir=/usr/share/wayfire/metadata' \
              --replace-fail 'icondir=''${prefix}/share/wayfire/icons' 'icondir=/usr/share/wayfire/icons' \
              --replace-fail 'plugindir=''${libdir}/wayfire' 'plugindir=/usr/lib/wayfire'
          '';
          wayfireUncrustifyConfig = pkgs.runCommand "wayfire-uncrustify.ini" { } ''
            substitute ${pkgs.wayfire.src}/uncrustify.ini $out \
              --replace-fail sp_before_tr_emb_cmt sp_before_tr_cmt \
              --replace-fail sp_num_before_tr_emb_cmt sp_num_before_tr_cmt
          '';
        in
        {
          default = pkgs.mkShell {
            inputsFrom = [ pkgs.wayfire ];

            packages = with pkgs; [
              gettext
              just
              librsvg
              meson
              ninja
              pkg-config
              uncrustify
              wayfire
            ] ++ import ./nix/loader.nix { inherit pkgs; };

            WAYFIRE_UNCRUSTIFY_CONFIG = wayfireUncrustifyConfig;

            shellHook =
              import ./nix/hooks.nix { inherit pkgs; }
              + ''

                export PKG_CONFIG_PATH="${wayfirePkgConfig}/lib/pkgconfig:''${PKG_CONFIG_PATH:-}"
              '';
          };
        }
      );
    };
}
