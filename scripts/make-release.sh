#!/usr/bin/env bash
# Generate a release ZIP from this checkout without a pre-existing tarball.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
version=$(sed -nE 's/^project\(pawbyte VERSION ([0-9]+\.[0-9]+\.[0-9]+).*$/\1/p' "$root/CMakeLists.txt")
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "Cannot determine Pawbyte version." >&2; exit 1; }
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
src="$stage/pawbyte-$version"
release="$stage/Pawbyte-Arch-$version"
mkdir -p "$src" "$release" "$root/dist"
for name in CMakeLists.txt LICENSE README.md CHANGELOG.md pawbyte.desktop pawbyte.in pawbyte.svg src gnome kwin tests docs; do
    cp -a -- "$root/$name" "$src/"
done
find "$src" -type d -exec chmod 755 {} +
find "$src" -type f -exec chmod 644 {} +
# Binary schemas are built from the checked-in XML on every release.
glib-compile-schemas --strict "$src/gnome/schemas"
archive="pawbyte-$version.tar.gz"
tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner -C "$stage" -cf - "pawbyte-$version" | gzip -n > "$release/$archive"
hash=$(sha256sum "$release/$archive" | cut -d' ' -f1)
sed -e "s/@VERSION@/$version/g" -e "s/@SHA256@/$hash/g" "$root/packaging/arch/PKGBUILD.in" > "$release/PKGBUILD"
sed -e "s/@VERSION@/$version/g" "$root/packaging/arch/install.sh.in" > "$release/install.sh"
chmod 755 "$release/install.sh"
cp "$root/docs/INSTALL.md" "$release/README.md"
bash -n "$release/PKGBUILD" "$release/install.sh"
(cd "$release" && printf '%s  %s\n' "$hash" "$archive" | sha256sum -c -)
zipname="Pawbyte-Arch-$version.zip"
# Create fresh archive rather than modifying an existing ZIP in place.
(cd "$stage" && zip -qr "$zipname" "Pawbyte-Arch-$version")
unzip -t "$stage/$zipname"
install -m644 "$stage/$zipname" "$root/dist/$zipname"
(cd "$root/dist" && sha256sum "$zipname" > "$zipname.sha256")
echo "Created dist/$zipname and its SHA-256 checksum."
