-- 机房环境监测系统
PRAGMA foreign_keys = ON;
PRAGMA journal_mode = DELETE;
PRAGMA synchronous = NORMAL;

BEGIN TRANSACTION;

-- 1) 用户表
CREATE TABLE IF NOT EXISTS user_info (
  user_id        INTEGER PRIMARY KEY AUTOINCREMENT,
  user_account   TEXT    NOT NULL,
  user_nickname  TEXT    NOT NULL,
  user_password  TEXT    NOT NULL,  -- 32位十六进制MD5
  create_time    TEXT    NOT NULL,
  last_login_at  TEXT,
  CONSTRAINT uk_user_account UNIQUE (user_account),
  CONSTRAINT ck_user_account_len CHECK (length(user_account) BETWEEN 6 AND 10),
  CONSTRAINT ck_user_account_charset CHECK (user_account GLOB '[0-9A-Za-z]*'),
  CONSTRAINT ck_user_password_md5_len CHECK (length(user_password) = 32),
  CONSTRAINT ck_user_password_md5_hex CHECK (user_password GLOB '[0-9A-Fa-f]*'),
  CONSTRAINT ck_create_time_fmt CHECK (create_time GLOB '????-??-?? ??:??:??'),
  CONSTRAINT ck_last_login_fmt CHECK (last_login_at IS NULL OR last_login_at GLOB '????-??-?? ??:??:??')
);

ALTER TABLE user_info
ADD COLUMN user_status INTEGER DEFAULT 0;


-- 2) 设备信息表
CREATE TABLE IF NOT EXISTS device_info (
  device_id     INTEGER PRIMARY KEY AUTOINCREMENT,
  device_name   TEXT    NOT NULL,
  device_type   INTEGER NOT NULL,
  access_time   TEXT    NOT NULL,
  device_status INTEGER NOT NULL DEFAULT 1,
  CONSTRAINT ck_device_type CHECK (device_type IN (1,2)),
  CONSTRAINT ck_device_status CHECK (device_status IN (0,1)),
  CONSTRAINT ck_access_time_fmt CHECK (access_time GLOB '????-??-?? ??:??:??')
);

INSERT OR IGNORE INTO device_info (device_id, device_name, device_type, access_time, device_status)
VALUES (1, '默认设备', 2, datetime('now','localtime'), 1);

-- 3) 环境数据记录表
CREATE TABLE IF NOT EXISTS env_data (
  data_id         INTEGER PRIMARY KEY AUTOINCREMENT,
  device_id       INTEGER NOT NULL DEFAULT 1,
  temperature     REAL    NOT NULL,
  humidity        REAL    NOT NULL,
  light_intensity INTEGER NOT NULL,
  collect_time    TEXT    NOT NULL,
  CONSTRAINT uq_device_time UNIQUE (device_id, collect_time),
  CONSTRAINT ck_collect_time_fmt CHECK (collect_time GLOB '????-??-?? ??:??:??'),
  CONSTRAINT fk_env_device
    FOREIGN KEY (device_id)
    REFERENCES device_info(device_id)
    ON UPDATE CASCADE
    ON DELETE SET DEFAULT
);

-- 4) 告警信息表
CREATE TABLE IF NOT EXISTS alarm_info (
  alarm_id     INTEGER PRIMARY KEY AUTOINCREMENT,
  data_id      INTEGER NOT NULL,
  alarm_type   INTEGER NOT NULL,
  alarm_level  INTEGER NOT NULL,
  alarm_time   TEXT    NOT NULL,
  alarm_desc   TEXT,
  CONSTRAINT ck_alarm_type CHECK (alarm_type IN (1,2,3)),
  CONSTRAINT ck_alarm_level CHECK (alarm_level IN (1,2,3)),
  CONSTRAINT ck_alarm_time_fmt CHECK (alarm_time GLOB '????-??-?? ??:??:??'),
  CONSTRAINT fk_alarm_data
    FOREIGN KEY (data_id)
    REFERENCES env_data(data_id)
    ON UPDATE CASCADE
    ON DELETE CASCADE
);

-- 5) 视频信息表
CREATE TABLE IF NOT EXISTS video_info (
  video_id           INTEGER PRIMARY KEY AUTOINCREMENT,
  device_id          INTEGER NOT NULL,
  video_name         TEXT    NOT NULL,
  video_path         TEXT    NOT NULL,
  duration_s         INTEGER NOT NULL,
  record_start_time  TEXT    NOT NULL,
  record_end_time    TEXT    NOT NULL,
  CONSTRAINT ck_duration_pos CHECK (duration_s >= 0),
  CONSTRAINT ck_time_start_fmt CHECK (record_start_time GLOB '????-??-?? ??:??:??'),
  CONSTRAINT ck_time_end_fmt   CHECK (record_end_time   GLOB '????-??-?? ??:??:??'),
  CONSTRAINT fk_video_device
    FOREIGN KEY (device_id)
    REFERENCES device_info(device_id)
    ON UPDATE CASCADE
    ON DELETE SET DEFAULT
);


-- ====== 清空旧样例数据（如存在） ======
DELETE FROM alarm_info;
DELETE FROM env_data;

-- ====== 插入 2025-09-07 ~ 2025-09-13(12:20) 的假数据（15条），保证每日有最低/最高温 ======
-- 阈值约定（与程序一致）：temp_warn=30 / temp_urgent=35；humi_warn=65 / humi_urgent=70；lux_warn=200 / lux_urgent=100
-- 触发逻辑（程序/触发器约定）：温度/湿度 ≥warn 告警、≥urgent 严重；光照 [urgent, warn) 严重、≥warn 一般。
INSERT INTO env_data (data_id, device_id, temperature, humidity, light_intensity, collect_time) VALUES
  -- 09-07 最低/最高
  (1 , 1, 25.0, 52.0,  80, '2025-09-07 06:00:00'),
  (2 , 1, 33.0, 68.0, 620, '2025-09-07 15:00:00'),  -- T/H/L 告警

  -- 09-08 最低 + 中午 + 最高（中午额外一条，便于触发不同告警）
  (3 , 1, 27.0, 60.0,  90, '2025-09-08 06:00:00'),
  (4 , 1, 31.0, 66.0, 150, '2025-09-08 12:00:00'),  -- T/H 一般 + L 严重
  (5 , 1, 36.2, 72.0, 700, '2025-09-08 15:00:00'),  -- T/H 严重 + L 一般

  -- 09-09 最低/最高
  (6 , 1, 25.3, 52.0,  90, '2025-09-09 06:00:00'),
  (7 , 1, 34.7, 63.0, 610, '2025-09-09 15:00:00'),  -- T 一般 + L 一般

  -- 09-10 最低/最高
  (8 , 1, 26.1, 53.0,  95, '2025-09-10 06:00:00'),
  (9 , 1, 33.5, 67.0, 630, '2025-09-10 15:00:00'),  -- T/H 一般 + L 一般

  -- 09-11 最低/最高
  (10, 1, 24.9, 51.0,  85, '2025-09-11 06:00:00'),
  (11, 1, 35.8, 66.0, 640, '2025-09-11 15:00:00'),  -- T 严重 + L 一般

  -- 09-12 最低/最高
  (12, 1, 25.7, 56.0, 100, '2025-09-12 06:00:00'),  -- L 严重（=urgent）
  (13, 1, 34.2, 64.0, 620, '2025-09-12 15:00:00'),  -- T 一般 + L 一般

  -- 09-13 低温 & 12:20 特殊点
  (14, 1, 24.8, 50.0,  60, '2025-09-13 06:00:00'),
  (15, 1, 33.0, 80.0, 180, '2025-09-13 12:20:00');  -- T 一般 + H 严重 + L 严重

-- ====== 将上述触发阈值的记录写入 alarm_info ======
-- 说明：
--   alarm_type: 1=温度, 2=湿度, 3=光照
--   alarm_level: 1=一般, 2=严重
--   alarm_time 使用对应 env_data.collect_time，便于你前端按时间展示
INSERT INTO alarm_info (data_id, alarm_type, alarm_level, alarm_time, alarm_desc) VALUES
  -- 09-07 15:00:00 ： 温度/湿度/光照 一般
  (2 , 1, 1, '2025-09-07 15:00:00', NULL),
  (2 , 2, 1, '2025-09-07 15:00:00', NULL),
  (2 , 3, 1, '2025-09-07 15:00:00', NULL),

  -- 09-08 12:00:00 ： 温度/湿度 一般，光照 严重
  (4 , 1, 1, '2025-09-08 12:00:00', NULL),
  (4 , 2, 1, '2025-09-08 12:00:00', NULL),
  (4 , 3, 2, '2025-09-08 12:00:00', NULL),

  -- 09-08 15:00:00 ： 温度/湿度 严重，光照 一般
  (5 , 1, 2, '2025-09-08 15:00:00', NULL),
  (5 , 2, 2, '2025-09-08 15:00:00', NULL),
  (5 , 3, 1, '2025-09-08 15:00:00', NULL),

  -- 09-09 15:00:00 ： 温度 一般，光照 一般
  (7 , 1, 1, '2025-09-09 15:00:00', NULL),
  (7 , 3, 1, '2025-09-09 15:00:00', NULL),

  -- 09-10 15:00:00 ： 温度/湿度 一般，光照 一般
  (9 , 1, 1, '2025-09-10 15:00:00', NULL),
  (9 , 2, 1, '2025-09-10 15:00:00', NULL),
  (9 , 3, 1, '2025-09-10 15:00:00', NULL),

  -- 09-11 15:00:00 ： 温度 严重，光照 一般
  (11, 1, 2, '2025-09-11 15:00:00', NULL),
  (11, 3, 1, '2025-09-11 15:00:00', NULL),

  -- 09-12 06:00:00 ： 光照 严重
  (12, 3, 2, '2025-09-12 06:00:00', NULL),

  -- 09-12 15:00:00 ： 温度 一般，光照 一般
  (13, 1, 1, '2025-09-12 15:00:00', NULL),
  (13, 3, 1, '2025-09-12 15:00:00', NULL),

  -- 09-13 12:20:00 ： 温度 一般，湿度 严重，光照 严重
  (15, 1, 1, '2025-09-13 12:20:00', NULL),
  (15, 2, 2, '2025-09-13 12:20:00', NULL),
  (15, 3, 2, '2025-09-13 12:20:00', NULL);


COMMIT;
