-- Panel 1: Noise history (time series)
SELECT ts AS time, db
FROM readings
WHERE $__timeFilter(ts)
ORDER BY ts;

-- Panel 2: Current dB (stat)
SELECT db AS value
FROM readings
ORDER BY ts DESC
LIMIT 1;

-- Panel 3: Motion state (stat)
SELECT pir AS value
FROM readings
ORDER BY ts DESC
LIMIT 1;

-- Panel 4: LED state (stat)
SELECT led AS value
FROM readings
ORDER BY ts DESC
LIMIT 1;

-- Panel 5: Alert history (table)
SELECT ts, state, db
FROM alerts
ORDER BY ts DESC
LIMIT 20;
