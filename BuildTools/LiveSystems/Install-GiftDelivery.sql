-- MANUAL SQLCMD migration; run with -b after Install-LiveShop.sql and
-- Install-LiveShopPresence.sql. Never executed by the game or build scripts.
-- SQL Server 2005 compatible, same local SQL instance only.
-- REQUIRED -v ShopDatabase="..." GameDatabase="..."
USE [$(GameDatabase)];
GO
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
GO
IF OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL OR OBJECT_ID(N'dbo.LiveShopPresence',N'U') IS NULL
BEGIN RAISERROR('Gift delivery requires ChaInfo and LiveShopPresence in GameDatabase.',16,1); RETURN; END;
IF COL_LENGTH(N'dbo.ChaInfo',N'InventoryRevision') IS NULL
    ALTER TABLE dbo.ChaInfo ADD InventoryRevision int NOT NULL CONSTRAINT DF_GiftInventoryRevision DEFAULT(0) WITH VALUES;
GO
IF NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ChaInfo') AND name=N'InventoryRevision' AND system_type_id=56 AND is_nullable=0 AND is_computed=0)
BEGIN RAISERROR('InventoryRevision must be a non-null int column.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM dbo.ChaInfo WHERE InventoryRevision<0)
BEGIN RAISERROR('Negative inventory revision requires manual repair.',16,1); RETURN; END;
GO
USE [$(ShopDatabase)];
GO
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
GO
IF OBJECT_ID(N'dbo.LiveShopCharacter',N'SN') IS NULL OR OBJECT_ID(N'dbo.LiveShopPresence',N'SN') IS NULL OR OBJECT_ID(N'dbo.LiveShopOrder',N'U') IS NULL
BEGIN RAISERROR('Install shop and presence synonyms before gift delivery.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM sys.synonyms WHERE schema_id=SCHEMA_ID(N'dbo') AND name IN(N'LiveShopCharacter',N'LiveShopPresence')
 AND (PARSENAME(base_object_name,4) IS NOT NULL OR ISNULL(PARSENAME(base_object_name,3),N'')<>N'$(GameDatabase)'
 OR ISNULL(PARSENAME(base_object_name,2),N'')<>N'dbo' OR ISNULL(PARSENAME(base_object_name,1),N'')<>CASE name WHEN N'LiveShopCharacter' THEN N'ChaInfo' ELSE N'LiveShopPresence' END))
BEGIN RAISERROR('Gift delivery synonyms target unexpected catalogs.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.LiveShopGiftDelivery',N'U') IS NULL
CREATE TABLE dbo.LiveShopGiftDelivery
(
 DeliveryID uniqueidentifier NOT NULL PRIMARY KEY,DeliverySerial bigint IDENTITY(1,1) NOT NULL,
 OrderID uniqueidentifier NOT NULL,
 RecipientUser int NOT NULL,RecipientCharacter int NOT NULL,
 ItemMain int NOT NULL,ItemSub int NOT NULL,
 CreatedAt datetime NOT NULL CONSTRAINT DF_GiftDeliveryCreated DEFAULT(GETUTCDATE()),
 ClaimedAt datetime NULL,[Checkpoint] uniqueidentifier NULL,
 CONSTRAINT FK_GiftDeliveryOrder FOREIGN KEY(OrderID) REFERENCES dbo.LiveShopOrder(OrderID),
 CONSTRAINT CK_GiftDelivery CHECK(RecipientUser>0 AND RecipientCharacter>0 AND ItemMain BETWEEN 0 AND 6143 AND ItemSub BETWEEN 0 AND 1023
  AND ((ClaimedAt IS NULL AND [Checkpoint] IS NULL) OR (ClaimedAt IS NOT NULL AND [Checkpoint] IS NOT NULL)))
);
IF COL_LENGTH(N'dbo.LiveShopGiftDelivery',N'DeliverySerial') IS NULL
 ALTER TABLE dbo.LiveShopGiftDelivery ADD DeliverySerial bigint IDENTITY(1,1) NOT NULL;
IF NOT EXISTS(SELECT 1 FROM sys.indexes WHERE object_id=OBJECT_ID(N'dbo.LiveShopGiftDelivery') AND name=N'IX_GiftDeliveryPending')
CREATE INDEX IX_GiftDeliveryPending ON dbo.LiveShopGiftDelivery(RecipientUser,RecipientCharacter,ClaimedAt,DeliveryID);
IF OBJECT_ID(N'dbo.LiveShopGiftCheckpoint',N'U') IS NULL
CREATE TABLE dbo.LiveShopGiftCheckpoint
(
 [Checkpoint] uniqueidentifier NOT NULL PRIMARY KEY,
 RecipientUser int NOT NULL,RecipientCharacter int NOT NULL,SessionID uniqueidentifier NOT NULL,
 ExpectedRevision int NOT NULL,InventoryRevision int NOT NULL,
 InventoryHash binary(20) NOT NULL,UnitCount int NOT NULL,
 CreatedAt datetime NOT NULL CONSTRAINT DF_GiftCheckpointCreated DEFAULT(GETUTCDATE()),
 CONSTRAINT CK_GiftCheckpoint CHECK(ExpectedRevision>=0 AND InventoryRevision=ExpectedRevision+1 AND UnitCount BETWEEN 1 AND 10)
);
GO
IF OBJECT_ID(N'dbo.LiveShopGift_InventoryHash',N'FN') IS NULL EXEC(N'CREATE FUNCTION dbo.LiveShopGift_InventoryHash(@Data varbinary(max)) RETURNS binary(20) AS BEGIN RETURN NULL END');
GO
ALTER FUNCTION dbo.LiveShopGift_InventoryHash(@Data varbinary(max)) RETURNS binary(20)
AS
BEGIN
 -- HASHBYTES in SQL2005 is limited to 8000 bytes. Hash every inventory byte.
 DECLARE @Hash varbinary(20),@Position int,@Length int;
 SET @Hash=0x;SET @Position=1;SET @Length=DATALENGTH(@Data);
 WHILE @Position<=@Length
 BEGIN
  SET @Hash=HASHBYTES('SHA1',CONVERT(varbinary(8000),@Hash+SUBSTRING(@Data,@Position,7980)));
  SET @Position=@Position+7980;
 END;
 RETURN CONVERT(binary(20),@Hash);
END;
GO
IF OBJECT_ID(N'dbo.LiveShopGift_Pending',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShopGift_Pending AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShopGift_Pending @RecipientUser int,@RecipientCharacter int,@SessionText varchar(36)
AS
BEGIN
 SET NOCOUNT ON;SET XACT_ABORT ON;
 DECLARE @Session uniqueidentifier,@Pending int,@Result int;
 SET @Result=2;SET @Pending=0;
 BEGIN TRY
  IF @RecipientUser IS NULL OR @RecipientCharacter IS NULL OR @SessionText IS NULL OR @RecipientUser<=0 OR @RecipientCharacter<=0 OR LEN(@SessionText)<>36 RAISERROR('Invalid gift recipient.',16,1);
  SET @Session=CONVERT(uniqueidentifier,@SessionText);
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@RecipientCharacter AND UserNum=@RecipientUser AND ChaDeleted=0)
   RAISERROR('Gift character ownership mismatch.',16,1);
  SET @Result=3;
  IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@RecipientUser AND ChaNum=@RecipientCharacter AND SessionID=@Session AND Role=2)
   OR EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@RecipientUser AND Role=2 AND SessionID<>@Session)
   RAISERROR('Gift field presence mismatch.',16,1);
  SELECT @Pending=COUNT(*) FROM dbo.LiveShopGiftDelivery WHERE RecipientUser=@RecipientUser AND RecipientCharacter=@RecipientCharacter AND ClaimedAt IS NULL;
  COMMIT;
  SELECT 0 Result,@Pending PendingCount;
  SELECT TOP 10 CONVERT(varchar(36),DeliveryID) DeliveryID,ItemMain,ItemSub,DeliverySerial
   FROM dbo.LiveShopGiftDelivery WHERE RecipientUser=@RecipientUser AND RecipientCharacter=@RecipientCharacter AND ClaimedAt IS NULL
   ORDER BY CreatedAt,DeliveryID;
 END TRY
 BEGIN CATCH
  IF @@TRANCOUNT>0 ROLLBACK;
  SELECT @Result Result,0 PendingCount;
  SELECT CONVERT(varchar(36),NULL) DeliveryID,CONVERT(int,NULL) ItemMain,CONVERT(int,NULL) ItemSub,CONVERT(bigint,NULL) DeliverySerial WHERE 1=0;
 END CATCH;
END;
GO
IF OBJECT_ID(N'dbo.LiveShopGift_Finalize',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShopGift_Finalize AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShopGift_Finalize
 @RecipientUser int,@RecipientCharacter int,@SessionText varchar(36),@ExpectedRevision int,
 @CheckpointText varchar(36),@DeliveryXml varchar(4000),@Inventory varbinary(max)
AS
BEGIN
 SET NOCOUNT ON;SET XACT_ABORT ON;
 DECLARE @Session uniqueidentifier,@Checkpoint uniqueidentifier,@Ids xml,@Hash binary(20),@Count int,@Revision int,@Result int;
 DECLARE @Batch TABLE(DeliveryID uniqueidentifier NOT NULL PRIMARY KEY);
 SET @Result=2;SET @Revision=@ExpectedRevision;
 BEGIN TRY
  IF @RecipientUser IS NULL OR @RecipientCharacter IS NULL OR @ExpectedRevision IS NULL OR @SessionText IS NULL OR @CheckpointText IS NULL OR @DeliveryXml IS NULL OR @Inventory IS NULL
   OR @RecipientUser<=0 OR @RecipientCharacter<=0 OR @ExpectedRevision<0 OR @ExpectedRevision>=2147483647
   OR LEN(@SessionText)<>36 OR LEN(@CheckpointText)<>36 OR DATALENGTH(@Inventory)<12 OR DATALENGTH(@Inventory)>1048576
   RAISERROR('Invalid gift checkpoint.',16,1);
  SET @Session=CONVERT(uniqueidentifier,@SessionText);SET @Checkpoint=CONVERT(uniqueidentifier,@CheckpointText);
  SET @Ids=CONVERT(xml,@DeliveryXml);
  IF @Ids.exist('/deliveries')<>1 OR @Ids.value('count(/deliveries/id)','int') NOT BETWEEN 1 AND 10
   OR @Ids.value('count(/*)','int')<>1 OR @Ids.exist('/deliveries/*[not(self::id)]')=1
   RAISERROR('Invalid gift batch.',16,1);
  INSERT @Batch SELECT CONVERT(uniqueidentifier,n.value('@value','varchar(36)')) FROM @Ids.nodes('/deliveries/id') t(n);
  SELECT @Count=COUNT(*) FROM @Batch;
  SET @Hash=dbo.LiveShopGift_InventoryHash(@Inventory);
  IF @Hash IS NULL RAISERROR('Gift hash failed.',16,1);
  BEGIN TRAN;
  SET @Result=4;
  SELECT @Revision=InventoryRevision FROM dbo.LiveShopCharacter WITH(UPDLOCK,HOLDLOCK)
   WHERE ChaNum=@RecipientCharacter AND UserNum=@RecipientUser AND ChaDeleted=0;
  IF @@ROWCOUNT<>1 RAISERROR('Gift character ownership mismatch.',16,1);
  SET @Result=3;
  IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@RecipientUser AND ChaNum=@RecipientCharacter AND SessionID=@Session AND Role=2)
   OR EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@RecipientUser AND Role=2 AND SessionID<>@Session)
   RAISERROR('Gift field presence mismatch.',16,1);
  SET @Result=4;
  IF EXISTS(SELECT 1 FROM dbo.LiveShopGiftCheckpoint WITH(UPDLOCK,HOLDLOCK) WHERE [Checkpoint]=@Checkpoint)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopGiftCheckpoint WHERE [Checkpoint]=@Checkpoint AND RecipientUser=@RecipientUser AND RecipientCharacter=@RecipientCharacter
     AND SessionID=@Session AND ExpectedRevision=@ExpectedRevision AND InventoryHash=@Hash AND UnitCount=@Count AND InventoryRevision=@Revision)
    OR (SELECT COUNT(*) FROM dbo.LiveShopGiftDelivery d JOIN @Batch b ON b.DeliveryID=d.DeliveryID
       WHERE d.[Checkpoint]=@Checkpoint AND d.RecipientUser=@RecipientUser AND d.RecipientCharacter=@RecipientCharacter AND d.ClaimedAt IS NOT NULL)<>@Count
    RAISERROR('Gift checkpoint payload mismatch.',16,1);
   SELECT @Revision=InventoryRevision FROM dbo.LiveShopGiftCheckpoint WHERE [Checkpoint]=@Checkpoint;
   COMMIT;SELECT 0 Result,@Revision InventoryRevision;RETURN;
  END;
  IF @Revision<>@ExpectedRevision RAISERROR('Gift inventory revision changed.',16,1);
  IF (SELECT COUNT(*) FROM dbo.LiveShopGiftDelivery d WITH(UPDLOCK,HOLDLOCK) JOIN @Batch b ON b.DeliveryID=d.DeliveryID
      WHERE d.RecipientUser=@RecipientUser AND d.RecipientCharacter=@RecipientCharacter AND d.ClaimedAt IS NULL AND d.[Checkpoint] IS NULL)<>@Count
   RAISERROR('Gift rows already claimed or not owned.',16,1);
  UPDATE dbo.LiveShopCharacter SET ChaInven=@Inventory,InventoryRevision=InventoryRevision+1
   WHERE ChaNum=@RecipientCharacter AND UserNum=@RecipientUser AND ChaDeleted=0 AND InventoryRevision=@ExpectedRevision;
  IF @@ROWCOUNT<>1 RAISERROR('Gift inventory compare-and-swap failed.',16,1);
  UPDATE d SET ClaimedAt=GETUTCDATE(),[Checkpoint]=@Checkpoint FROM dbo.LiveShopGiftDelivery d JOIN @Batch b ON b.DeliveryID=d.DeliveryID;
  IF @@ROWCOUNT<>@Count RAISERROR('Gift claim count mismatch.',16,1);
  SET @Revision=@ExpectedRevision+1;
  INSERT dbo.LiveShopGiftCheckpoint([Checkpoint],RecipientUser,RecipientCharacter,SessionID,ExpectedRevision,InventoryRevision,InventoryHash,UnitCount)
   VALUES(@Checkpoint,@RecipientUser,@RecipientCharacter,@Session,@ExpectedRevision,@Revision,@Hash,@Count);
  COMMIT;SELECT 0 Result,@Revision InventoryRevision;
 END TRY
 BEGIN CATCH
  IF @@TRANCOUNT>0 ROLLBACK;
  SELECT @Result Result,@Revision InventoryRevision;
 END CATCH;
END;
GO
