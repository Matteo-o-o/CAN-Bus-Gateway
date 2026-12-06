#!/usr/bin/env bash
set -euo pipefail

IFACE="vcan0"

if ! ip link show "$IFACE" > /dev/null 2>&1; then
    if ! sudo ip link add "$IFACE" type vcan; then
        echo "Erreur : impossible de créer $IFACE." >&2
        echo "Vérifie sur l'hote : sudo modprobe vcan" >&2
        exit 1
    fi
fi

sudo ip link set "$IFACE" up
ip link show "$IFACE"