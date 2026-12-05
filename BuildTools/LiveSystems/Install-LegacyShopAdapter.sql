-- SQL Server 2005+. Run before Install-LiveShop.sql with all game servers stopped.
-- Uses the existing ShopItemMap catalog and ShopPurchase bank. No catalog rows,
-- purchases, wallet balances, product IDs, prices, stock or visibility are copied/reset.
-- Legacy native mapping: ItemOrder=category, Category=wallet, ItemVisible=sale flag.
USE [$(ShopDatabase)];
GO
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
SET XACT_ABORT ON;
GO
-- A genuine newer table remains supported; it needs no legacy adapter.
IF OBJECT_ID(N'dbo.GameItemShop',N'U') IS NOT NULL RETURN;
IF OBJECT_ID(N'dbo.ShopItemMap',N'U') IS NULL OR OBJECT_ID(N'dbo.ShopPurchase',N'U') IS NULL
BEGIN RAISERROR('Existing dbo.ShopItemMap and dbo.ShopPurchase are required in ShopDatabase. Check the SQL instance, database and permissions.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.GameItemShop') IS NOT NULL AND
 (OBJECT_ID(N'dbo.GameItemShop',N'V') IS NULL OR NOT EXISTS
  (SELECT 1 FROM sys.extended_properties WHERE class=1 AND major_id=OBJECT_ID(N'dbo.GameItemShop')
   AND minor_id=0 AND name=N'JuverLegacyShopAdapter' AND CONVERT(nvarchar(20),value)=N'1'))
BEGIN RAISERROR('An unrelated GameItemShop object exists. Review it before installing the legacy adapter.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM sys.objects WHERE name=N'GameItemShop' AND schema_id<>SCHEMA_ID(N'dbo'))
BEGIN RAISERROR('GameItemShop exists under another schema. Review its owner before creating an adapter.',16,1); RETURN; END;
DECLARE @Required TABLE(Name sysname,TypeID int,TypeID2 int,MinLength int);
INSERT @Required VALUES(N'ProductNum',127,56,0);
INSERT @Required VALUES(N'ItemMain',56,56,0);
INSERT @Required VALUES(N'ItemSub',56,56,0);
INSERT @Required VALUES(N'ItemName',167,167,64);
INSERT @Required VALUES(N'Itemstock',127,56,0);
INSERT @Required VALUES(N'ItemMoney',60,56,0);
INSERT @Required VALUES(N'ItemOrder',56,56,0);
INSERT @Required VALUES(N'Category',56,56,0);
INSERT @Required VALUES(N'ItemVisible',56,104,0);
DECLARE @Bad sysname,@BadDetails nvarchar(1500);
SELECT TOP 1 @Bad=r.Name,@BadDetails=N'ShopItemMap column '+r.Name+
 N' is missing or incompatible. Connected SQL='+CONVERT(nvarchar(128),SERVERPROPERTY('ServerName'))+
 N'; database='+DB_NAME()+N'; actualName='+COALESCE(QUOTENAME(c.name),N'<missing>')+
 N'; systemTypeID='+COALESCE(CONVERT(nvarchar(12),c.system_type_id),N'<missing>')+
 N'; computed='+COALESCE(CONVERT(nvarchar(12),c.is_computed),N'<missing>')+
 N'; bytes='+COALESCE(CONVERT(nvarchar(12),c.max_length),N'<missing>')+
 N'; acceptedTypeIDs='+CONVERT(nvarchar(12),r.TypeID)+N'/'+CONVERT(nvarchar(12),r.TypeID2)
 FROM @Required r LEFT JOIN sys.columns c
 ON c.object_id=OBJECT_ID(N'dbo.ShopItemMap') AND c.name=r.Name
 WHERE c.column_id IS NULL OR c.system_type_id NOT IN(r.TypeID,r.TypeID2)
 OR c.is_computed=1 OR (r.MinLength>0 AND c.max_length<r.MinLength);
IF @Bad IS NOT NULL
BEGIN RAISERROR('%s',16,1,@BadDetails); RETURN; END;
BEGIN TRY
 BEGIN TRANSACTION;
 -- Serialize DDL and check product identity without modifying existing rows.
 IF EXISTS(SELECT ProductNum FROM dbo.ShopItemMap WITH(TABLOCKX,HOLDLOCK)
   GROUP BY ProductNum HAVING COUNT(*)>1) OR EXISTS(SELECT 1 FROM dbo.ShopItemMap WHERE ProductNum IS NULL)
  RAISERROR('ShopItemMap ProductNum must be unique and non-null. Existing rows were not changed.',16,1);
 IF COL_LENGTH(N'dbo.ShopItemMap',N'GmShopVersion') IS NULL
 BEGIN
  IF EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ShopItemMap') AND system_type_id=189)
   RAISERROR('ShopItemMap already has a differently named rowversion. Review it before installing.',16,1);
  EXEC(N'ALTER TABLE dbo.ShopItemMap ADD GmShopVersion rowversion');
 END;
 IF NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ShopItemMap')
   AND name=N'GmShopVersion' AND system_type_id=189)
  RAISERROR('ShopItemMap.GmShopVersion must be a genuine rowversion.',16,1);
 DECLARE @Definition nvarchar(max),@Verb nvarchar(10);
 SET @Verb=CASE WHEN OBJECT_ID(N'dbo.GameItemShop',N'V') IS NULL THEN N'CREATE' ELSE N'ALTER' END;
 SET @Definition=@Verb+N' VIEW dbo.GameItemShop AS
 SELECT ProductNum AS idx,ProductNum,ItemMain,ItemSub,ItemOrder AS ItemCategory,
  Itemstock AS ItemStock,ItemMoney,ItemName,Category AS ShopType,
  ItemVisible AS IsSale,GmShopVersion
 FROM dbo.ShopItemMap
 WHERE ProductNum BETWEEN 1 AND 2147483647 AND Itemstock BETWEEN 0 AND 2147483647
  AND ItemMoney BETWEEN 0 AND 2147483647 AND ItemMoney=FLOOR(ItemMoney)
  AND ItemMain BETWEEN 0 AND 65534 AND ItemSub BETWEEN 0 AND 65534
  AND ItemOrder BETWEEN 0 AND 5 AND Category IN(1,2) AND ItemVisible IN(0,1)
  AND ItemName IS NOT NULL
 WITH CHECK OPTION';
 EXEC sys.sp_executesql @Definition;
 IF NOT EXISTS(SELECT 1 FROM sys.extended_properties WHERE class=1 AND major_id=OBJECT_ID(N'dbo.GameItemShop')
  AND minor_id=0 AND name=N'JuverLegacyShopAdapter')
  EXEC sys.sp_addextendedproperty @name=N'JuverLegacyShopAdapter',@value=N'1',
   @level0type=N'SCHEMA',@level0name=N'dbo',@level1type=N'VIEW',@level1name=N'GameItemShop';
 COMMIT;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK;
 DECLARE @Error nvarchar(2048); SET @Error=ERROR_MESSAGE(); RAISERROR(@Error,16,1); RETURN;
END CATCH;
-- Invalid native-int ranges, fractional point prices, or unsupported category/wallet
-- rows remain in ShopItemMap unchanged. They cannot be quoted, charged or rounded.
DECLARE @Unsupported int;
EXEC sys.sp_executesql N'SELECT @Count=COUNT(*) FROM dbo.ShopItemMap m WHERE m.ItemVisible=1
 AND NOT EXISTS(SELECT 1 FROM dbo.GameItemShop g WHERE g.ProductNum=m.ProductNum)',
 N'@Count int OUTPUT',@Count=@Unsupported OUTPUT;
IF @Unsupported>0
 RAISERROR('WARNING: %d visible ShopItemMap rows are outside the current itemshop protocol and were left unchanged; review IDs, stock, whole-point price, ItemOrder 0..5 and Category 1/2.',10,1,@Unsupported);
PRINT 'Legacy catalog adapter ready: ShopItemMap is authoritative; ShopPurchase remains the B bank.';
GO
