#!/usr/bin/env bash
# Insert a fake dB reading straight into MariaDB to test Grafana without the Uno.
while true; do
  db=$((RANDOM % 30 + 25))
  sudo mariadb shuusshzone -e "INSERT INTO readings VALUES (UTC_TIMESTAMP(), $db);"
  echo "inserted $db"
  sleep 1
done
