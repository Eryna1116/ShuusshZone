#!/usr/bin/env bash
# ShuusshZone Pi/VM setup: MariaDB + Python deps (no Mosquitto — using serial)
set -e

sudo apt update
sudo apt install -y mariadb-server python3-pymysql python3-serial wget

sudo systemctl enable --now mariadb

echo "Done. Next: sudo mariadb < pi/schema.sql"
