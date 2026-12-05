#include "StdAfx.h"
#include "./HelpDataMan.h"
#include "../../Lib_Engine/Common/SerialFile.h"
#include "../../Lib_Client/G-Logic/GLogicData.h"
#include "../../Lib_Engine/G-Logic/GLogic.h"
#include "../../Lib_Engine/Common/StringUtils.h"
#include "../../Lib_Engine/Common/StringFile.h"
#include <afxdlgs.h>
#include <limits>
#include <memory>
#include <new>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

using std::string;

CHelpDataMan& CHelpDataMan::GetInstance()
{
	static CHelpDataMan Instance;
	return Instance;
}

const WORD SHELPNODE::VER = 0x0001;
const INT LEVEL = 3;

namespace
{
    // Version 1 was written by Win32: every string length and node count is
    // a DWORD, regardless of the native std::list::size_type on this build.
    const DWORD HelpMaxStringBytes = 1024 * 1024;
    const DWORD HelpMaxTotalBytes = 64 * 1024 * 1024;
    const DWORD HelpMaxNodes = 65536;
    const unsigned HelpMaxDepth = 64;

    struct HelpBudget
    {
        DWORD bytes;
        DWORD nodes;
        HelpBudget() : bytes(0), nodes(0) {}
    };

    bool HelpRead(basestream& stream, void* target, DWORD size, HelpBudget& budget)
    {
        if (!size || size > HelpMaxTotalBytes - budget.bytes) return false;
        const long before = stream.GetfTell();
        if (before < 0 || size > static_cast<DWORD>(LONG_MAX - before)) return false;
        // Some legacy memory streams return TRUE for a short read. The exact
        // position delta is required as well as the reported result.
        if (!stream.ReadBuffer(target, size) || stream.GetfTell() - before != static_cast<long>(size)) return false;
        budget.bytes += size;
        return true;
    }

    template<class T> bool HelpReadValue(basestream& stream, T& value, HelpBudget& budget)
    {
        value = 0;
        return HelpRead(stream, &value, static_cast<DWORD>(sizeof(value)), budget);
    }

    bool HelpReadString(basestream& stream, std::string& output, HelpBudget& budget)
    {
        DWORD length = 0;
        if (!HelpReadValue(stream, length, budget) || !length || length > HelpMaxStringBytes || length > HelpMaxTotalBytes - budget.bytes) return false;
        std::string value(length, '\0');
        if (!HelpRead(stream, &value[0], length, budget) || value[length - 1] != '\0' || value.find('\0') != length - 1) return false;
        value.resize(length - 1);
        output.swap(value);
        return true;
    }

    bool HelpReadNode(basestream& stream, SHELPNODE& node, HelpBudget& budget, unsigned depth)
    {
        if (depth >= HelpMaxDepth || budget.nodes >= HelpMaxNodes) return false;
        ++budget.nodes;
        if (!HelpReadString(stream, node.strTitle, budget) || !HelpReadString(stream, node.strContents, budget)) return false;
        DWORD count = 0;
        if (!HelpReadValue(stream, count, budget) || count > HelpMaxNodes - budget.nodes) return false;
        for (DWORD i = 0; i < count; ++i)
        {
            std::unique_ptr<SHELPNODE> child(new SHELPNODE);
            if (!HelpReadNode(stream, *child, budget, depth + 1)) return false;
            node.listSubNode.push_back(child.get());
            child.release();
        }
        return true;
    }

    bool HelpValidateString(const std::string& value, HelpBudget& budget)
    {
        if (value.size() >= HelpMaxStringBytes || value.find('\0') != std::string::npos) return false;
        const DWORD bytes = static_cast<DWORD>(value.size() + 1);
        if (bytes > HelpMaxTotalBytes - budget.bytes || sizeof(DWORD) > HelpMaxTotalBytes - budget.bytes - bytes) return false;
        budget.bytes += bytes + sizeof(DWORD);
        return true;
    }

    bool HelpValidateNode(const SHELPNODE* node, HelpBudget& budget, unsigned depth)
    {
        if (!node || depth >= HelpMaxDepth || budget.nodes >= HelpMaxNodes || node->listSubNode.size() > HelpMaxNodes - budget.nodes) return false;
        ++budget.nodes;
        if (!HelpValidateString(node->strTitle, budget) || !HelpValidateString(node->strContents, budget) || sizeof(DWORD) > HelpMaxTotalBytes - budget.bytes) return false;
        budget.bytes += sizeof(DWORD);
        for (HELPNODE_LIST_CITER it = node->listSubNode.begin(); it != node->listSubNode.end(); ++it)
            if (!HelpValidateNode(*it, budget, depth + 1)) return false;
        return true;
    }

    bool HelpWrite(CSerialFile& stream, const void* bytes, DWORD size)
    {
        const long before = stream.GetfTell();
        return before >= 0 && size <= static_cast<DWORD>(LONG_MAX - before) && stream.WriteBuffer(bytes, size) && stream.GetfTell() - before == static_cast<long>(size);
    }

    bool HelpWriteString(CSerialFile& stream, const std::string& value)
    {
        const DWORD length = static_cast<DWORD>(value.size() + 1);
        return HelpWrite(stream, &length, sizeof(length)) && HelpWrite(stream, value.c_str(), length);
    }

    bool HelpWriteNode(CSerialFile& stream, const SHELPNODE& node)
    {
        const DWORD count = static_cast<DWORD>(node.listSubNode.size());
        if (!HelpWriteString(stream, node.strTitle) || !HelpWriteString(stream, node.strContents) || !HelpWrite(stream, &count, sizeof(count))) return false;
        for (HELPNODE_LIST_CITER it = node.listSubNode.begin(); it != node.listSubNode.end(); ++it)
            if (!HelpWriteNode(stream, **it)) return false;
        return true;
    }
}

BOOL SHELPNODE::SaveFile ( CSerialFile& SFile )
{
    HelpBudget budget;
    return HelpValidateNode(this, budget, 0) && HelpWriteNode(SFile, *this);
}

BOOL SHELPNODE::LoadFile ( basestream& SFile )
{
    try
    {
        HelpBudget budget;
        SHELPNODE loaded;
        if (!HelpReadNode(SFile, loaded, budget, 0)) return FALSE;
        strTitle.swap(loaded.strTitle);
        strContents.swap(loaded.strContents);
        listSubNode.swap(loaded.listSubNode);
        return TRUE;
    }
    catch (CMemoryException* error) { error->Delete(); return FALSE; }
    catch (const std::bad_alloc&) { return FALSE; }
}

VOID SHELPNODE::SaveCsvFile( std::fstream &SFile, INT &iIndex, INT iDepth )
{
	SFile << ++iIndex << "\t";
	SFile << iDepth << "\t";
	SFile << strTitle << "\t";

	std::string strTemp;
	for( std::string::iterator ci = strContents.begin(); ci != strContents.end(); ++ci )
	{
		if( ( *ci ) == 10 )
			continue;
		if( ( *ci ) == 13 )
			strTemp.push_back( (char)7 );
		else
            strTemp.push_back( *ci );
	}

	if( strTemp.empty() )
		SFile << " " << std::endl;
	else
        SFile << strTemp << std::endl;

	HELPNODE_LIST_ITER iter = listSubNode.begin();
	HELPNODE_LIST_ITER iter_end = listSubNode.end();
	for( ; iter != iter_end; ++iter )
		(*iter)->SaveCsvFile( SFile, iIndex, iDepth+1 );
}

VOID SHELPNODE::LoadCsvFile( CStringArray &StrArray )
{
	strTitle = StrArray[2];

	std::string strTemp = StrArray[3];
	for( std::string::iterator ci = strTemp.begin(); ci != strTemp.end(); ++ci )
	{
		if( ( *ci ) == 7 )
		{
			strContents.push_back( (char)13 );
			strContents.push_back( (char)10 );
		}
		else
		{
			strContents.push_back( *ci );
		}
	}
}

VOID SHELPNODE::AddNode( INT iDepth, SHELPNODE* pNode )
{
	if( !iDepth )
	{
		listSubNode.push_back( pNode );
	}
	else
	{
		HELPNODE_LIST::reverse_iterator ei = listSubNode.rbegin();
		( *ei )->AddNode( iDepth-1, pNode );
	}
}

CHelpDataMan::CHelpDataMan ()
{
}

CHelpDataMan::~CHelpDataMan ()
{
	RemoveAll ();
}

void	CHelpDataMan::RemoveAll ()
{	
	if ( m_listHelp.empty () ) return ;

	HELPNODE_LIST_ITER iter = m_listHelp.begin ();
	HELPNODE_LIST_ITER iter_end = m_listHelp.end ();
	for ( ; iter != iter_end; ++iter )
	{
		delete (*iter);
	}

	m_listHelp.clear ();
}

HELPNODE_LIST&	CHelpDataMan::GetHelpDataMan ()
{
	return m_listHelp;
}

BOOL	CHelpDataMan::AddNode ( SHELPNODE* pParent, SHELPNODE* pNode, std::string strPrevTitle )
{
	if ( !pNode )
	{
		GASSERT ( 0 && "노드가 널입니다." );
		return FALSE;
	}

	if ( pParent )	//	서브 노드
	{
		if ( strPrevTitle.empty () )
		{
			pParent->listSubNode.push_back ( pNode );
			return TRUE;
		}

		//	불변식 :
		//		strPreTitle 다음 노드에 pNode를 삽입한다.
		HELPNODE_LIST_ITER iter = pParent->listSubNode.begin ();
		HELPNODE_LIST_ITER iter_end = pParent->listSubNode.end ();
		for ( ; iter != iter_end; ++iter )
		{
			SHELPNODE* pNode = (*iter);
			if ( pNode->strTitle == strPrevTitle )
			{
				//	insert는 현재 위치에 삽입한다.
				//	그러나, 삽입 되어야 할 곳은 현재의 다음이다.
				++iter;

				pParent->listSubNode.insert ( iter, pNode );
				return TRUE;
			}
		}

		return FALSE;
	}
	else			//	메인
	{
		if ( strPrevTitle.empty () )
		{
			m_listHelp.push_back ( pNode );
			return TRUE;
		}

		//	불변식 :
		//		strPreTitle 다음 노드에 pNode를 삽입한다.
		HELPNODE_LIST_ITER iter = m_listHelp.begin ();
		HELPNODE_LIST_ITER iter_end = m_listHelp.end ();
		for ( ; iter != iter_end; ++iter )
		{
			SHELPNODE* pNode = (*iter);
			if ( pNode->strTitle == strPrevTitle )
			{
				//	insert는 현재 위치에 삽입한다.
				//	그러나, 삽입 되어야 할 곳은 현재의 다음이다.
				++iter;

				pParent->listSubNode.insert ( iter, pNode );
				return TRUE;
			}
		}

		return FALSE;
	}
}

BOOL	CHelpDataMan::DelNode ( SHELPNODE* pParent, std::string strTitle )
{
	if ( pParent )	//	서브
	{
		//	불변식 :
		//		strPreTitle 다음 노드에 pNode를 삽입한다.
		HELPNODE_LIST_ITER iter = pParent->listSubNode.begin ();
		HELPNODE_LIST_ITER iter_end = pParent->listSubNode.end ();
		for ( ; iter != iter_end; ++iter )
		{
			SHELPNODE* pNode = (*iter);
			if ( pNode->strTitle == strTitle )
			{
				delete pNode;
				pParent->listSubNode.erase ( iter );
				return TRUE;
			}
		}

		return FALSE;
	}
	else	//	메인
	{

		//	불변식 :
		//		strPreTitle 다음 노드에 pNode를 삽입한다.
		HELPNODE_LIST_ITER iter = m_listHelp.begin ();
		HELPNODE_LIST_ITER iter_end = m_listHelp.end ();
		for ( ; iter != iter_end; ++iter )
		{
			SHELPNODE* pNode = (*iter);
			if ( pNode->strTitle == strTitle )
			{
				delete pNode;
				m_listHelp.erase ( iter );
				return TRUE;
			}
		}

		return FALSE;
	}
}

SHELPNODE*	CHelpDataMan::FindNode ( SHELPNODE* pParent, string strTitle )
{
	if ( pParent )
	{
		HELPNODE_LIST_ITER iter = pParent->listSubNode.begin ();
		HELPNODE_LIST_ITER iter_end = pParent->listSubNode.end ();
		for ( ; iter != iter_end; ++iter )
		{
			SHELPNODE* pNode = (*iter);
			if ( pNode->strTitle == strTitle )
			{
				return pNode;
			}
		}
	}
	else
	{
		HELPNODE_LIST_ITER iter = m_listHelp.begin ();
		HELPNODE_LIST_ITER iter_end = m_listHelp.end ();
		for ( ; iter != iter_end; ++iter )
		{
			SHELPNODE* pNode = (*iter);
			if ( pNode->strTitle == strTitle )
			{
				return pNode;
			}
		}
	}

	return NULL;
}

BOOL	CHelpDataMan::ChangeNode ( SHELPNODE* pParent, std::string strTitleA, std::string strTitleB )
{
	if ( pParent )
	{
		HELPNODE_LIST_ITER Aiter = pParent->listSubNode.begin ();
		HELPNODE_LIST_ITER Aiter_end = pParent->listSubNode.end ();
		for ( ; Aiter != Aiter_end; ++Aiter )
		{
			SHELPNODE* pNode = (*Aiter);
			if ( pNode->strTitle == strTitleA )
			{
				break;
			}
		}

		HELPNODE_LIST_ITER Biter = pParent->listSubNode.begin ();
		HELPNODE_LIST_ITER Biter_end = pParent->listSubNode.end ();
		for ( ; Biter != Biter_end; ++Biter )
		{
			SHELPNODE* pNode = (*Biter);
			if ( pNode->strTitle == strTitleB )
			{
				break;
			}
		}

		SHELPNODE* pTemp = (*Aiter);
		(*Aiter) = (*Biter);
		(*Biter) = pTemp;

		return TRUE;
	}
	else
	{
		HELPNODE_LIST_ITER Aiter = m_listHelp.begin ();
		HELPNODE_LIST_ITER Aiter_end = m_listHelp.end ();
		for ( ; Aiter != Aiter_end; ++Aiter )
		{
			SHELPNODE* pNode = (*Aiter);
			if ( pNode->strTitle == strTitleA )
			{
				break;
			}
		}

		HELPNODE_LIST_ITER Biter = m_listHelp.begin ();
		HELPNODE_LIST_ITER Biter_end = m_listHelp.end ();
		for ( ; Biter != Biter_end; ++Biter )
		{
			SHELPNODE* pNode = (*Biter);
			if ( pNode->strTitle == strTitleB )
			{
				break;
			}
		}

		SHELPNODE* pTemp = (*Aiter);
		(*Aiter) = (*Biter);
		(*Biter) = pTemp;

		return TRUE;
	}
}

BOOL CHelpDataMan::SaveFile ( CString strFileName )
{
    HelpBudget budget;
    budget.bytes = sizeof(WORD) + sizeof(DWORD);
    if (m_listHelp.size() > HelpMaxNodes) return FALSE;
    for (HELPNODE_LIST_CITER it = m_listHelp.begin(); it != m_listHelp.end(); ++it)
        if (!HelpValidateNode(*it, budget, 0)) return FALSE;

    CSerialFile SFile(FOT_WRITE, strFileName.GetString());
    if (!SFile.IsOpen()) return FALSE;
    const DWORD count = static_cast<DWORD>(m_listHelp.size());
    if (!HelpWrite(SFile, &SHELPNODE::VER, sizeof(WORD)) || !HelpWrite(SFile, &count, sizeof(count))) return FALSE;
    for (HELPNODE_LIST_CITER it = m_listHelp.begin(); it != m_listHelp.end(); ++it)
        if (!HelpWriteNode(SFile, **it)) return FALSE;
    SFile.CloseFile();
    return TRUE;
}

BOOL CHelpDataMan::LoadFile ( CString strFileName )
{
    RemoveAll();
    char fname[_MAX_FNAME];
    char ext[_MAX_EXT];
    _splitpath(strFileName.GetString(), NULL, NULL, fname, ext);
    StringCchCat(fname, _MAX_FNAME, ext);
    std::auto_ptr<basestream> stream(GLOGIC::openfile_basestream(GLOGIC::bGLOGIC_ZIPFILE,
        GLOGIC::strGLOGIC_ZIPFILE.c_str(), strFileName.GetString(), fname,
        EMRCRYPT_BYTE_TYPE_NONE, GLOGIC::bGLOGIC_PACKFILE));
    if (!stream.get() || !stream->IsOpen()) return FALSE;

    try
    {
        HelpBudget budget;
        WORD version = 0;
        DWORD count = 0;
        if (!HelpReadValue(*stream, version, budget) || version != SHELPNODE::VER ||
            !HelpReadValue(*stream, count, budget) || count > HelpMaxNodes) return FALSE;
        // A temporary root owns every partial child, including the node that
        // failed. Publish the new tree only once the complete input succeeds.
        SHELPNODE loaded;
        for (DWORD i = 0; i < count; ++i)
        {
            std::unique_ptr<SHELPNODE> node(new SHELPNODE);
            if (!HelpReadNode(*stream, *node, budget, 0)) return FALSE;
            loaded.listSubNode.push_back(node.get());
            node.release();
        }
        m_listHelp.swap(loaded.listSubNode);
        stream->CloseFile();
        return TRUE;
    }
    catch (CMemoryException* error) { error->Delete(); return FALSE; }
    catch (const std::bad_alloc&) { return FALSE; }
}

HRESULT CHelpDataMan::SaveCsvFile( CWnd* pWnd )
{
	CFileDialog dlg( FALSE, ".csv", GLOGIC::GetPath(), OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT,
		"csv file (*.csv)|*.csv|", pWnd );

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath ();
	if( dlg.DoModal() != IDOK )
		return E_FAIL;

	std::fstream streamFILE;
	streamFILE.open( dlg.GetPathName().GetString(), std::ios_base::out );

	INT iIndex = 0;

	HELPNODE_LIST_ITER iter = m_listHelp.begin();
	HELPNODE_LIST_ITER iter_end = m_listHelp.end();
	for( ; iter != iter_end; ++iter )
		(*iter)->SaveCsvFile( streamFILE, iIndex, 0 );

	streamFILE.close();

	return S_OK;
}

HRESULT CHelpDataMan::LoadCsvFile( CWnd* pWnd )
{
	CFileDialog dlg( TRUE, ".csv", GLOGIC::GetPath(), OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT,
		"csv file (*.csv)|*.csv|", pWnd );

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath ();
	if ( dlg.DoModal() != IDOK )
		return E_FAIL;

	CStringFile StrFile( 10240 );
	if( !StrFile.Open ( dlg.GetPathName().GetString() ) )
		return E_FAIL;

	RemoveAll();

	STRUTIL::ClearSeparator();
	STRUTIL::RegisterSeparator( "\t" );

	CString strLine;
	CStringArray StrArray;

	int iLine = 1;
	char szError[ 256 ];

	while( StrFile.GetNextLine( strLine ) )
	{
		++iLine;

		STRUTIL::StringSeparate( strLine, StrArray );

		int iCount = (int)StrArray.GetCount();
		if( iCount < 4 )
		{
			StringCchPrintf( szError, 256, "%d Line = include blank column, next item load failed", iLine );
			MessageBox( pWnd->GetSafeHwnd(), _T(szError), _T("Fail"), MB_OK );
			return E_FAIL;
		}

		SHELPNODE* pNode = new SHELPNODE;
		pNode->LoadCsvFile( StrArray );

		INT iDepth = (INT)atoi( StrArray[1] );
		if( !iDepth )
		{
			m_listHelp.push_back( pNode );
		}
		else
		{
			HELPNODE_LIST::reverse_iterator ei = m_listHelp.rbegin();
			( *ei )->AddNode( iDepth-1, pNode );
		}
	}

	return S_OK;
}