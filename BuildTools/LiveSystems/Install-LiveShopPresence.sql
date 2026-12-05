-- SQLCMD variables: GameDatabase, ShopDatabase. Run with all game services stopped.
-- No expiring leases: uncertain/crashed actors keep gifting blocked until reviewed.
USE [$(GameDatabase)];
GO
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
GO
IF OBJECT_ID(N'dbo.LiveShopPresence',N'U') IS NULL
BEGIN
 CREATE TABLE dbo.LiveShopPresence
 (
  SessionID uniqueidentifier NOT NULL PRIMARY KEY,UserNum int NOT NULL,ChaNum int NOT NULL,
  Role int NOT NULL,ProcessID uniqueidentifier NOT NULL,StartedUtc datetime NOT NULL DEFAULT(GETUTCDATE()),
  CONSTRAINT CK_LiveShopPresence CHECK(UserNum>0 AND ChaNum>0 AND Role IN(1,2))
 );
 CREATE INDEX IX_LiveShopPresence_Character ON dbo.LiveShopPresence(ChaNum,Role,SessionID);
END;
IF COL_LENGTH(N'dbo.LiveShopPresence',N'UserNum') IS NULL OR COL_LENGTH(N'dbo.LiveShopPresence',N'Role') IS NULL
 OR COL_LENGTH(N'dbo.LiveShopPresence',N'ProcessID') IS NULL
BEGIN RAISERROR('An incompatible prototype presence table exists; review it manually.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.LiveShopGateControl',N'U') IS NULL
BEGIN
 CREATE TABLE dbo.LiveShopGateControl(ControlID int NOT NULL PRIMARY KEY,Enabled bit NOT NULL,Version int NOT NULL);
 INSERT dbo.LiveShopGateControl VALUES(1,0,2);
END;
IF COL_LENGTH(N'dbo.LiveShopGateControl',N'Version') IS NULL
BEGIN RAISERROR('An incompatible prototype gate control exists; review it manually.',16,1); RETURN; END;
GO
IF OBJECT_ID(N'dbo.LiveShop_PresenceAdmit',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_PresenceAdmit AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_PresenceAdmit @User int,@Character int,@SessionText varchar(36),@Role int,@ProcessText varchar(36)
AS
BEGIN
 SET NOCOUNT ON;SET XACT_ABORT ON;
 DECLARE @Session uniqueidentifier,@Process uniqueidentifier;
 BEGIN TRY
  SELECT @Session=CONVERT(uniqueidentifier,@SessionText),@Process=CONVERT(uniqueidentifier,@ProcessText);
  IF @User<=0 OR @Character<=0 OR @Role NOT IN(1,2) OR @Session IS NULL OR @Process IS NULL
   OR @Session='00000000-0000-0000-0000-000000000000' OR @Process='00000000-0000-0000-0000-000000000000'
  BEGIN SELECT 1 Result;RETURN;END;
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.ChaInfo WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@Character AND UserNum=@User AND ChaDeleted=0)
  BEGIN ROLLBACK;SELECT 1 Result;RETURN;END;
  IF EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE SessionID=@Session)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopPresence WHERE SessionID=@Session AND UserNum=@User AND ChaNum=@Character AND Role=@Role AND ProcessID=@Process)
   BEGIN ROLLBACK;SELECT 1 Result;RETURN;END;
  END
  ELSE INSERT dbo.LiveShopPresence(SessionID,UserNum,ChaNum,Role,ProcessID) VALUES(@Session,@User,@Character,@Role,@Process);
  UPDATE dbo.ChaInfo SET ChaOnline=1 WHERE ChaNum=@Character;
  COMMIT;SELECT 0 Result;
 END TRY
 BEGIN CATCH
  IF @@TRANCOUNT>0 ROLLBACK;SELECT 2 Result;
 END CATCH;
END;
GO
IF OBJECT_ID(N'dbo.LiveShop_PresenceRelease',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_PresenceRelease AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_PresenceRelease @Character int,@SessionText varchar(36)
AS
BEGIN
 SET NOCOUNT ON;SET XACT_ABORT ON;
 DECLARE @Session uniqueidentifier,@Removed int;
 BEGIN TRY
  SET @Session=CONVERT(uniqueidentifier,@SessionText);
  IF @Character<=0 OR @Session IS NULL BEGIN SELECT 1 Result;RETURN;END;
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.ChaInfo WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@Character)
  BEGIN ROLLBACK;SELECT 1 Result;RETURN;END;
  DELETE dbo.LiveShopPresence WHERE SessionID=@Session AND ChaNum=@Character;SET @Removed=@@ROWCOUNT;
  IF @Removed=1 UPDATE dbo.ChaInfo SET ChaOnline=CASE WHEN EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@Character) THEN 1 ELSE 0 END WHERE ChaNum=@Character;
  COMMIT;SELECT 0 Result;
 END TRY
 BEGIN CATCH
  IF @@TRANCOUNT>0 ROLLBACK;SELECT 2 Result;
 END CATCH;
END;
GO
IF OBJECT_ID(N'dbo.LiveShop_ReconcilePresence',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_ReconcilePresence AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_ReconcilePresence @Character int
AS
BEGIN
 SET NOCOUNT ON;SET XACT_ABORT ON;
 UPDATE c SET ChaOnline=CASE WHEN EXISTS(SELECT 1 FROM dbo.LiveShopPresence p WHERE p.ChaNum=c.ChaNum) THEN 1 ELSE 0 END
 FROM dbo.ChaInfo c WHERE @Character=0 OR c.ChaNum=@Character;
END;
GO
USE [$(ShopDatabase)];
GO
IF OBJECT_ID(N'dbo.LiveShopPresence',N'SN') IS NULL EXEC(N'CREATE SYNONYM dbo.LiveShopPresence FOR [$(GameDatabase)].dbo.LiveShopPresence');
IF OBJECT_ID(N'dbo.LiveShopGateControl',N'SN') IS NULL EXEC(N'CREATE SYNONYM dbo.LiveShopGateControl FOR [$(GameDatabase)].dbo.LiveShopGateControl');
IF EXISTS(SELECT 1 FROM sys.synonyms WHERE name IN(N'LiveShopPresence',N'LiveShopGateControl') AND schema_id=SCHEMA_ID(N'dbo')
 AND (PARSENAME(base_object_name,4) IS NOT NULL OR ISNULL(PARSENAME(base_object_name,3),N'')<>N'$(GameDatabase)' OR ISNULL(PARSENAME(base_object_name,2),N'')<>N'dbo' OR PARSENAME(base_object_name,1)<>name))
BEGIN RAISERROR('Presence synonyms refer to unexpected databases.',16,1);RETURN;END;
GO
IF OBJECT_ID(N'dbo.LiveShop_PresenceAdmit',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_PresenceAdmit AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_PresenceAdmit @User int,@Character int,@SessionText varchar(36),@Role int,@ProcessText varchar(36)
AS BEGIN SET NOCOUNT ON;EXEC [$(GameDatabase)].dbo.LiveShop_PresenceAdmit @User,@Character,@SessionText,@Role,@ProcessText;END;
GO
IF OBJECT_ID(N'dbo.LiveShop_PresenceRelease',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_PresenceRelease AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_PresenceRelease @Character int,@SessionText varchar(36)
AS BEGIN SET NOCOUNT ON;EXEC [$(GameDatabase)].dbo.LiveShop_PresenceRelease @Character,@SessionText;END;
GO
