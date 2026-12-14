#!/bin/sh

set -e

FWUP_CONFIG=$NERVES_DEFCONFIG_DIR/fwup.conf

# MABY: Im Docker-Build auf macOS gibt es kein Elixir/Mix. Deshalb liegt eine vorab
# erzeugte fwup.conf im Repo (mix generate_fwup_conf). Nur neu erzeugen, wenn mix da ist.
if command -v mix > /dev/null 2>&1; then
    (cd "$NERVES_DEFCONFIG_DIR" && ELIXIR_ERL_OPTIONS="+fnu" mix generate_fwup_conf)
elif [ ! -f "$FWUP_CONFIG" ]; then
    echo "ERROR: $FWUP_CONFIG fehlt und mix ist nicht verfügbar."
    echo "Auf dem Mac im Systemordner ausführen: mix generate_fwup_conf"
    exit 1
else
    echo "mix nicht verfügbar – verwende vorhandene $FWUP_CONFIG"
fi

# Run the common post-image processing for nerves
$BR2_EXTERNAL_NERVES_PATH/board/nerves-common/post-createfs.sh $TARGET_DIR $FWUP_CONFIG
