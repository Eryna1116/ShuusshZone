CREATE DATABASE shuusshzone;
CREATE TABLE shuusshzone.readings (ts DATETIME, db FLOAT);
CREATE USER 'qz'@'localhost' IDENTIFIED BY 'qz12345';
GRANT SELECT, INSERT ON shuusshzone.* TO 'qz'@'localhost';
