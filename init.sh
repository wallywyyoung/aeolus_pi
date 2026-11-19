#!/bin/bash

set -e

echo "Setting up environment..."

WIFI_CONF="buildroot-ext/overlay/etc/wpa_supplicant.conf"
if [ -f "$WIFI_CONF" ]; then
    echo "WiFi config already exists at $WIFI_CONF, skipping..."
else
    if [ -z "${WIFI_SSID:-}" ] || [ -z "${WIFI_PASS:-}" ]; then
        if [ ! -t 0 ]; then
            echo "No $WIFI_CONF and no terminal: set WIFI_SSID and WIFI_PASS, or run ./init.sh first.">&2
            exit 1
        fi
        read -p "Enter WiFi SSID: " WIFI_SSID
        read -sp "Enter WiFi Password (NOTE: This will be stored in wpa_supplicant.conf hashed.): " WIFI_PASS
        echo ""
    fi
    echo "Generating hashed wpa_supplicant config using Python..."
    mkdir -p "$(dirname "$WIFI_CONF")"
    HASHED_PSK=$(WIFI_SSID="$WIFI_SSID" WIFI_PASS="$WIFI_PASS" python3 -c "import hashlib, os; print(hashlib.pbkdf2_hmac('sha1', os.environ['WIFI_PASS'].encode(), os.environ['WIFI_SSID'].encode(), 4096, 32).hex())")
    cat <<EOF > "$WIFI_CONF"
ctrl_interface=/var/run/wpa_supplicant
ctrl_interface_group=0
update_config=0
country=US
ap_scan=1

network={
    ssid="$WIFI_SSID"
    psk=$HASHED_PSK
}
EOF
    chmod 600 "$WIFI_CONF"
    echo "WiFi config generated at $WIFI_CONF"
fi

SSH_DIR="buildroot-ext/overlay/etc/ssh"
if [ -f "$SSH_DIR/ssh_host_ed25519_key" ]; then
    echo "SSH host keys already exist in $SSH_DIR, skipping..."
else
    echo "Generating image SSH host keys..."
    for TYPE in rsa ecdsa ed25519; do
        ssh-keygen -q -t "$TYPE" -N "" -C "raspipe" -f "$SSH_DIR/ssh_host_${TYPE}_key"
    done
fi

AUTHORIZED_KEYS="buildroot-ext/overlay/root/.ssh/authorized_keys"
if [ -f "$AUTHORIZED_KEYS" ]; then
    echo "Authorized keys already exist at $AUTHORIZED_KEYS, skipping..."
else
    PUBLIC_KEY="${SSH_PUBLIC_KEY:-$HOME/.ssh/raspipe.pub}"
    if [ ! -f "$PUBLIC_KEY" ]; then
        echo "No $PUBLIC_KEY- make to have a key at ~/.ssh/raspipe or set SSH_PUBLIC_KEY." >&2
        exit 1
    fi
    mkdir -p "$(dirname "$AUTHORIZED_KEYS")"
    cp "$PUBLIC_KEY" "$AUTHORIZED_KEYS"
    echo "Authorized $PUBLIC_KEY to log in as root"
fi

if command -v apt >/dev/null 2>&1; then
    echo "Installing required packages..."
    if command -v sudo >/dev/null 2>&1; then
        SUDO="sudo"
    else
        SUDO=""
    fi
    $SUDO apt update
    $SUDO apt install -y build-essential binutils sed make which bash \
        patch gzip bzip2 perl tar cpio unzip rsync file bc wget ncurses-dev git curl zip unzip tar
fi

echo "Initalizing submodules..."
git submodule update --init --recursive

# Change $(pwd)/vcpkg to $HOME/vcpkg
VCPKG_ROOT="${VCPKG_ROOT:-$HOME/vcpkg}"

if [ ! -d "$VCPKG_ROOT" ]; then
    echo "vcpkg not found. Cloning into $VCPKG_ROOT..."
    git clone --depth=1 https://github.com/microsoft/vcpkg.git "$VCPKG_ROOT"
    "$VCPKG_ROOT/bootstrap-vcpkg.sh" -disableMetrics
else
	echo "vcpkg found. Using $VCPKG_ROOT..."
fi

echo "Done!"
