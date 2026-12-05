IF COL_LENGTH(N'dbo.ShopItemMap',N'ItemOrder') IS NULL
    ALTER TABLE dbo.[ShopItemMap] ADD [ItemOrder] int NOT NULL CONSTRAINT DF_X64_ItemOrder DEFAULT(0);
IF COL_LENGTH(N'dbo.ShopItemMap',N'ItemVisible') IS NULL
    ALTER TABLE dbo.[ShopItemMap] ADD [ItemVisible] int NOT NULL CONSTRAINT DF_X64_ItemVisible DEFAULT(0);
