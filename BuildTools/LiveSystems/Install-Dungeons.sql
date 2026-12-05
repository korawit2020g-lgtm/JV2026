-- SQLCMD: -v ShopDatabase=RanShop UserDatabase=RanUser GameDatabase=RanGame1
-- SQL Server 2005+, same-instance databases. Manual migration, never auto-run.
USE [$(ShopDatabase)];
GO
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
GO
IF OBJECT_ID(N'dbo.LiveShopUser',N'SN') IS NULL OR OBJECT_ID(N'dbo.LiveShopCharacter',N'SN') IS NULL
BEGIN RAISERROR('Install-LiveShop.sql must be installed first.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.JDungeonRun',N'U') IS NULL
CREATE TABLE dbo.JDungeonRun
(
 RunID uniqueidentifier NOT NULL PRIMARY KEY,
 ServerKey varchar(48) NOT NULL,DungeonID int NOT NULL,DayKey char(8) NOT NULL,
 State tinyint NOT NULL,CreatedAt datetime NOT NULL DEFAULT(GETUTCDATE()),
 ExpiresAt datetime NOT NULL,CompletedAt datetime NULL,
 CONSTRAINT CK_JDungeonRun CHECK(DungeonID IN(1,2) AND State BETWEEN 0 AND 4)
);
IF OBJECT_ID(N'dbo.JDungeonMember',N'U') IS NULL
BEGIN
 CREATE TABLE dbo.JDungeonMember
 (
  RunID uniqueidentifier NOT NULL,UserNum int NOT NULL,ChaNum int NOT NULL,
  RewardPoints int NOT NULL,ClaimedAt datetime NULL,
  PRIMARY KEY(RunID,ChaNum),UNIQUE(RunID,UserNum),
  CONSTRAINT FK_JDungeonMember FOREIGN KEY(RunID) REFERENCES dbo.JDungeonRun(RunID),
  CONSTRAINT CK_JDungeonMember CHECK(UserNum>0 AND ChaNum>0 AND RewardPoints BETWEEN 1 AND 1000000)
 );
 CREATE INDEX IX_JDungeonMember_User ON dbo.JDungeonMember(UserNum,RunID);
END;
GO
IF OBJECT_ID(N'dbo.JDungeon_Action',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.JDungeon_Action AS RETURN');
GO
ALTER PROCEDURE dbo.JDungeon_Action
 @Operation int,@Run uniqueidentifier,@ServerKey varchar(48),@Dungeon int,@Limit int,@Reward int,
 @Duration int,@User int,@Character int,@RosterXml xml
AS
BEGIN
 SET NOCOUNT ON;SET XACT_ABORT ON;
 DECLARE @Result int,@Lock int,@Now datetime,@Day char(8),@State int,@Cash int,@Online int,@Amount bigint;
 DECLARE @Members TABLE(UserNum int NOT NULL,ChaNum int NOT NULL);
 SELECT @Result=0,@Now=GETUTCDATE(),@Cash=0,@Online=0;
 SET @Day=CONVERT(char(8),DATEADD(hour,7,@Now),112);
 IF @Operation NOT BETWEEN 1 AND 6 OR @User<=0 OR @Character<=0 OR @Dungeon NOT IN(0,1,2)
 BEGIN SET @Result=2;GOTO Response; END;
 IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WHERE ChaNum=@Character AND UserNum=@User AND ChaDeleted=0)
 BEGIN SET @Result=12;GOTO Response; END;
 BEGIN TRY
  BEGIN TRAN;
  -- The same lock covers admission, refund, completion and reward claims.
  EXEC @Lock=sys.sp_getapplock @Resource='JDungeon_Action_v1',@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=5000;
  IF @Lock<0 BEGIN SET @Result=7;GOTO Finish; END;
  UPDATE dbo.JDungeonRun SET State=3 WHERE State=0 AND ExpiresAt<@Now;
  UPDATE dbo.JDungeonRun SET State=4 WHERE State=1 AND ExpiresAt<@Now;
  IF @Operation=1 GOTO Finish;
  IF @Operation=2
  BEGIN
   IF @Dungeon NOT IN(1,2) OR @Limit NOT BETWEEN 1 AND 65535 OR @Reward NOT BETWEEN 1 AND 1000000
      OR @Duration NOT BETWEEN 30 AND 86400 OR LEN(@ServerKey) NOT BETWEEN 1 AND 48 OR @Run IS NULL
   BEGIN SET @Result=2;GOTO Finish; END;
   INSERT @Members SELECT m.value('@u','int'),m.value('@c','int') FROM @RosterXml.nodes('/members/m') t(m);
   IF (SELECT COUNT(*) FROM @Members) NOT BETWEEN 1 AND 8 OR
      EXISTS(SELECT UserNum FROM @Members GROUP BY UserNum HAVING COUNT(*)<>1) OR
      EXISTS(SELECT ChaNum FROM @Members GROUP BY ChaNum HAVING COUNT(*)<>1) OR
      NOT EXISTS(SELECT 1 FROM @Members WHERE UserNum=@User AND ChaNum=@Character) OR
      EXISTS(SELECT 1 FROM @Members m LEFT JOIN dbo.LiveShopCharacter c ON c.ChaNum=m.ChaNum AND c.UserNum=m.UserNum AND c.ChaDeleted=0 AND c.ChaOnline=1 WHERE c.ChaNum IS NULL)
   BEGIN SET @Result=12;GOTO Finish; END;
   IF EXISTS(SELECT 1 FROM dbo.JDungeonRun WHERE RunID=@Run)
   BEGIN
    IF NOT EXISTS(SELECT 1 FROM dbo.JDungeonRun WHERE RunID=@Run AND ServerKey=@ServerKey AND DungeonID=@Dungeon AND State IN(0,1,2))
       OR EXISTS(SELECT UserNum,ChaNum FROM @Members EXCEPT SELECT UserNum,ChaNum FROM dbo.JDungeonMember WHERE RunID=@Run)
       OR EXISTS(SELECT UserNum,ChaNum FROM dbo.JDungeonMember WHERE RunID=@Run EXCEPT SELECT UserNum,ChaNum FROM @Members)
    SET @Result=12;
    GOTO Finish;
   END;
   IF EXISTS(SELECT 1 FROM @Members m JOIN dbo.JDungeonMember dm ON dm.UserNum=m.UserNum JOIN dbo.JDungeonRun r ON r.RunID=dm.RunID WHERE r.State IN(0,1))
   BEGIN SET @Result=5;GOTO Finish; END;
   IF EXISTS(SELECT m.UserNum FROM @Members m JOIN dbo.JDungeonMember dm ON dm.UserNum=m.UserNum JOIN dbo.JDungeonRun r ON r.RunID=dm.RunID
             WHERE r.DayKey=@Day AND r.DungeonID=@Dungeon AND r.State<>3 GROUP BY m.UserNum HAVING COUNT(*)>=@Limit)
   BEGIN SET @Result=6;GOTO Finish; END;
   INSERT dbo.JDungeonRun(RunID,ServerKey,DungeonID,DayKey,State,ExpiresAt) VALUES(@Run,@ServerKey,@Dungeon,@Day,0,DATEADD(second,@Duration+300,@Now));
   INSERT dbo.JDungeonMember(RunID,UserNum,ChaNum,RewardPoints) SELECT @Run,UserNum,ChaNum,@Reward FROM @Members;
  END
  ELSE IF @Operation IN(3,4,5)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.JDungeonRun r JOIN dbo.JDungeonMember m ON r.RunID=m.RunID
       WHERE r.RunID=@Run AND r.ServerKey=@ServerKey AND r.DungeonID=@Dungeon AND m.UserNum=@User AND m.ChaNum=@Character)
   BEGIN SET @Result=12;GOTO Finish; END;
   SELECT @State=State FROM dbo.JDungeonRun WHERE RunID=@Run;
   IF @Operation=3
   BEGIN
    IF @State=0 UPDATE dbo.JDungeonRun SET State=1 WHERE RunID=@Run;
    ELSE IF @State NOT IN(1,2) SET @Result=12;
   END;
   IF @Operation=4
   BEGIN
    IF @State=1 UPDATE dbo.JDungeonRun SET State=2,CompletedAt=@Now WHERE RunID=@Run;
    ELSE IF @State<>2 SET @Result=12;
   END;
   IF @Operation=5 UPDATE dbo.JDungeonRun SET State=CASE State WHEN 0 THEN 3 WHEN 1 THEN 4 ELSE State END WHERE RunID=@Run;
  END
  ELSE IF @Operation=6
  BEGIN
   SELECT @Amount=ISNULL(SUM(CONVERT(bigint,m.RewardPoints)),0) FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID
    WHERE m.UserNum=@User AND m.ChaNum=@Character AND r.DungeonID=@Dungeon AND r.State=2 AND m.ClaimedAt IS NULL;
   IF @Amount=0 BEGIN SET @Result=11;GOTO Finish; END;
   UPDATE dbo.LiveShopUser WITH(UPDLOCK) SET UserPoint2=UserPoint2+CONVERT(int,@Amount)
    WHERE UserNum=@User AND @Amount<=2147483647 AND UserPoint2>=0 AND CONVERT(bigint,UserPoint2)+@Amount<=2147483647;
   IF @@ROWCOUNT<>1 BEGIN SET @Result=7;GOTO Finish; END;
   UPDATE m SET ClaimedAt=@Now FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID
    WHERE m.UserNum=@User AND m.ChaNum=@Character AND r.DungeonID=@Dungeon AND r.State=2 AND m.ClaimedAt IS NULL;
  END;
Finish:
  IF @Result=0 COMMIT TRAN ELSE ROLLBACK TRAN;
 END TRY
 BEGIN CATCH
  IF @@TRANCOUNT>0 ROLLBACK TRAN;
  SET @Result=7;
 END CATCH;
Response:
 SELECT @Cash=CASE WHEN UserPoint>=0 THEN UserPoint ELSE 0 END,@Online=CASE WHEN UserPoint2>=0 THEN UserPoint2 ELSE 0 END FROM dbo.LiveShopUser WHERE UserNum=@User;
 SELECT @Result Result,@Cash Topup,@Online Online,
 (SELECT COUNT(*) FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID WHERE m.UserNum=@User AND r.DungeonID=1 AND r.DayKey=@Day AND r.State<>3) Used1,
 (SELECT COUNT(*) FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID WHERE m.UserNum=@User AND m.ChaNum=@Character AND r.DungeonID=1 AND r.State=2 AND m.ClaimedAt IS NULL) Pending1,
 (SELECT COUNT(*) FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID WHERE m.UserNum=@User AND r.DungeonID=2 AND r.DayKey=@Day AND r.State<>3) Used2,
 (SELECT COUNT(*) FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID WHERE m.UserNum=@User AND m.ChaNum=@Character AND r.DungeonID=2 AND r.State=2 AND m.ClaimedAt IS NULL) Pending2;
END;
GO
