IF COL_LENGTH(N'dbo.UserInfo',N'UserPoint2') IS NULL
    ALTER TABLE dbo.[UserInfo] ADD [UserPoint2] int NOT NULL CONSTRAINT DF_X64_UserPoint2 DEFAULT(0);
