#!/usr/bin/env bash
# release-notes.sh <version> <dll> [file with the pull request description]
# Prints the release text.
#   With a pull request: its "## Release notes" section, or the whole description if there is no such section.
#   Without one (manual release): the CHANGELOG.md section of that version.
set -euo pipefail
version=$1 dll=$2 body=${3:-}

section() { # section <regex of the heading> <file>
  awk -v h="$1" '
    /^## / { if (on) exit; if ($0 ~ h) { on = 1; next } }
    on' "$2"
}
clean() { # drops CRs, HTML comments and blank lines at both ends
  tr -d '\r' | perl -0pe 's/<!--.*?-->//gs; s/\A\s+//; s/\s+\z//'
}

notes=
if [ -n "$body" ]; then
  tr -d '\r' <"$body" >"$body.lf"
  notes=$(section '^## +[Rr]elease [Nn]otes' "$body.lf" | clean)
  [ -n "$notes" ] || notes=$(clean <"$body.lf")
else
  notes=$(section "^## \\[${version//./\\.}\\]" CHANGELOG.md | clean)
fi
[ -n "$notes" ] || notes="No notes for this version."

sha=$(sha256sum "$dll" | cut -d' ' -f1)
cat <<EOF
$notes

---

**Install:** download \`xinput9_1_0.dll\` below and copy it next to \`DisneyInfinity2.exe\`, replacing the old one if there is one.
**Instalação:** baixe o \`xinput9_1_0.dll\` abaixo e copie para a pasta do \`DisneyInfinity2.exe\`, substituindo o antigo se houver.

SHA-256: \`$sha\`
EOF
