SELECT ts AS time, db FROM readings WHERE $__timeFilter(ts) ORDER BY ts
