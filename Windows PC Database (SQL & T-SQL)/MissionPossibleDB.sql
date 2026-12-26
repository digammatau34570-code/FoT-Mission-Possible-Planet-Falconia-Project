IF DB_ID('MissionPossibleDB') IS NULL
    CREATE DATABASE MissionPossibleDB;
GO

USE MissionPossibleDB;
GO

DROP VIEW IF EXISTS vm_SensorDataTablePublic;
DROP TABLE IF EXISTS SensorDataTable;
GO

CREATE TABLE SensorDataTable (
    UltrasonicSensorData INT,
    RaindropSensorData INT,
    HumitorSensorData INT,
    TemperatureSensorData INT,
    VibrationSwitchData INT,
    BarometerSensorData INT
);
GO

CREATE VIEW vm_SensorDataTablePublic AS
SELECT 
    UltrasonicSensorData,
    RaindropSensorData,
    HumitorSensorData,
    TemperatureSensorData,
    VibrationSwitchData,
    BarometerSensorData
FROM SensorDataTable;
GO

USE MissionPossibleDB;
