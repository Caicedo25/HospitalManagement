-- ============================================================
-- 实验3 医院诊疗信息管理系统 数据库脚本
-- 数据库：MySQL 5.6   字符集：utf8
-- 说明：在 Navicat / MySQL 命令行中执行本脚本即可完成建库建表
-- ============================================================
CREATE DATABASE IF NOT EXISTS hospital_db DEFAULT CHARACTER SET utf8 COLLATE utf8_general_ci;
USE hospital_db;

DROP TABLE IF EXISTS history;
DROP TABLE IF EXISTS doctor;
DROP TABLE IF EXISTS patient;
DROP TABLE IF EXISTS department;
DROP TABLE IF EXISTS users;

-- 用户表：保存登录账号（密码使用 SHA-256 摘要存储）
CREATE TABLE users (
    id          INT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '用户ID',
    fullname    VARCHAR(50)  NOT NULL COMMENT '姓名',
    username    VARCHAR(50)  NOT NULL COMMENT '登录名',
    password    CHAR(64)     NOT NULL COMMENT 'SHA-256密码摘要',
    PRIMARY KEY (id),
    UNIQUE KEY uk_users_username (username)
) ENGINE = InnoDB DEFAULT CHARSET = utf8 COMMENT = '系统用户表';

-- 科室表
CREATE TABLE department (
    id          INT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '科室ID',
    name        VARCHAR(50)  NOT NULL COMMENT '科室名称',
    PRIMARY KEY (id),
    UNIQUE KEY uk_department_name (name)
) ENGINE = InnoDB DEFAULT CHARSET = utf8 COMMENT = '科室表';

-- 医生表
CREATE TABLE doctor (
    id            INT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '医生ID',
    employee_no   VARCHAR(20)  NOT NULL COMMENT '工号',
    name          VARCHAR(50)  NOT NULL COMMENT '姓名',
    department_id INT UNSIGNED NOT NULL COMMENT '所属科室',
    PRIMARY KEY (id),
    UNIQUE KEY uk_doctor_employee_no (employee_no),
    KEY idx_doctor_department (department_id),
    CONSTRAINT fk_doctor_department FOREIGN KEY (department_id)
        REFERENCES department (id) ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE = InnoDB DEFAULT CHARSET = utf8 COMMENT = '医生表';

-- 患者表
CREATE TABLE patient (
    id                INT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '患者ID',
    id_card           VARCHAR(18)  NOT NULL COMMENT '身份证号',
    name              VARCHAR(50)  NOT NULL COMMENT '姓名',
    sex               TINYINT      NOT NULL DEFAULT 1 COMMENT '性别：0女 1男',
    dob               DATE         NOT NULL COMMENT '出生日期',
    height            DECIMAL(5,1) NOT NULL DEFAULT 0.0 COMMENT '身高(cm)',
    weight            DECIMAL(5,1) NOT NULL DEFAULT 0.0 COMMENT '体重(kg)',
    mobile_phone      VARCHAR(11)  NOT NULL COMMENT '手机号',
    age               TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '年龄',
    created_timestamp TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '建档时间',
    PRIMARY KEY (id),
    UNIQUE KEY uk_patient_id_card (id_card),
    KEY idx_patient_name (name),
    KEY idx_patient_mobile (mobile_phone)
) ENGINE = InnoDB DEFAULT CHARSET = utf8 COMMENT = '患者信息表';

-- 操作记录表
CREATE TABLE history (
    id          INT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '记录ID',
    user_id     INT UNSIGNED NULL COMMENT '操作用户',
    event       VARCHAR(255) NOT NULL COMMENT '操作内容',
    timestamp   DATETIME     NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '操作时间',
    PRIMARY KEY (id),
    KEY idx_history_user (user_id),
    CONSTRAINT fk_history_user FOREIGN KEY (user_id)
        REFERENCES users (id) ON DELETE SET NULL ON UPDATE CASCADE
) ENGINE = InnoDB DEFAULT CHARSET = utf8 COMMENT = '操作记录表';

-- 初始用户：admin / 123456（SHA-256 摘要）
INSERT INTO users (id, fullname, username, password) VALUES
(1, '系统管理员', 'admin', '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92');

-- 科室数据
INSERT INTO department (id, name) VALUES
(1, '内科'),
(2, '外科'),
(3, '儿科'),
(4, '妇产科'),
(5, '骨科');

-- 医生数据
INSERT INTO doctor (id, employee_no, name, department_id) VALUES
(1, 'D001', '王建国', 1),
(2, 'D002', '李晓梅', 3),
(3, 'D003', '张海涛', 2),
(4, 'D004', '陈静', 4);

-- 患者数据
INSERT INTO patient (id, id_card, name, sex, dob, height, weight, mobile_phone, age) VALUES
(1, '110101199001011234', '张伟', 1, '1990-01-01', 175.5, 68.0, '13800138001', 36),
(2, '110101199205124567', '李娜', 0, '1992-05-12', 162.0, 52.5, '13900139002', 34),
(3, '110101198811236789', '王强', 1, '1988-11-23', 180.0, 80.0, '13700137003', 38),
(4, '110101199507158765', '刘敏', 0, '1995-07-15', 165.0, 55.0, '13600136004', 31),
(5, '110101200001019876', '陈杰', 1, '2000-01-01', 172.0, 65.0, '13500135005', 26),
(6, '110101197903045432', '赵丽', 0, '1979-03-04', 158.0, 50.0, '13400134006', 47),
(7, '110101201006071234', '孙浩', 1, '2010-06-07', 150.0, 42.0, '13300133007', 16),
(8, '110101199812312345', '周芳', 0, '1998-12-31', 168.0, 58.0, '13200132008', 27);

-- 初始操作记录
INSERT INTO history (user_id, event) VALUES
(1, '系统初始化，导入基础数据');
