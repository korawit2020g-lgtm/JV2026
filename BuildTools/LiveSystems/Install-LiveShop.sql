-- MANUAL SQLCMD migration. Review database names and back up all three databases.
-- This file is never executed by the game or build/package scripts.
-- SQL Server 2005 (9.x) compatible. All three catalogs must be on the SAME
-- SQL Server instance for one transaction. Run with sqlcmd -b (stop on error).
-- REQUIRED sqlcmd -v UserDatabase="..." GameDatabase="..." ShopDatabase="..."
-- No :setvar defaults here: in-file :setvar would override command-line values.
USE [$(ShopDatabase)];
GO
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
GO
SET XACT_ABORT ON;
IF DB_ID(N'$(UserDatabase)') IS NULL OR DB_ID(N'$(GameDatabase)') IS NULL
BEGIN RAISERROR('LiveShop requires existing local user and game catalogs.',16,1); RETURN; END;
IF (OBJECT_ID(N'dbo.GameItemShop',N'U') IS NULL AND NOT EXISTS
 (SELECT 1 FROM sys.extended_properties WHERE class=1 AND major_id=OBJECT_ID(N'dbo.GameItemShop',N'V')
  AND minor_id=0 AND name=N'JuverLegacyShopAdapter' AND CONVERT(nvarchar(20),value)=N'1'))
 OR OBJECT_ID(N'dbo.ShopPurchase',N'U') IS NULL OR OBJECT_ID(N'dbo.ShopItemMap',N'U') IS NULL
BEGIN RAISERROR('Install the genuine shop catalog and purchase tables first.',16,1); RETURN; END;
IF COL_LENGTH(N'dbo.GameItemShop',N'IsSale') IS NULL
BEGIN
    IF OBJECT_ID(N'dbo.GameItemShop',N'U') IS NULL
    BEGIN RAISERROR('Legacy adapter must expose its existing visibility as IsSale.',16,1); RETURN; END;
    EXEC(N'ALTER TABLE dbo.GameItemShop ADD IsSale bit NOT NULL CONSTRAINT DF_GMShop_IsSale DEFAULT(1) WITH VALUES');
END;
IF COL_LENGTH(N'$(UserDatabase).dbo.UserInfo',N'UserPoint2') IS NULL
    ALTER TABLE [$(UserDatabase)].dbo.UserInfo ADD UserPoint2 int NOT NULL CONSTRAINT DF_LiveShop_UserPoint2 DEFAULT(0);
IF OBJECT_ID(N'dbo.LiveShopUser',N'SN') IS NULL
    EXEC(N'CREATE SYNONYM dbo.LiveShopUser FOR [$(UserDatabase)].dbo.UserInfo');
IF OBJECT_ID(N'dbo.LiveShopCharacter',N'SN') IS NULL
    EXEC(N'CREATE SYNONYM dbo.LiveShopCharacter FOR [$(GameDatabase)].dbo.ChaInfo');
IF OBJECT_ID(N'$(GameDatabase).dbo.ChaFriend',N'U') IS NULL
BEGIN RAISERROR('LiveShop requires the game ChaFriend table.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.LiveShopFriend',N'SN') IS NULL
    EXEC(N'CREATE SYNONYM dbo.LiveShopFriend FOR [$(GameDatabase)].dbo.ChaFriend');
IF EXISTS(SELECT 1 FROM sys.synonyms WHERE schema_id=SCHEMA_ID(N'dbo') AND name=N'LiveShopUser'
    AND (PARSENAME(base_object_name,4) IS NOT NULL OR ISNULL(PARSENAME(base_object_name,3),N'')<>N'$(UserDatabase)'
      OR ISNULL(PARSENAME(base_object_name,2),N'')<>N'dbo' OR ISNULL(PARSENAME(base_object_name,1),N'')<>N'UserInfo'))
 OR EXISTS(SELECT 1 FROM sys.synonyms WHERE schema_id=SCHEMA_ID(N'dbo') AND name=N'LiveShopCharacter'
    AND (PARSENAME(base_object_name,4) IS NOT NULL OR ISNULL(PARSENAME(base_object_name,3),N'')<>N'$(GameDatabase)'
      OR ISNULL(PARSENAME(base_object_name,2),N'')<>N'dbo' OR ISNULL(PARSENAME(base_object_name,1),N'')<>N'ChaInfo'))
 OR EXISTS(SELECT 1 FROM sys.synonyms WHERE schema_id=SCHEMA_ID(N'dbo') AND name=N'LiveShopFriend'
    AND (PARSENAME(base_object_name,4) IS NOT NULL OR ISNULL(PARSENAME(base_object_name,3),N'')<>N'$(GameDatabase)'
      OR ISNULL(PARSENAME(base_object_name,2),N'')<>N'dbo' OR ISNULL(PARSENAME(base_object_name,1),N'')<>N'ChaFriend'))
BEGIN RAISERROR('Existing LiveShop synonyms target different catalogs; review manually.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.LiveShopOrder',N'U') IS NULL
CREATE TABLE dbo.LiveShopOrder
(
    OrderID uniqueidentifier NOT NULL PRIMARY KEY,
    BuyerUser int NOT NULL, BuyerCharacter int NOT NULL,
    RecipientUser int NOT NULL, RecipientCharacter int NOT NULL,
    RecipientName varchar(33) NOT NULL, RecipientAccount varchar(20) NOT NULL,
    Gift bit NOT NULL, State tinyint NOT NULL DEFAULT(0),
    TopupCost int NOT NULL, OnlineCost int NOT NULL, Units int NOT NULL,
    CreatedAt datetime NOT NULL DEFAULT(GETUTCDATE()),
    ExpiresAt datetime NOT NULL, CommittedAt datetime NULL,
    CONSTRAINT CK_LiveShopOrder CHECK(State IN(0,1) AND TopupCost>=0 AND OnlineCost>=0 AND Units BETWEEN 1 AND 10 AND (Gift=0 OR OnlineCost=0))
);
IF OBJECT_ID(N'dbo.LiveShopOrderLine',N'U') IS NULL
CREATE TABLE dbo.LiveShopOrderLine
(
    OrderID uniqueidentifier NOT NULL, CatalogID int NOT NULL,
    ProductNum int NOT NULL, ItemMain int NOT NULL, ItemSub int NOT NULL,
    Wallet int NOT NULL, UnitPrice int NOT NULL, Quantity int NOT NULL,
    PRIMARY KEY(OrderID,CatalogID),
    CONSTRAINT FK_LiveShopOrderLine FOREIGN KEY(OrderID) REFERENCES dbo.LiveShopOrder(OrderID),
    CONSTRAINT CK_LiveShopOrderLine CHECK(Wallet IN(1,2) AND UnitPrice>=0 AND Quantity BETWEEN 1 AND 10)
);
IF OBJECT_ID(N'dbo.LiveShopDelivery',N'U') IS NULL
CREATE TABLE dbo.LiveShopDelivery
(
    OrderID uniqueidentifier NOT NULL,
    PurKey bigint NOT NULL PRIMARY KEY
);
IF OBJECT_ID(N'dbo.LiveShopOnlineClock',N'U') IS NULL
CREATE TABLE dbo.LiveShopOnlineClock(UserNum int NOT NULL PRIMARY KEY,LastEarnAt datetime NOT NULL);
IF OBJECT_ID(N'dbo.LiveShopOnlineAward',N'U') IS NULL
CREATE TABLE dbo.LiveShopOnlineAward(Receipt uniqueidentifier NOT NULL PRIMARY KEY,UserNum int NOT NULL,Points int NOT NULL,CreatedAt datetime NOT NULL DEFAULT(GETUTCDATE()));
GO
IF OBJECT_ID(N'dbo.LiveShop_Response',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_Response AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_Response @Result int,@User int,@Cash int=0,@Online int=0,@Units int=0,@Gift bit=0,@Recipient varchar(33)=''
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @a int,@b int; SET @a=0; SET @b=0;
    SELECT @a=CASE WHEN UserPoint>=0 THEN UserPoint ELSE 0 END,@b=CASE WHEN UserPoint2>=0 THEN UserPoint2 ELSE 0 END FROM dbo.LiveShopUser WHERE UserNum=@User;
    SELECT @Result Result,@a Topup,@b Online,@Cash TopupCost,@Online OnlineCost,@Units Units,CONVERT(int,@Gift) Gift,@Recipient Recipient;
END;
GO
IF OBJECT_ID(N'dbo.LiveShop_Catalog',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_Catalog AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_Catalog @User int,@Character int
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WHERE ChaNum=@Character AND UserNum=@User AND ChaDeleted=0 AND ChaOnline=1)
    BEGIN EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
    -- Fail instead of silently showing a truncated catalog.
    IF (SELECT COUNT(*) FROM dbo.GameItemShop WHERE IsSale=1)>1000 BEGIN EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
    EXEC dbo.LiveShop_Response 0,@User;
    SELECT g.idx,g.ProductNum,g.ItemMain,g.ItemSub,g.ItemCategory,g.ItemStock,g.ItemMoney,g.ShopType
    FROM dbo.GameItemShop g INNER JOIN dbo.ShopItemMap m ON m.ProductNum=g.ProductNum AND m.ItemMain=g.ItemMain AND m.ItemSub=g.ItemSub
    WHERE g.IsSale=1 AND g.idx>0 AND g.ProductNum>0 AND g.ItemMain BETWEEN 0 AND 65535 AND g.ItemSub BETWEEN 0 AND 65535
      AND g.ItemCategory BETWEEN 0 AND 5 AND g.ItemStock>=0 AND g.ItemMoney>=0 AND g.ShopType IN(1,2)
    ORDER BY g.idx;
END;
GO
IF OBJECT_ID(N'dbo.LiveShop_Quote',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_Quote AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_Quote
    @OrderText varchar(36),@User int,@Character int,@RecipientUser int,@RecipientCharacter int,@Gift int,
    @BuyerAccount varchar(20),@Recipient varchar(33),@CartText varchar(1023)
AS
BEGIN
    SET NOCOUNT ON; SET XACT_ABORT ON;
    DECLARE @Order uniqueidentifier,@Xml xml;
    BEGIN TRY
        SET @Order=CONVERT(uniqueidentifier,@OrderText);
        SET @Xml=CONVERT(xml,@CartText);
    END TRY
    BEGIN CATCH
        EXEC dbo.LiveShop_Response 1,@User; RETURN;
    END CATCH;
    IF @Order IS NULL OR @Xml IS NULL OR @Gift NOT IN(0,1) OR @User<=0 OR @Character<=0
    BEGIN EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
    -- Fail closed until login admission and the offline gift transaction share
    -- a durable concurrency gate. Never debit a potentially online recipient.
    IF @Gift=1 BEGIN EXEC dbo.LiveShop_Response 12,@User; RETURN; END;
    DECLARE @Cart TABLE(CatalogID int NOT NULL PRIMARY KEY,Quantity int NOT NULL);
    BEGIN TRY
        INSERT @Cart SELECT n.value('@id','int'),n.value('@qty','int') FROM @Xml.nodes('/cart/line') x(n);
        IF @Xml.value('count(/cart)','int')<>1 OR @Xml.value('count(/cart/*)','int')<>@Xml.value('count(/cart/line)','int')
          OR (SELECT COUNT(*) FROM @Cart) NOT BETWEEN 1 AND 10 OR (SELECT SUM(Quantity) FROM @Cart) NOT BETWEEN 1 AND 10
          OR EXISTS(SELECT 1 FROM @Cart WHERE CatalogID<=0 OR Quantity NOT BETWEEN 1 AND 10)
        BEGIN EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
        BEGIN TRANSACTION;
        IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopUser WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@User AND CONVERT(varbinary(20),UserID)=CONVERT(varbinary(20),@BuyerAccount))
          OR NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WITH(HOLDLOCK) WHERE ChaNum=@Character AND UserNum=@User AND ChaDeleted=0 AND ChaOnline=1)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
        IF @Gift=0 AND (@RecipientUser<>@User OR @RecipientCharacter<>@Character)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
        IF @Gift=1
        BEGIN
            IF @RecipientUser<>0 OR NOT EXISTS(SELECT 1 FROM dbo.LiveShopFriend WITH(HOLDLOCK) WHERE ChaP=@Character AND ChaS=@RecipientCharacter AND ChaFlag=1)
            BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
            SELECT @RecipientUser=UserNum FROM dbo.LiveShopCharacter WITH(UPDLOCK,HOLDLOCK)
                WHERE ChaNum=@RecipientCharacter AND ChaDeleted=0 AND ChaOnline=0;
            IF @RecipientUser IS NULL OR @RecipientUser<=0 OR @RecipientUser=@User
            BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
        END;
        DECLARE @Name varchar(33),@Account varchar(20);
        SELECT @Name=c.ChaName,@Account=u.UserID FROM dbo.LiveShopCharacter c WITH(HOLDLOCK) INNER JOIN dbo.LiveShopUser u ON u.UserNum=c.UserNum
        WHERE c.ChaNum=@RecipientCharacter AND c.UserNum=@RecipientUser AND c.ChaDeleted=0 AND c.ChaOnline=CASE WHEN @Gift=1 THEN 0 ELSE 1 END;
        IF @Name IS NULL OR @Account IS NULL OR CONVERT(varbinary(33),@Name)<>CONVERT(varbinary(33),@Recipient)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
        IF EXISTS(SELECT 1 FROM @Cart c LEFT JOIN dbo.GameItemShop g WITH(UPDLOCK,HOLDLOCK) ON g.idx=c.CatalogID
            LEFT JOIN dbo.ShopItemMap m WITH(HOLDLOCK) ON m.ProductNum=g.ProductNum AND m.ItemMain=g.ItemMain AND m.ItemSub=g.ItemSub
            WHERE g.idx IS NULL OR ISNULL(g.IsSale,0)<>1 OR g.ProductNum<=0 OR m.ProductNum IS NULL OR g.ItemMain NOT BETWEEN 0 AND 65535 OR g.ItemSub NOT BETWEEN 0 AND 65535 OR g.ShopType NOT IN(1,2) OR g.ItemMoney<0 OR g.ItemStock<c.Quantity)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 5,@User; RETURN; END;
        IF @Gift=1 AND EXISTS(SELECT 1 FROM @Cart c JOIN dbo.GameItemShop g ON g.idx=c.CatalogID WHERE g.ShopType<>1)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 4,@User; RETURN; END;
        DECLARE @Cash bigint,@Online bigint,@Units int; SET @Cash=0; SET @Online=0;
        SELECT @Cash=SUM(CASE WHEN g.ShopType=1 THEN CONVERT(bigint,g.ItemMoney)*c.Quantity ELSE 0 END),
          @Online=SUM(CASE WHEN g.ShopType=2 THEN CONVERT(bigint,g.ItemMoney)*c.Quantity ELSE 0 END),@Units=SUM(c.Quantity)
        FROM @Cart c JOIN dbo.GameItemShop g ON g.idx=c.CatalogID;
        IF @Cash>2147483647 OR @Online>2147483647
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
        INSERT dbo.LiveShopOrder(OrderID,BuyerUser,BuyerCharacter,RecipientUser,RecipientCharacter,RecipientName,RecipientAccount,Gift,TopupCost,OnlineCost,Units,ExpiresAt)
        VALUES(@Order,@User,@Character,@RecipientUser,@RecipientCharacter,@Name,@Account,@Gift,@Cash,@Online,@Units,DATEADD(second,120,GETUTCDATE()));
        INSERT dbo.LiveShopOrderLine(OrderID,CatalogID,ProductNum,ItemMain,ItemSub,Wallet,UnitPrice,Quantity)
        SELECT @Order,g.idx,g.ProductNum,g.ItemMain,g.ItemSub,g.ShopType,g.ItemMoney,c.Quantity FROM @Cart c JOIN dbo.GameItemShop g ON g.idx=c.CatalogID;
        COMMIT;
        EXEC dbo.LiveShop_Response 0,@User,@Cash,@Online,@Units,@Gift,@Name;
        -- The Agent validates these authoritative snapshot IDs against its
        -- actually loaded item.isf before it exposes the payable quote.
        SELECT CatalogID,ProductNum,ItemMain,ItemSub FROM dbo.LiveShopOrderLine WHERE OrderID=@Order ORDER BY CatalogID;
    END TRY
    BEGIN CATCH
        IF @@TRANCOUNT>0 ROLLBACK;
        EXEC dbo.LiveShop_Response 2,@User;
    END CATCH;
END;
GO
IF OBJECT_ID(N'dbo.LiveShop_Commit',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_Commit AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_Commit @OrderText varchar(36),@User int,@Character int,@ConfirmedName varchar(33),@RecipientOnline int
AS
BEGIN
    SET NOCOUNT ON; SET XACT_ABORT ON;
    DECLARE @Order uniqueidentifier;
    BEGIN TRY
        SET @Order=CONVERT(uniqueidentifier,@OrderText);
    END TRY
    BEGIN CATCH
        EXEC dbo.LiveShop_Response 1,@User; RETURN;
    END CATCH;
    IF @Order IS NULL BEGIN EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
    BEGIN TRY
        BEGIN TRANSACTION;
        DECLARE @State int,@Gift bit,@Cash int,@Online int,@Units int,@Receiver int,@ReceiverChar int,@Name varchar(33),@Account varchar(20),@Expiry datetime;
        SELECT @State=State,@Gift=Gift,@Cash=TopupCost,@Online=OnlineCost,@Units=Units,@Receiver=RecipientUser,@ReceiverChar=RecipientCharacter,@Name=RecipientName,@Account=RecipientAccount,@Expiry=ExpiresAt
        FROM dbo.LiveShopOrder WITH(UPDLOCK,HOLDLOCK) WHERE OrderID=@Order AND BuyerUser=@User AND BuyerCharacter=@Character;
        IF @State IS NULL BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
        IF CONVERT(varbinary(33),@ConfirmedName)<>CONVERT(varbinary(33),@Name)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 10,@User; RETURN; END;
        -- This branch precedes expiry/online/stock/balance checks: an uncertain
        -- response can safely be retried without paying or delivering twice.
        IF @State=1 BEGIN COMMIT; EXEC dbo.LiveShop_Response 0,@User,@Cash,@Online,@Units,@Gift,@Name; RETURN; END;
        -- Existing receipts remain retrievable, but old uncommitted gift quotes
        -- cannot debit while offline recipient synchronization is incomplete.
        IF @Gift=1 BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 12,@User; RETURN; END;
        IF @Expiry<GETUTCDATE() BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 8,@User; RETURN; END;
        IF @RecipientOnline<>1 OR NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WITH(UPDLOCK,HOLDLOCK)
            WHERE ChaNum=@ReceiverChar AND UserNum=@Receiver AND ChaDeleted=0 AND ChaOnline=CASE WHEN @Gift=1 THEN 0 ELSE 1 END AND CONVERT(varbinary(33),ChaName)=CONVERT(varbinary(33),@Name))
          OR (@Gift=1 AND NOT EXISTS(SELECT 1 FROM dbo.LiveShopFriend WITH(HOLDLOCK) WHERE ChaP=@Character AND ChaS=@ReceiverChar AND ChaFlag=1))
          OR NOT EXISTS(SELECT 1 FROM dbo.LiveShopUser WHERE UserNum=@Receiver AND CONVERT(varbinary(20),UserID)=CONVERT(varbinary(20),@Account))
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
        IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WITH(HOLDLOCK) WHERE ChaNum=@Character AND UserNum=@User AND ChaDeleted=0 AND ChaOnline=1)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
        IF @Gift=1 AND (@Online<>0 OR EXISTS(SELECT 1 FROM dbo.LiveShopOrderLine WHERE OrderID=@Order AND Wallet<>1))
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 4,@User; RETURN; END;
        IF EXISTS(SELECT 1 FROM dbo.LiveShopOrderLine l LEFT JOIN dbo.GameItemShop g WITH(UPDLOCK,HOLDLOCK) ON g.idx=l.CatalogID
            LEFT JOIN dbo.ShopItemMap m WITH(HOLDLOCK) ON m.ProductNum=l.ProductNum AND m.ItemMain=l.ItemMain AND m.ItemSub=l.ItemSub
            WHERE l.OrderID=@Order AND (g.idx IS NULL OR ISNULL(g.IsSale,0)<>1 OR m.ProductNum IS NULL OR g.ProductNum<>l.ProductNum OR g.ItemMain<>l.ItemMain OR g.ItemSub<>l.ItemSub OR g.ShopType<>l.Wallet OR g.ItemMoney<>l.UnitPrice))
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 7,@User; RETURN; END;
        IF EXISTS(SELECT 1 FROM dbo.LiveShopOrderLine l JOIN dbo.GameItemShop g WITH(UPDLOCK,HOLDLOCK) ON g.idx=l.CatalogID WHERE l.OrderID=@Order AND g.ItemStock<l.Quantity)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 5,@User; RETURN; END;
        UPDATE dbo.LiveShopUser WITH(UPDLOCK) SET UserPoint=UserPoint-@Cash,UserPoint2=UserPoint2-@Online
        WHERE UserNum=@User AND UserPoint>=@Cash AND UserPoint2>=@Online;
        IF @@ROWCOUNT<>1 BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 6,@User; RETURN; END;
        UPDATE g SET ItemStock=g.ItemStock-l.Quantity FROM dbo.GameItemShop g JOIN dbo.LiveShopOrderLine l ON l.CatalogID=g.idx WHERE l.OrderID=@Order;
        DECLARE @n int; SET @n=1;
        WHILE @n<=10
        BEGIN
            INSERT dbo.ShopPurchase(UserUID,ProductNum,PurPrice,PurFlag,PurDate,ItemMain,ItemSub,XD_PurPack,XD_PurPackCode,XD_Deleted)
            OUTPUT @Order,inserted.PurKey INTO dbo.LiveShopDelivery(OrderID,PurKey)
            SELECT @Account,l.ProductNum,l.UnitPrice,0,GETDATE(),l.ItemMain,l.ItemSub,'LS:'+CONVERT(varchar(36),@Order),'LIVE1',0
            FROM dbo.LiveShopOrderLine l WHERE l.OrderID=@Order AND l.Quantity>=@n;
            SET @n=@n+1;
        END;
        IF (SELECT COUNT(*) FROM dbo.LiveShopDelivery WHERE OrderID=@Order)<>@Units BEGIN RAISERROR('LiveShop delivery count mismatch.',16,1); RETURN; END;
        UPDATE dbo.LiveShopOrder SET State=1,CommittedAt=GETUTCDATE() WHERE OrderID=@Order;
        COMMIT;
        EXEC dbo.LiveShop_Response 0,@User,@Cash,@Online,@Units,@Gift,@Name;
    END TRY
    BEGIN CATCH
        IF @@TRANCOUNT>0 ROLLBACK;
        EXEC dbo.LiveShop_Response 2,@User;
    END CATCH;
END;
GO
IF OBJECT_ID(N'dbo.LiveShop_AwardOnline',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.LiveShop_AwardOnline AS RETURN');
GO
ALTER PROCEDURE dbo.LiveShop_AwardOnline @ReceiptText varchar(36),@User int,@Character int,@Seconds int,@Points int
AS
BEGIN
    SET NOCOUNT ON; SET XACT_ABORT ON;
    DECLARE @Receipt uniqueidentifier,@Now datetime;
    SET @Now=GETUTCDATE();
    BEGIN TRY
        SET @Receipt=CONVERT(uniqueidentifier,@ReceiptText);
    END TRY
    BEGIN CATCH
        EXEC dbo.LiveShop_Response 1,@User; RETURN;
    END CATCH;
    IF @Receipt IS NULL OR @Seconds NOT BETWEEN 30 AND 3600 OR @Points NOT BETWEEN 1 AND 100
    BEGIN EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
    BEGIN TRY
        BEGIN TRANSACTION;
        -- Serialize each account even if it changes characters/Agent sessions.
        IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopUser WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@User)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
        IF EXISTS(SELECT 1 FROM dbo.LiveShopOnlineAward WHERE Receipt=@Receipt AND UserNum=@User)
        BEGIN COMMIT; EXEC dbo.LiveShop_Response 0,@User; RETURN; END;
        IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WITH(HOLDLOCK) WHERE ChaNum=@Character AND UserNum=@User AND ChaDeleted=0 AND ChaOnline=1)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
        IF EXISTS(SELECT 1 FROM dbo.LiveShopOnlineClock WHERE UserNum=@User AND DATEADD(second,@Seconds,LastEarnAt)>@Now)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 9,@User; RETURN; END;
        UPDATE dbo.LiveShopUser SET UserPoint2=UserPoint2+@Points WHERE UserNum=@User AND UserPoint2 BETWEEN 0 AND 2147483647-@Points;
        IF @@ROWCOUNT<>1 BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 6,@User; RETURN; END;
        UPDATE dbo.LiveShopOnlineClock SET LastEarnAt=DATEADD(second,@Seconds,LastEarnAt) WHERE UserNum=@User;
        IF @@ROWCOUNT=0 INSERT dbo.LiveShopOnlineClock VALUES(@User,@Now);
        INSERT dbo.LiveShopOnlineAward(Receipt,UserNum,Points) VALUES(@Receipt,@User,@Points);
        COMMIT;
        EXEC dbo.LiveShop_Response 0,@User;
    END TRY
    BEGIN CATCH
        IF @@TRANCOUNT>0 ROLLBACK;
        EXEC dbo.LiveShop_Response 2,@User;
    END CATCH;
END;
GO
