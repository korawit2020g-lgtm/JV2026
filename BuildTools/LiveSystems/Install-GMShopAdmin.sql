-- SQLCMD: -v ShopDatabase="RanShop". Run after the current Install-LiveShop.sql.
-- SQL Server 2005+. No logins, credentials, balances or purchase rows are changed.
USE [$(ShopDatabase)];
GO
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
GO
-- The adapter is a single-table, direct-column view over the existing legacy
-- ShopItemMap. It must have been created and marked by the matching adapter migration.
IF (OBJECT_ID(N'dbo.GameItemShop',N'U') IS NULL AND
    (OBJECT_ID(N'dbo.GameItemShop',N'V') IS NULL OR NOT EXISTS
     (SELECT 1 FROM sys.extended_properties WHERE class=1 AND major_id=OBJECT_ID(N'dbo.GameItemShop')
      AND minor_id=0 AND name=N'JuverLegacyShopAdapter' AND CONVERT(nvarchar(128),value)=N'1')))
 OR OBJECT_ID(N'dbo.ShopItemMap',N'U') IS NULL
BEGIN RAISERROR('Install the genuine shop catalog or matching marked legacy adapter first.',16,1); RETURN; END;
IF COL_LENGTH(N'dbo.GameItemShop',N'IsSale') IS NULL
BEGIN
    IF OBJECT_ID(N'dbo.GameItemShop',N'U') IS NULL
    BEGIN RAISERROR('Legacy adapter must expose its existing visibility as IsSale.',16,1); RETURN; END;
    EXEC(N'ALTER TABLE dbo.GameItemShop ADD IsSale bit NOT NULL CONSTRAINT DF_GMShop_IsSale DEFAULT(1) WITH VALUES');
END;
IF COL_LENGTH(N'dbo.GameItemShop',N'GmShopVersion') IS NULL
BEGIN
    IF OBJECT_ID(N'dbo.GameItemShop',N'U') IS NULL
    BEGIN RAISERROR('Legacy adapter must expose the underlying genuine rowversion.',16,1); RETURN; END;
    EXEC(N'ALTER TABLE dbo.GameItemShop ADD GmShopVersion rowversion');
END;
IF EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.GameItemShop')
    AND name=N'GmShopVersion' AND system_type_id<>189)
BEGIN RAISERROR('GMShop requires GmShopVersion to be a genuine rowversion column.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.GameItemShop')
    AND name=N'IsSale' AND system_type_id NOT IN(104,56,48,52))
BEGIN RAISERROR('GMShop requires a numeric IsSale column. Review the existing schema.',16,1); RETURN; END;
GO
IF OBJECT_ID(N'dbo.GMShop_List',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.GMShop_List AS RETURN');
GO
ALTER PROCEDURE dbo.GMShop_List
AS
BEGIN
    SET NOCOUNT ON;
    SELECT g.idx CatalogID,g.ProductNum,g.ItemMain,g.ItemSub,g.ItemName,g.ItemStock,g.ItemMoney,
        g.ItemCategory,g.ShopType,CONVERT(int,ISNULL(g.IsSale,0)) IsSale,g.GmShopVersion
    FROM dbo.GameItemShop g ORDER BY g.IsSale DESC,g.idx;
END;
GO
IF OBJECT_ID(N'dbo.GMShop_Products',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.GMShop_Products AS RETURN');
GO
ALTER PROCEDURE dbo.GMShop_Products
AS
BEGIN
    SET NOCOUNT ON;
    -- Granting existing bank products must remain possible even without a catalog row.
    -- Native clients and order ledgers use signed 32-bit integer IDs, stocks
    -- and prices. Keep unsupported legacy rows unchanged, and never round money.
    SELECT CONVERT(int,CASE WHEN ProductNum BETWEEN 1 AND 2147483647 THEN ProductNum ELSE 0 END) ProductNum,
        ItemMain,ItemSub,LEFT(ISNULL(ItemName,''),64) ItemName,
        CONVERT(int,CASE WHEN ItemStock BETWEEN 0 AND 2147483647 THEN ItemStock ELSE 0 END) ItemStock,
        CONVERT(int,CASE WHEN ItemMoney BETWEEN 0 AND 2147483647 AND ItemMoney=FLOOR(ItemMoney) THEN ItemMoney ELSE 0 END) ItemMoney
    FROM dbo.ShopItemMap
    WHERE ProductNum BETWEEN 1 AND 2147483647
      AND ItemMain BETWEEN 0 AND 65534 AND ItemSub BETWEEN 0 AND 65534
      AND ItemStock BETWEEN 0 AND 2147483647
      AND ItemMoney BETWEEN 0 AND 2147483647 AND ItemMoney=FLOOR(ItemMoney)
    ORDER BY ProductNum;
END;
GO
IF OBJECT_ID(N'dbo.GMShop_Save',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.GMShop_Save AS RETURN');
GO
ALTER PROCEDURE dbo.GMShop_Save
    @CatalogID int,@ProductNum int,@MainID int,@SubID int,@Name varchar(100),
    @Stock int,@Price int,@Category int,@Currency int,@IsSale int,@ExpectedVersion varbinary(32)=NULL
AS
BEGIN
    SET NOCOUNT ON; SET XACT_ABORT ON;
    IF @CatalogID IS NULL OR @CatalogID<0 OR @ProductNum IS NULL OR @ProductNum<0
      OR @MainID IS NULL OR @MainID NOT BETWEEN 0 AND 65534 OR @SubID IS NULL OR @SubID NOT BETWEEN 0 AND 65534
      OR @Name IS NULL OR LEN(LTRIM(RTRIM(@Name)))=0 OR DATALENGTH(@Name)>64
      OR @Stock IS NULL OR @Stock<0 OR @Price IS NULL OR @Price<0
      OR @Category IS NULL OR @Category NOT BETWEEN 0 AND 5 OR @Currency IS NULL OR @Currency NOT IN(1,2)
      OR @IsSale IS NULL OR @IsSale NOT IN(0,1)
      OR (@CatalogID=0 AND (@ProductNum<>0 OR @ExpectedVersion IS NOT NULL))
      OR (@CatalogID>0 AND (@ProductNum<=0 OR @ExpectedVersion IS NULL OR DATALENGTH(@ExpectedVersion)<>8))
    BEGIN RAISERROR('GM_SHOP_INVALID: check item, category, wallet, price, stock and name.',16,1); RETURN; END;
    DECLARE @Result TABLE(CatalogID int,ProductNum int,ItemMain int,ItemSub int,ItemName varchar(64),
        ItemStock int,ItemMoney int,ItemCategory int,ShopType int,IsSale int,GmShopVersion binary(8));
    BEGIN TRY
        BEGIN TRANSACTION;
        DECLARE @Gate int;
        EXEC @Gate=sys.sp_getapplock @Resource=N'GMShop_Catalog_Edit',@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=5000;
        IF @Gate<0 RAISERROR('GM_SHOP_BUSY: retry after refreshing the list.',16,1);
        IF @IsSale=1 AND (SELECT COUNT(*) FROM dbo.GameItemShop WHERE IsSale=1 AND idx<>@CatalogID)>=1000
            RAISERROR('GM_SHOP_LIMIT: at most 1000 active catalog rows.',16,1);
        IF @CatalogID=0
        BEGIN
            DECLARE @LegacyAdapter bit; SET @LegacyAdapter=0;
            IF OBJECT_ID(N'dbo.GameItemShop',N'V') IS NOT NULL AND EXISTS
                (SELECT 1 FROM sys.extended_properties WHERE class=1 AND major_id=OBJECT_ID(N'dbo.GameItemShop')
                 AND minor_id=0 AND name=N'JuverLegacyShopAdapter' AND CONVERT(nvarchar(128),value)=N'1')
                SET @LegacyAdapter=1;
            IF @LegacyAdapter=1
            BEGIN
                -- The catalog and product mapping are the SAME legacy row.
                -- Hold a table lock for identity checks/allocation and insertion;
                -- this also serializes unrelated legacy writers using the table.
                DECLARE @LegacyID bigint,@LegacyMax bigint,@LegacyIdentity int;
                DECLARE @LegacyColumns nvarchar(1000),@LegacyValues nvarchar(1000),@LegacySql nvarchar(2500);
                SELECT @LegacyMax=MAX(CONVERT(bigint,ProductNum)) FROM dbo.ShopItemMap WITH(TABLOCKX,HOLDLOCK);
                IF EXISTS(SELECT 1 FROM dbo.ShopItemMap WHERE ProductNum IS NULL)
                  OR EXISTS(SELECT ProductNum FROM dbo.ShopItemMap GROUP BY ProductNum HAVING COUNT(*)>1)
                    RAISERROR('GM_SHOP_MAPPING: legacy product IDs must be non-null and unique.',16,1);
                IF NOT EXISTS
                    (SELECT 1 FROM sys.indexes i WHERE i.object_id=OBJECT_ID(N'dbo.ShopItemMap')
                     AND i.is_unique=1 AND i.is_disabled=0 AND i.is_hypothetical=0
                     AND (SELECT COUNT(*) FROM sys.index_columns k WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal>0)=1
                     AND EXISTS(SELECT 1 FROM sys.index_columns k INNER JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id
                         WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=1 AND c.name=N'ProductNum'))
                    RAISERROR('GM_SHOP_MAPPING: legacy ProductNum requires its own unique key.',16,1);
                SET @LegacyIdentity=COLUMNPROPERTY(OBJECT_ID(N'dbo.ShopItemMap'),N'ProductNum',N'IsIdentity');
                IF @LegacyIdentity IS NULL RAISERROR('GM_SHOP_MAPPING: missing legacy ProductNum.',16,1);
                SET @LegacyColumns=N'ItemMain,ItemSub,ItemName,ItemStock,ItemMoney,ItemOrder,Category,ItemVisible';
                SET @LegacyValues=N'@M,@S,@N,@Q,@P,@C,@W,@A';
                IF COL_LENGTH(N'dbo.ShopItemMap',N'XD_Existing') IS NOT NULL
                BEGIN SET @LegacyColumns=@LegacyColumns+N',XD_Existing';SET @LegacyValues=@LegacyValues+N',0';END;
                IF COL_LENGTH(N'dbo.ShopItemMap',N'XD_Date') IS NOT NULL
                BEGIN SET @LegacyColumns=@LegacyColumns+N',XD_Date';SET @LegacyValues=@LegacyValues+N',GETDATE()';END;
                IF @LegacyIdentity=0
                BEGIN
                    IF @LegacyMax IS NULL OR @LegacyMax<0 SET @LegacyMax=0;
                    IF @LegacyMax>=2147483647 RAISERROR('GM_SHOP_LIMIT: no native product identity remains.',16,1);
                    SET @LegacyID=@LegacyMax+1;
                    SET @LegacyColumns=N'ProductNum,'+@LegacyColumns;
                    SET @LegacyValues=N'@ID,'+@LegacyValues;
                END;
                SET @LegacySql=N'INSERT dbo.ShopItemMap('+@LegacyColumns+N') VALUES('+@LegacyValues+N');';
                IF @LegacyIdentity=1 SET @LegacySql=@LegacySql+N' SET @ID=CONVERT(bigint,SCOPE_IDENTITY());';
                EXEC sys.sp_executesql @LegacySql,
                    N'@M int,@S int,@N varchar(100),@Q int,@P int,@C int,@W int,@A int,@ID bigint OUTPUT',
                    @M=@MainID,@S=@SubID,@N=@Name,@Q=@Stock,@P=@Price,@C=@Category,@W=@Currency,@A=@IsSale,@ID=@LegacyID OUTPUT;
                IF @LegacyID IS NULL OR @LegacyID NOT BETWEEN 1 AND 2147483647
                    RAISERROR('GM_SHOP_LIMIT: product identity exceeds the native 32-bit range.',16,1);
                SET @ProductNum=CONVERT(int,@LegacyID);
                SET @CatalogID=@ProductNum;
                IF NOT EXISTS(SELECT 1 FROM dbo.GameItemShop WHERE idx=@CatalogID AND ProductNum=@ProductNum AND ItemMain=@MainID AND ItemSub=@SubID)
                    RAISERROR('GM_SHOP_MAPPING: new legacy row is not represented by the matching adapter.',16,1);
            END
            ELSE
            BEGIN
                -- A genuine separate catalog may coexist with the legacy
                -- product schema. Keep the product metadata bound and use the
                -- numeric legacy Category as its wallet only when compatible;
                -- a web-shop varchar Category keeps its existing semantics.
                DECLARE @Columns nvarchar(1000),@Values nvarchar(1000),@Sql nvarchar(2500);
                DECLARE @NativeID bigint,@NativeMax bigint,@NativeIdentity int;
                SELECT @NativeMax=MAX(CONVERT(bigint,ProductNum)) FROM dbo.ShopItemMap WITH(TABLOCKX,HOLDLOCK);
                IF EXISTS(SELECT 1 FROM dbo.ShopItemMap WHERE ProductNum IS NULL)
                  OR EXISTS(SELECT ProductNum FROM dbo.ShopItemMap GROUP BY ProductNum HAVING COUNT(*)>1)
                    RAISERROR('GM_SHOP_MAPPING: product IDs must be non-null and unique.',16,1);
                IF NOT EXISTS
                    (SELECT 1 FROM sys.indexes i WHERE i.object_id=OBJECT_ID(N'dbo.ShopItemMap')
                     AND i.is_unique=1 AND i.is_disabled=0 AND i.is_hypothetical=0
                     AND (SELECT COUNT(*) FROM sys.index_columns k WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal>0)=1
                     AND EXISTS(SELECT 1 FROM sys.index_columns k INNER JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id
                         WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=1 AND c.name=N'ProductNum'))
                    RAISERROR('GM_SHOP_MAPPING: ProductNum requires its own unique key.',16,1);
                SET @NativeIdentity=COLUMNPROPERTY(OBJECT_ID(N'dbo.ShopItemMap'),N'ProductNum',N'IsIdentity');
                IF @NativeIdentity IS NULL RAISERROR('GM_SHOP_MAPPING: missing ProductNum.',16,1);
                SET @Columns=N'ItemMain,ItemSub,ItemName,ItemStock,ItemMoney';
                SET @Values=N'@M,@S,@N,@Q,@P';
                IF COL_LENGTH(N'dbo.ShopItemMap',N'XD_Existing') IS NOT NULL
                BEGIN SET @Columns=@Columns+N',XD_Existing'; SET @Values=@Values+N',0'; END;
                IF COL_LENGTH(N'dbo.ShopItemMap',N'XD_Date') IS NOT NULL
                BEGIN SET @Columns=@Columns+N',XD_Date'; SET @Values=@Values+N',GETDATE()'; END;
                IF COL_LENGTH(N'dbo.ShopItemMap',N'ItemOrder') IS NOT NULL
                BEGIN
                    IF NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ShopItemMap') AND name=N'ItemOrder' AND system_type_id IN(48,52,56,127) AND is_computed=0)
                        RAISERROR('GM_SHOP_MAPPING: ItemOrder must be a writable integer category.',16,1);
                    SET @Columns=@Columns+N',ItemOrder'; SET @Values=@Values+N',@C';
                END;
                IF EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ShopItemMap') AND name=N'Category' AND system_type_id IN(48,52,56,127))
                BEGIN
                    IF EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ShopItemMap') AND name=N'Category' AND is_computed=1)
                        RAISERROR('GM_SHOP_MAPPING: numeric Category must be writable.',16,1);
                    SET @Columns=@Columns+N',Category'; SET @Values=@Values+N',@W';
                END;
                IF COL_LENGTH(N'dbo.ShopItemMap',N'ItemVisible') IS NOT NULL
                BEGIN
                    IF NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ShopItemMap') AND name=N'ItemVisible' AND system_type_id IN(48,52,56,127,104) AND is_computed=0)
                        RAISERROR('GM_SHOP_MAPPING: ItemVisible must be a writable sale flag.',16,1);
                    SET @Columns=@Columns+N',ItemVisible'; SET @Values=@Values+N',@A';
                END;
                IF @NativeIdentity=0
                BEGIN
                    IF @NativeMax IS NULL OR @NativeMax<0 SET @NativeMax=0;
                    IF @NativeMax>=2147483647 RAISERROR('GM_SHOP_LIMIT: no native product identity remains.',16,1);
                    SET @NativeID=@NativeMax+1;
                    SET @Columns=N'ProductNum,'+@Columns;
                    SET @Values=N'@ID,'+@Values;
                END;
                SET @Sql=N'INSERT dbo.ShopItemMap('+@Columns+N') VALUES('+@Values+N');';
                IF @NativeIdentity=1 SET @Sql=@Sql+N' SET @ID=CONVERT(bigint,SCOPE_IDENTITY());';
                EXEC sys.sp_executesql @Sql,N'@M int,@S int,@N varchar(100),@Q int,@P int,@C int,@W int,@A int,@ID bigint OUTPUT',
                    @M=@MainID,@S=@SubID,@N=@Name,@Q=@Stock,@P=@Price,@C=@Category,@W=@Currency,@A=@IsSale,@ID=@NativeID OUTPUT;
                IF @NativeID IS NULL OR @NativeID NOT BETWEEN 1 AND 2147483647
                    RAISERROR('GM_SHOP_LIMIT: product identity exceeds the native 32-bit range.',16,1);
                SET @ProductNum=CONVERT(int,@NativeID);
                INSERT dbo.GameItemShop(ProductNum,ItemMain,ItemSub,ItemName,ItemStock,ItemMoney,ItemCategory,ShopType,IsSale)
                VALUES(@ProductNum,@MainID,@SubID,@Name,@Stock,@Price,@Category,@Currency,@IsSale);
                SET @CatalogID=CONVERT(int,SCOPE_IDENTITY());
            END;
        END
        ELSE
        BEGIN
            DECLARE @ActualVersion binary(8),@OldProduct int,@OldMain int,@OldSub int;
            SELECT @ActualVersion=GmShopVersion,@OldProduct=ProductNum,@OldMain=ItemMain,@OldSub=ItemSub
            FROM dbo.GameItemShop WITH(UPDLOCK,HOLDLOCK) WHERE idx=@CatalogID;
            IF @ActualVersion IS NULL RAISERROR('GM_SHOP_NOT_FOUND: refresh the list.',16,1);
            IF @ActualVersion<>@ExpectedVersion RAISERROR('GM_SHOP_STALE: catalog or stock changed; refresh before saving.',16,1);
            IF @OldProduct<>@ProductNum OR @OldMain<>@MainID OR @OldSub<>@SubID
                RAISERROR('GM_SHOP_IDENTITY: add a new product to change the item; existing bank deliveries keep their identity.',16,1);
            IF NOT EXISTS(SELECT 1 FROM dbo.ShopItemMap WITH(HOLDLOCK)
                WHERE ProductNum=@ProductNum AND ItemMain=@MainID AND ItemSub=@SubID)
                RAISERROR('GM_SHOP_MAPPING: mapping is missing or does not match.',16,1);
            -- Never rewrite a product mapping that may serve unclaimed purchases.
            UPDATE dbo.GameItemShop SET ItemName=@Name,ItemStock=@Stock,ItemMoney=@Price,
                ItemCategory=@Category,ShopType=@Currency,IsSale=@IsSale WHERE idx=@CatalogID;
        END;
        INSERT @Result SELECT idx,ProductNum,ItemMain,ItemSub,ItemName,ItemStock,ItemMoney,
            ItemCategory,ShopType,CONVERT(int,IsSale),GmShopVersion FROM dbo.GameItemShop WHERE idx=@CatalogID;
        COMMIT;
        SELECT CatalogID,ProductNum,ItemMain,ItemSub,ItemName,ItemStock,ItemMoney,ItemCategory,ShopType,IsSale,GmShopVersion FROM @Result;
    END TRY
    BEGIN CATCH
        IF @@TRANCOUNT>0 ROLLBACK;
        DECLARE @Error nvarchar(2048); SET @Error=ERROR_MESSAGE(); RAISERROR(@Error,16,1);
    END CATCH;
END;
GO
IF OBJECT_ID(N'dbo.GMShop_Retire',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.GMShop_Retire AS RETURN');
GO
ALTER PROCEDURE dbo.GMShop_Retire @CatalogID int,@ExpectedVersion varbinary(32)
AS
BEGIN
    SET NOCOUNT ON; SET XACT_ABORT ON;
    IF @CatalogID IS NULL OR @CatalogID<=0 OR @ExpectedVersion IS NULL OR DATALENGTH(@ExpectedVersion)<>8
    BEGIN RAISERROR('GM_SHOP_INVALID: catalog identity and version are required.',16,1); RETURN; END;
    DECLARE @Result TABLE(CatalogID int,IsSale int,GmShopVersion binary(8));
    BEGIN TRY
        BEGIN TRANSACTION;
        DECLARE @ActualVersion binary(8);
        SELECT @ActualVersion=GmShopVersion FROM dbo.GameItemShop WITH(UPDLOCK,HOLDLOCK) WHERE idx=@CatalogID;
        IF @ActualVersion IS NULL RAISERROR('GM_SHOP_NOT_FOUND: refresh the list.',16,1);
        IF @ActualVersion<>@ExpectedVersion RAISERROR('GM_SHOP_STALE: catalog or stock changed; refresh before retiring.',16,1);
        UPDATE dbo.GameItemShop SET IsSale=0 WHERE idx=@CatalogID;
        INSERT @Result SELECT idx,CONVERT(int,IsSale),GmShopVersion FROM dbo.GameItemShop WHERE idx=@CatalogID;
        COMMIT;
        SELECT CatalogID,IsSale,GmShopVersion FROM @Result;
    END TRY
    BEGIN CATCH
        IF @@TRANCOUNT>0 ROLLBACK;
        DECLARE @Error nvarchar(2048); SET @Error=ERROR_MESSAGE(); RAISERROR(@Error,16,1);
    END CATCH;
END;
GO
