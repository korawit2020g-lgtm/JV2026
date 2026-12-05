-- Targeted SQL Server 2005-compatible online-friend gifting update.
-- Stop Login, Session, Agent and Field. Use the matching online-gift Server build.
-- Installs only Quote/Commit; keeps legacy gift queues, claims and paid receipts.
USE [$(ShopDatabase)];
GO
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
GO
IF OBJECT_ID(N'dbo.LiveShop_Quote',N'P') IS NULL OR OBJECT_ID(N'dbo.LiveShop_Commit',N'P') IS NULL
 OR OBJECT_ID(N'dbo.LiveShopBuyerSession',N'U') IS NULL OR COL_LENGTH(N'dbo.LiveShopOrder',N'SessionGeneration') IS NULL
 OR OBJECT_ID(N'dbo.LiveShopDelivery',N'U') IS NULL OR OBJECT_ID(N'dbo.ShopPurchase',N'U') IS NULL
 OR OBJECT_ID(N'dbo.LiveShopPresence',N'SN') IS NULL OR OBJECT_ID(N'dbo.LiveShopGateControl',N'SN') IS NULL
BEGIN RAISERROR('Install the current LiveShop v2 base, presence and gift migrations first.',16,1);RETURN;END;
GO
ALTER PROCEDURE dbo.LiveShop_Quote
    @OrderText varchar(36),@User int,@Character int,@RecipientUser int,@RecipientCharacter int,@Gift int,
    @BuyerAccount varchar(20),@Recipient varchar(33),@CartText varchar(1023),@SessionText varchar(36)=NULL
AS
BEGIN
    SET NOCOUNT ON; SET XACT_ABORT ON;
    DECLARE @Order uniqueidentifier,@Xml xml,@Session uniqueidentifier,@CurrentSession uniqueidentifier;
    BEGIN TRY
        SET @Order=CONVERT(uniqueidentifier,@OrderText);
        SET @Xml=CONVERT(xml,@CartText);
        SET @Session=CONVERT(uniqueidentifier,@SessionText);
    END TRY
    BEGIN CATCH
        EXEC dbo.LiveShop_Response 1,@User; RETURN;
    END CATCH;
    IF @Order IS NULL OR @Xml IS NULL OR @Gift NOT IN(0,1) OR @User<=0 OR @Character<=0
    BEGIN EXEC dbo.LiveShop_Response 1,@User; RETURN; END;

    DECLARE @Cart TABLE(CatalogID int NOT NULL PRIMARY KEY,Quantity int NOT NULL);
    BEGIN TRY
        INSERT @Cart SELECT n.value('@id','int'),n.value('@qty','int') FROM @Xml.nodes('/cart/line') x(n);
        IF @Xml.value('count(/cart)','int')<>1 OR @Xml.value('count(/cart/*)','int')<>@Xml.value('count(/cart/line)','int')
          OR (SELECT COUNT(*) FROM @Cart) NOT BETWEEN 1 AND 10 OR (SELECT SUM(Quantity) FROM @Cart) NOT BETWEEN 1 AND 10
          OR EXISTS(SELECT 1 FROM @Cart WHERE CatalogID<=0 OR Quantity NOT BETWEEN 1 AND 10)
        BEGIN EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
        BEGIN TRANSACTION;
        SELECT @CurrentSession=Generation FROM dbo.LiveShopBuyerSession WITH(UPDLOCK,HOLDLOCK) WHERE BuyerCharacter=@Character AND BuyerUser=@User;
        IF @Gift=1 AND (@Session IS NULL OR @CurrentSession IS NULL OR @Session<>@CurrentSession OR
           NOT EXISTS(SELECT 1 FROM dbo.LiveShopGateControl WHERE ControlID=1 AND Enabled=1 AND Version=2) OR
           NOT EXISTS(SELECT 1 FROM dbo.LiveShopPresence WHERE ChaNum=@Character AND UserNum=@User AND Role=1))
        BEGIN ROLLBACK;EXEC dbo.LiveShop_Response 12,@User;RETURN;END;

        IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopUser WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@User AND CONVERT(varbinary(20),UserID)=CONVERT(varbinary(20),@BuyerAccount))
          OR NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WITH(HOLDLOCK) WHERE ChaNum=@Character AND UserNum=@User AND ChaDeleted=0 AND ChaOnline=1)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
        IF @Gift=0 AND (@RecipientUser<>@User OR @RecipientCharacter<>@Character)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
        IF @Gift=1
        BEGIN
            IF @RecipientUser<>0 OR NOT EXISTS(SELECT 1 FROM dbo.LiveShopFriend WITH(HOLDLOCK) WHERE ChaP=@Character AND ChaS=@RecipientCharacter AND ChaFlag=1)
            BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
            SELECT @RecipientUser=c.UserNum FROM dbo.LiveShopCharacter c WITH(UPDLOCK,HOLDLOCK)
                WHERE ChaNum=@RecipientCharacter AND ChaDeleted=0 AND ChaOnline=1
                  AND EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@RecipientCharacter AND UserNum=c.UserNum AND Role=1)
                  AND EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@RecipientCharacter AND UserNum=c.UserNum AND Role=2);
            IF @RecipientUser IS NULL OR @RecipientUser<=0 OR @RecipientUser=@User
            BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 3,@User; RETURN; END;
        END;
        DECLARE @Name varchar(33),@Account varchar(20);
        SELECT @Name=c.ChaName,@Account=u.UserID FROM dbo.LiveShopCharacter c WITH(HOLDLOCK) INNER JOIN dbo.LiveShopUser u ON u.UserNum=c.UserNum
        WHERE c.ChaNum=@RecipientCharacter AND c.UserNum=@RecipientUser AND c.ChaDeleted=0 AND c.ChaOnline=1;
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
        INSERT dbo.LiveShopOrder(OrderID,BuyerUser,BuyerCharacter,RecipientUser,RecipientCharacter,RecipientName,RecipientAccount,Gift,TopupCost,OnlineCost,Units,ExpiresAt,SessionGeneration)
        VALUES(@Order,@User,@Character,@RecipientUser,@RecipientCharacter,@Name,@Account,@Gift,@Cash,@Online,@Units,DATEADD(second,120,GETUTCDATE()),@Session);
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
ALTER PROCEDURE dbo.LiveShop_Commit @OrderText varchar(36),@User int,@Character int,@ConfirmedName varchar(33),@RecipientOnline int,@SessionText varchar(36)=NULL
AS
BEGIN
    SET NOCOUNT ON; SET XACT_ABORT ON;
    DECLARE @Order uniqueidentifier,@Session uniqueidentifier,@CurrentSession uniqueidentifier,@OrderSession uniqueidentifier;
    BEGIN TRY
        SET @Order=CONVERT(uniqueidentifier,@OrderText);
        SET @Session=CONVERT(uniqueidentifier,@SessionText);
    END TRY
    BEGIN CATCH
        EXEC dbo.LiveShop_Response 1,@User; RETURN;
    END CATCH;
    IF @Order IS NULL BEGIN EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
    BEGIN TRY
        BEGIN TRANSACTION;
        SELECT @CurrentSession=Generation FROM dbo.LiveShopBuyerSession WITH(UPDLOCK,HOLDLOCK) WHERE BuyerCharacter=@Character AND BuyerUser=@User;
        DECLARE @State int,@Gift bit,@Cash int,@Online int,@Units int,@Receiver int,@ReceiverChar int,@Name varchar(33),@Account varchar(20),@Expiry datetime;
        SELECT @OrderSession=SessionGeneration,@State=State,@Gift=Gift,@Cash=TopupCost,@Online=OnlineCost,@Units=Units,@Receiver=RecipientUser,@ReceiverChar=RecipientCharacter,@Name=RecipientName,@Account=RecipientAccount,@Expiry=ExpiresAt
        FROM dbo.LiveShopOrder WITH(UPDLOCK,HOLDLOCK) WHERE OrderID=@Order AND BuyerUser=@User AND BuyerCharacter=@Character;
        IF @State IS NULL BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 1,@User; RETURN; END;
        IF @ConfirmedName IS NULL OR CONVERT(varbinary(33),@ConfirmedName)<>CONVERT(varbinary(33),@Name)
        BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 10,@User; RETURN; END;
        -- This branch precedes expiry/online/stock/balance checks: an uncertain
        -- response can safely be retried without paying or delivering twice.
        IF @State=1 BEGIN COMMIT; EXEC dbo.LiveShop_Response 0,@User,@Cash,@Online,@Units,@Gift,@Name; RETURN; END;
        IF @Gift=1 AND (@Session IS NULL OR @CurrentSession IS NULL OR @OrderSession IS NULL OR @Session<>@CurrentSession OR @Session<>@OrderSession OR
           NOT EXISTS(SELECT 1 FROM dbo.LiveShopGateControl WHERE ControlID=1 AND Enabled=1 AND Version=2) OR
           NOT EXISTS(SELECT 1 FROM dbo.LiveShopPresence WHERE ChaNum=@Character AND UserNum=@User AND Role=1))
        BEGIN ROLLBACK;EXEC dbo.LiveShop_Response 12,@User;RETURN;END;
        IF @Expiry<GETUTCDATE() BEGIN ROLLBACK; EXEC dbo.LiveShop_Response 8,@User; RETURN; END;
        IF ISNULL(@RecipientOnline,0)<>1 OR NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WITH(UPDLOCK,HOLDLOCK)
            WHERE ChaNum=@ReceiverChar AND UserNum=@Receiver AND ChaDeleted=0 AND ChaOnline=1 AND CONVERT(varbinary(33),ChaName)=CONVERT(varbinary(33),@Name))
          OR (@Gift=1 AND (@Receiver=@User OR
             NOT EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@ReceiverChar AND UserNum=@Receiver AND Role=1) OR
             NOT EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@ReceiverChar AND UserNum=@Receiver AND Role=2)))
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
        -- Deposit both self purchases and gifts in the account shop bank B.
        -- Never overwrite a live recipient's serialized inventory.
        DECLARE @n int;SET @n=1;
        WHILE @n<=10
        BEGIN
            INSERT dbo.ShopPurchase(UserUID,ProductNum,PurPrice,PurFlag,PurDate,ItemMain,ItemSub,XD_PurPack,XD_PurPackCode,XD_Deleted)
            OUTPUT @Order,inserted.PurKey INTO dbo.LiveShopDelivery(OrderID,PurKey)
            SELECT @Account,l.ProductNum,l.UnitPrice,0,GETDATE(),l.ItemMain,l.ItemSub,'LS:'+CONVERT(varchar(36),@Order),CASE WHEN @Gift=1 THEN 'LIVEGIFT' ELSE 'LIVE1' END,0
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
