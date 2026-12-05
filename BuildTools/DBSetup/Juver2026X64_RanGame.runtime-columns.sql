IF COL_LENGTH(N'dbo.ChaInfo',N'ChaResu') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaResu] bigint NOT NULL CONSTRAINT DF_X64_ChaResu DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaMMR') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaMMR] bigint NOT NULL CONSTRAINT DF_X64_ChaMMR DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPromisePoint') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPromisePoint] int NOT NULL CONSTRAINT DF_X64_ChaPromisePoint DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPlatinumUse') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPlatinumUse] int NOT NULL CONSTRAINT DF_X64_ChaPlatinumUse DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPlatinumExpiryTime') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPlatinumExpiryTime] datetime NOT NULL CONSTRAINT DF_X64_ChaPlatinumExpiryTime DEFAULT('19700101');
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPlatinumAttack') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPlatinumAttack] int NOT NULL CONSTRAINT DF_X64_ChaPlatinumAttack DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPlatinumDefense') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPlatinumDefense] int NOT NULL CONSTRAINT DF_X64_ChaPlatinumDefense DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPlatinumMelee') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPlatinumMelee] int NOT NULL CONSTRAINT DF_X64_ChaPlatinumMelee DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPlatinumShooting') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPlatinumShooting] int NOT NULL CONSTRAINT DF_X64_ChaPlatinumShooting DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPlatinumEnergy') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPlatinumEnergy] int NOT NULL CONSTRAINT DF_X64_ChaPlatinumEnergy DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPlatinumHitRate') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPlatinumHitRate] int NOT NULL CONSTRAINT DF_X64_ChaPlatinumHitRate DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaPlatinumAvoid') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaPlatinumAvoid] int NOT NULL CONSTRAINT DF_X64_ChaPlatinumAvoid DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaDailyLogin') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaDailyLogin] image NULL;
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaCodex') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaCodex] image NULL;
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaBattlePass') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaBattlePass] image NULL;
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaDailyLoginStreak') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaDailyLoginStreak] bigint NOT NULL CONSTRAINT DF_X64_ChaDailyLoginStreak DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaBattlePassLevel') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaBattlePassLevel] bigint NOT NULL CONSTRAINT DF_X64_ChaBattlePassLevel DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaBattlePassEXP') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaBattlePassEXP] bigint NOT NULL CONSTRAINT DF_X64_ChaBattlePassEXP DEFAULT(0);
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaBattlePassPremium') IS NULL
    ALTER TABLE dbo.[ChaInfo] ADD [ChaBattlePassPremium] int NOT NULL CONSTRAINT DF_X64_ChaBattlePassPremium DEFAULT(0);
