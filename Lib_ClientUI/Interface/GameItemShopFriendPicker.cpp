#include "StdAfx.h"
#include "./GameItemShopFriendPicker.h"
#include "./BasicTextBox.h"
#include "./BasicTextButton.h"
#include "./BasicLineBox.h"
#include "./UITextControl.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/GUInterface/UIKeyCheck.h"
#include "../../Lib_Engine/DxCommon/DxInputDevice.h"
#include "../../Lib_Client/G-Logic/GLFriendClient.h"
#include <algorithm>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CGameItemShopFriendPicker::CGameItemShopFriendPicker()
    :m_page(0),m_selectedID(0),m_event(EVENT_NONE),m_dirty(true),m_ignoreOpeningInput(false),m_loadingSeconds(0),
    m_summary(NULL),m_pageText(NULL),m_selectionText(NULL),m_prev(NULL),m_next(NULL),m_select(NULL)
{
    for(int i=0;i<ROW_COUNT;++i)
    {m_rows[i]=NULL;m_selectedImages[i]=NULL;m_rowNames[i]=NULL;m_rowStates[i]=NULL;}
}
CGameItemShopFriendPicker::~CGameItemShopFriendPicker() {}

CBasicTextButton* CGameItemShopFriendPicker::Button(const char* anchor,const char* text,UIGUID id)
{
    CBasicTextButton* button=new CBasicTextButton;
    button->CreateSub(this,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE,id);
    button->CreateBaseButton(anchor,CBasicTextButton::SIZE22,CBasicButton::CLICK_FLIP,text);
    RegisterControl(button);
    return button;
}

void CGameItemShopFriendPicker::CreateSubControl()
{
    CreateBaseWindowBlack("LIVE_SHOP_FRIEND_PICKER","\xE0\xC5\xD7\xCD\xA1\xE0\xBE\xD7\xE8\xCD\xB9\xE0\xBE\xD7\xE8\xCD\xCA\xE8\xA7\xA2\xCD\xA7\xA2\xC7\xD1\xAD");
    // The existing black UI tile has partial alpha. Stacking it keeps the
    // scene/HUD behind the picker from washing out the recipient names.
    for(int i=0;i<3;++i)
    {
        CUIControl* back=new CUIControl;
        back->CreateSub(this,"LIVE_SHOP_FRIEND_PANEL_BACK");
        back->SetNoMessage(TRUE);RegisterControl(back);
    }
    CD3DFontPar* font=DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);
    m_summary=new CBasicTextBox;m_summary->CreateSub(this,"LIVE_SHOP_FRIEND_SUMMARY");m_summary->SetFont(font);m_summary->SetNoMessage(TRUE);RegisterControl(m_summary);
    CBasicTextBox* heading=new CBasicTextBox;heading->CreateSub(this,"LIVE_SHOP_FRIEND_COL_NAME");heading->SetFont(font);heading->SetText("\xAA\xD7\xE8\xCD\xB5\xD1\xC7\xC5\xD0\xA4\xC3",NS_UITEXTCOLOR::LIGHTSKYBLUE);heading->SetNoMessage(TRUE);RegisterControl(heading);
    heading=new CBasicTextBox;heading->CreateSub(this,"LIVE_SHOP_FRIEND_COL_STATUS");heading->SetFont(font);heading->SetText("\xCA\xB6\xD2\xB9\xD0",NS_UITEXTCOLOR::LIGHTSKYBLUE);heading->SetNoMessage(TRUE);RegisterControl(heading);
    CBasicLineBox* list=new CBasicLineBox;list->CreateSub(this,"BASIC_LINE_BOX_EDIT",UI_FLAG_XSIZE|UI_FLAG_YSIZE);list->CreateBaseBoxEditBox("LIVE_SHOP_FRIEND_LIST_BACK");list->SetNoMessage(TRUE);RegisterControl(list);
    for(int i=0;i<ROW_COUNT;++i)
    {
        char anchor[48]={0};sprintf_s(anchor,"LIVE_SHOP_FRIEND_ROW_%02d",i);
        m_rows[i]=new CUIGroup;m_rows[i]->CreateSub(this,anchor,UI_FLAG_DEFAULT,FRIEND_ROW_0+i);
        CUIControl* back=new CUIControl;back->CreateSub(m_rows[i],"LIVE_SHOP_FRIEND_ROW_BACK");back->SetNoMessage(TRUE);m_rows[i]->RegisterControl(back);
        m_selectedImages[i]=new CUIControl;m_selectedImages[i]->CreateSub(m_rows[i],"LIVE_SHOP_FRIEND_ROW_SELECTED");m_selectedImages[i]->SetDiffuse(D3DCOLOR_ARGB(95,36,125,150));m_selectedImages[i]->SetNoMessage(TRUE);m_selectedImages[i]->SetVisibleSingle(FALSE);m_rows[i]->RegisterControl(m_selectedImages[i]);
        CUIControl* dot=new CUIControl;dot->CreateSub(m_rows[i],"LIVE_SHOP_FRIEND_ROW_DOT");dot->SetDiffuse(NS_UITEXTCOLOR::BRIGHTGREEN);dot->SetNoMessage(TRUE);m_rows[i]->RegisterControl(dot);
        m_rowNames[i]=new CBasicTextBox;m_rowNames[i]->CreateSub(m_rows[i],"LIVE_SHOP_FRIEND_ROW_NAME");m_rowNames[i]->SetFont(font);m_rowNames[i]->SetNoMessage(TRUE);m_rows[i]->RegisterControl(m_rowNames[i]);
        m_rowStates[i]=new CBasicTextBox;m_rowStates[i]->CreateSub(m_rows[i],"LIVE_SHOP_FRIEND_ROW_STATUS");m_rowStates[i]->SetFont(font);m_rowStates[i]->SetText("\xCD\xCD\xB9\xE4\xC5\xB9\xEC",NS_UITEXTCOLOR::BRIGHTGREEN);m_rowStates[i]->SetNoMessage(TRUE);m_rows[i]->RegisterControl(m_rowStates[i]);
        RegisterControl(m_rows[i]);
    }
    m_pageText=new CBasicTextBox;m_pageText->CreateSub(this,"LIVE_SHOP_FRIEND_PAGE");m_pageText->SetFont(font);m_pageText->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);m_pageText->SetNoMessage(TRUE);RegisterControl(m_pageText);
    m_selectionText=new CBasicTextBox;m_selectionText->CreateSub(this,"LIVE_SHOP_FRIEND_SELECTED_TEXT");m_selectionText->SetFont(font);m_selectionText->SetNoMessage(TRUE);RegisterControl(m_selectionText);
    m_prev=Button("LIVE_SHOP_FRIEND_PREV","\x3C\x20\xA1\xE8\xCD\xB9\xCB\xB9\xE9\xD2",FRIEND_PREV);
    m_next=Button("LIVE_SHOP_FRIEND_NEXT","\xB6\xD1\xB4\xE4\xBB\x20\x3E",FRIEND_NEXT);
    m_select=Button("LIVE_SHOP_FRIEND_SELECT","\xE0\xC5\xD7\xCD\xA1\xBC\xD9\xE9\xC3\xD1\xBA",FRIEND_SELECT);
    Button("LIVE_SHOP_FRIEND_REFRESH","\xC3\xD5\xE0\xBF\xC3\xAA",FRIEND_REFRESH);
    Button("LIVE_SHOP_FRIEND_CANCEL","\xC2\xA1\xE0\xC5\xD4\xA1",FRIEND_CANCEL);
    SetVisibleSingle(FALSE);
}

void CGameItemShopFriendPicker::Open()
{
    m_event=EVENT_NONE;m_result.Empty();m_notice.Empty();m_selectedName.Empty();m_selectedID=0;m_page=0;m_loadingSeconds=2.0f;m_dirty=true;m_ignoreOpeningInput=true;
    SetVisibleSingle(TRUE);ResetExclusiveControl();ClampToParent(true);
    GLFriendClient::GetInstance().RefreshFriendList();
    RefreshRows();PaintRows();
}
void CGameItemShopFriendPicker::Close()
{
    m_event=EVENT_NONE;m_result.Empty();m_notice.Empty();m_selectedName.Empty();m_selectedID=0;m_dirty=true;m_ignoreOpeningInput=false;
    ResetExclusiveControl();SetVisibleSingle(FALSE);
}
CGameItemShopFriendPicker::Event CGameItemShopFriendPicker::ConsumeEvent(CString& recipient)
{
    const Event event=m_event;recipient=event==EVENT_SELECTED?m_result:CString();
    m_event=EVENT_NONE;m_result.Empty();return event;
}
void CGameItemShopFriendPicker::Cancel()
{
    Close();m_event=EVENT_CANCELLED;
}

void CGameItemShopFriendPicker::RefreshRows()
{
    std::vector<CString> names;
    GLFriendClient::FRIENDMAP& friends=GLFriendClient::GetInstance().GetFriend();
    for(GLFriendClient::FRIENDMAP_ITER i=friends.begin();i!=friends.end();++i)
        if(i->second.IsVALID() && i->second.bONLINE && i->second.nCharID>0 && i->second.szCharName[0])
            names.push_back(i->second.szCharName);
    if(names!=m_names){m_names.swap(names);m_dirty=true;}
    const size_t last=m_names.empty()?0:(m_names.size()-1)/ROW_COUNT;
    if(m_page>last){m_page=last;m_dirty=true;}
    SFRIEND* selected=m_selectedName.IsEmpty()?NULL:GLFriendClient::GetInstance().GetFriend(m_selectedName.GetString());
    if(!m_selectedName.IsEmpty() && (std::find(m_names.begin(),m_names.end(),m_selectedName)==m_names.end() || !selected || selected->nCharID!=m_selectedID))
    {m_selectedName.Empty();m_selectedID=0;m_notice="\xC3\xD2\xC2\xAA\xD7\xE8\xCD\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xCB\xC3\xD7\xCD\xBC\xD9\xE9\xC3\xD1\xBA\xCD\xCD\xBF\xE4\xC5\xB9\xEC\xE1\xC5\xE9\xC7\x0A\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xBC\xD9\xE9\xC3\xD1\xBA\xE3\xCB\xC1\xE8";m_dirty=true;}
}
void CGameItemShopFriendPicker::PaintRows()
{
    if(!m_dirty)return;
    CString text;
    if(m_names.empty()) text=m_loadingSeconds>0?"\xA1\xD3\xC5\xD1\xA7\xE2\xCB\xC5\xB4\xC3\xD2\xC2\xAA\xD7\xE8\xCD\xE0\xBE\xD7\xE8\xCD\xB9\xCD\xCD\xB9\xE4\xC5\xB9\xEC\x2E\x2E\x2E":"\xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xE0\xBE\xD7\xE8\xCD\xB9\xCD\xCD\xB9\xE4\xC5\xB9\xEC\xB7\xD5\xE8\xCA\xE8\xA7\xA2\xCD\xA7\xA2\xC7\xD1\xAD\xE4\xB4\xE9\x0A\xA1\xB4\xC3\xD5\xE0\xBF\xC3\xAA\xE0\xBE\xD7\xE8\xCD\xB5\xC3\xC7\xA8\xCA\xCD\xBA\xC3\xD2\xC2\xAA\xD7\xE8\xCD\xCD\xD5\xA1\xA4\xC3\xD1\xE9\xA7";
    else text.Format("\xE0\xBE\xD7\xE8\xCD\xB9\xCD\xCD\xB9\xE4\xC5\xB9\xEC\x20\x25\x75\x20\xA4\xB9\x0A\xE0\xC5\xD7\xCD\xA1\xAA\xD7\xE8\xCD\x20\xE1\xC5\xE9\xC7\xA1\xB4\xE0\xC5\xD7\xCD\xA1\xBC\xD9\xE9\xC3\xD1\xBA",static_cast<unsigned>(m_names.size()));
    if(m_summary)m_summary->SetText(text,NS_UITEXTCOLOR::WHITE);
    for(int i=0;i<ROW_COUNT;++i)
    {
        const size_t index=m_page*ROW_COUNT+i;const bool present=index<m_names.size();
        if(m_rows[i])m_rows[i]->SetVisibleSingle(present);
        if(m_rowNames[i])m_rowNames[i]->SetText(present?m_names[index]:CString(),NS_UITEXTCOLOR::WHITE);
        if(m_selectedImages[i])m_selectedImages[i]->SetVisibleSingle(present&&m_names[index]==m_selectedName);
    }
    text.Format("\xCB\xB9\xE9\xD2\x20\x25\x75\x20\x2F\x20\x25\x75",static_cast<unsigned>(m_page+1),static_cast<unsigned>(m_names.empty()?1:(m_names.size()+ROW_COUNT-1)/ROW_COUNT));
    if(m_pageText)m_pageText->SetText(text);
    if(m_prev)m_prev->SetVisibleSingle(m_names.size()>ROW_COUNT);
    if(m_next)m_next->SetVisibleSingle(m_names.size()>ROW_COUNT);
    if(!m_notice.IsEmpty())text=m_notice;
    else if(m_selectedName.IsEmpty())text="\xC2\xD1\xA7\xE4\xC1\xE8\xE4\xB4\xE9\xE0\xC5\xD7\xCD\xA1\xBC\xD9\xE9\xC3\xD1\xBA\x0A\xE0\xC5\xD7\xCD\xA1\xC3\xD2\xC2\xAA\xD7\xE8\xCD\xA8\xD2\xA1\xC3\xD2\xC2\xA1\xD2\xC3\xB4\xE9\xD2\xB9\xBA\xB9";
    else text.Format("\xBC\xD9\xE9\xC3\xD1\xBA\x3A\x20\x25\x73\x0A\xA1\xB4\xE0\xC5\xD7\xCD\xA1\xBC\xD9\xE9\xC3\xD1\xBA\xE0\xBE\xD7\xE8\xCD\xC2\xD7\xB9\xC2\xD1\xB9\xAA\xD7\xE8\xCD\xA1\xE8\xCD\xB9\xCA\xE8\xA7",m_selectedName.GetString());
    if(m_selectionText)m_selectionText->SetText(text,NS_UITEXTCOLOR::WHITE);
    if(m_select){m_select->ClearText();m_select->AddText("\xE0\xC5\xD7\xCD\xA1\xBC\xD9\xE9\xC3\xD1\xBA",m_selectedName.IsEmpty()?NS_UITEXTCOLOR::DARKGRAY:NS_UITEXTCOLOR::WHITE);}
    m_dirty=false;
}
void CGameItemShopFriendPicker::ConfirmSelection()
{
    if(m_selectedName.IsEmpty())return;
    SFRIEND* current=GLFriendClient::GetInstance().GetFriend(m_selectedName.GetString());
    if(!current || !current->IsVALID() || !current->bONLINE || current->nCharID<=0 || current->nCharID!=m_selectedID || !current->szCharName[0] || m_selectedName!=current->szCharName)
    {
        m_selectedName.Empty();m_selectedID=0;m_notice="\xC3\xD2\xC2\xAA\xD7\xE8\xCD\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xCB\xC3\xD7\xCD\xBC\xD9\xE9\xC3\xD1\xBA\xCD\xCD\xBF\xE4\xC5\xB9\xEC\xE1\xC5\xE9\xC7\x0A\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xBC\xD9\xE9\xC3\xD1\xBA\xE3\xCB\xC1\xE8";m_dirty=true;
        GLFriendClient::GetInstance().RefreshFriendList();RefreshRows();PaintRows();return;
    }
    const CString selected=current->szCharName;
    // Hide without clearing the result before the parent consumes this event.
    ResetExclusiveControl();SetVisibleSingle(FALSE);m_result=selected;m_event=EVENT_SELECTED;
}
void CGameItemShopFriendPicker::ClampToParent(bool center)
{
    CUIControl* parent=GetParent();if(!parent)return;
    const UIRECT bounds=parent->GetGlobalPos(),own=GetGlobalPos();
    const float width=GetLocalPos().sizeX,height=GetLocalPos().sizeY;
    const float maxX=(std::max)(bounds.left,bounds.right-width),maxY=(std::max)(bounds.top,bounds.bottom-height);
    float x=center?bounds.left+(bounds.sizeX-width)*0.5f:own.left;
    float y=center?bounds.top+(bounds.sizeY-height)*0.5f:own.top;
    x=(std::max)(bounds.left,(std::min)(x,maxX));y=(std::max)(bounds.top,(std::min)(y,maxY));
    SetLocalPos(UIRECT(x-bounds.left,y-bounds.top,width,height));
    if(center||x!=own.left||y!=own.top||own.sizeX!=width||own.sizeY!=height)SetGlobalPos(UIRECT(x,y,width,height));
}
void CGameItemShopFriendPicker::Update(int x,int y,BYTE LB,BYTE MB,BYTE RB,int scroll,float elapsed,BOOL first)
{
    if(!IsVisible())return;
    // Open may happen earlier in the parent's current child iteration. Never
    // reuse that same click for a row or action in the newly visible picker.
    if(m_ignoreOpeningInput){m_ignoreOpeningInput=false;RefreshRows();PaintRows();return;}
    // A foreign modal/focused group owns input while first is false.
    if(!first){ResetExclusiveControl();RefreshRows();PaintRows();return;}
    if(UIKeyCheck::GetInstance()->Check(DIK_ESCAPE,DXKEY_DOWN)){Cancel();return;}
    const bool loading=m_loadingSeconds>0;
    if(elapsed>0)m_loadingSeconds=(std::max)(0.0f,m_loadingSeconds-elapsed);
    if(loading!=(m_loadingSeconds>0))m_dirty=true;
    // Synchronize before child hit-testing, including online/offline changes.
    RefreshRows();PaintRows();
    CUIWindowEx::Update(x,y,LB,MB,RB,scroll,elapsed,first);
    if(IsVisible())ClampToParent(false);
}
void CGameItemShopFriendPicker::TranslateUIMessage(UIGUID id,DWORD message)
{
    // A child window is not a global InnerInterface group. Its close button
    // must hide this picker, never HideGroup(child ID) via CUIWindowEx.
    CUIWindow::TranslateUIMessage(id,message);
    if(id==ET_CONTROL_BUTTON && CHECK_MOUSEIN_LBUPLIKE(message)){Cancel();return;}
    if(id>=FRIEND_ROW_0 && id<FRIEND_ROW_0+ROW_COUNT && CHECK_MOUSE_IN(message))
    {
        const size_t index=m_page*ROW_COUNT+(id-FRIEND_ROW_0);
        if(index>=m_names.size())return;
        SFRIEND* row=GLFriendClient::GetInstance().GetFriend(m_names[index].GetString());
        if(!row || !row->IsVALID() || !row->bONLINE || row->nCharID<=0)return;
        if(CHECK_LB_UP_LIKE(message))
        {m_selectedName=m_names[index];m_selectedID=row->nCharID;m_notice.Empty();m_dirty=true;PaintRows();}
        if(message&UIMSG_LB_DUP)
        {m_selectedName=m_names[index];m_selectedID=row->nCharID;m_notice.Empty();ConfirmSelection();}
        return;
    }
    if(!CHECK_MOUSEIN_LBUPLIKE(message))return;
    switch(id)
    {
    case FRIEND_PREV:if(m_page)--m_page;m_dirty=true;break;
    case FRIEND_NEXT:if((m_page+1)*ROW_COUNT<m_names.size())++m_page;m_dirty=true;break;
    case FRIEND_REFRESH:m_loadingSeconds=2.0f;m_notice.Empty();m_dirty=true;GLFriendClient::GetInstance().RefreshFriendList();RefreshRows();break;
    case FRIEND_SELECT:ConfirmSelection();return;
    case FRIEND_CANCEL:Cancel();return;
    }
    PaintRows();
}
