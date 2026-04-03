#!/bin/bash

# Aborta o script em caso de erro
set -e

echo "[1/2] Detectando gerenciador de pacotes da maquina alvo..."

if command -v pacman &> /dev/null; then
    echo "[2/2] Arch Linux detectado. Executando pacman..."
    sudo pacman -Syu --needed base-devel raylib

elif command -v apt &> /dev/null; then
    echo "[2/2] Debian/Ubuntu detectado. Executando apt..."
    sudo apt update
    sudo apt install -y build-essential libraylib-dev libgl1-mesa-dev libxi-dev libxcursor-dev libxrandr-dev libxinerama-dev libwayland-dev libxkbcommon-dev

elif command -v dnf &> /dev/null; then
    echo "[2/2] Fedora detectado. Executando dnf..."
    sudo dnf install -y gcc-c++ make raylib-devel libX11-devel libXrandr-devel libXi-devel libXcursor-devel libXinerama-devel wayland-devel libxkbcommon-devel

else
    echo "Erro: Gerenciador de pacotes não suportado. Instale 'g++' e 'raylib' manualmente."
    exit 1
fi

echo "Dependencias instaladas com sucesso. Pronto para compilacao."
