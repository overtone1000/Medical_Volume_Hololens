#pragma once

#include "..\Common\TRM.h"
#include "Pathcch.h"
#pragma comment(lib,"Pathcch.lib")

//For dialog box
#include "shlwapi.h"
#include "Shobjidl.h"
#pragma comment(lib,"shlwapi.lib")
#pragma comment(linker, "\"/manifestdependency:type='Win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace TRM
{

	namespace FileSystem
	{
		std::wstring Exe_Dir();
	};

	namespace Win32Common
	{
		//Sources:
		//https://github.com/Microsoft/Windows-classic-samples/blob/master/Samples/Win7Samples/winui/shell/appplatform/commonfiledialog/CommonFileDialogApp.cpp
		//https://msdn.microsoft.com/library/Bb776913(v=VS.85).aspx

		class CDialogEventHandler : public IFileDialogEvents,
			public IFileDialogControlEvents
		{
		public:
			// IUnknown methods
			IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv)
			{
				static const QITAB qit[] = {
					QITABENT(CDialogEventHandler, IFileDialogEvents),
					QITABENT(CDialogEventHandler, IFileDialogControlEvents),
					{ 0 },
				};
				return QISearch(this, qit, riid, ppv);
			}

			IFACEMETHODIMP_(ULONG) AddRef()
			{
				return InterlockedIncrement(&_cRef);
			}

			IFACEMETHODIMP_(ULONG) Release()
			{
				long cRef = InterlockedDecrement(&_cRef);
				if (!cRef)
					delete this;
				return cRef;
			}

			// IFileDialogEvents methods
			IFACEMETHODIMP OnFileOk(IFileDialog *) { return S_OK; };
			IFACEMETHODIMP OnFolderChange(IFileDialog *) { return S_OK; };
			IFACEMETHODIMP OnFolderChanging(IFileDialog *, IShellItem *) { return S_OK; };
			IFACEMETHODIMP OnHelp(IFileDialog *) { return S_OK; };
			IFACEMETHODIMP OnSelectionChange(IFileDialog *) { return S_OK; };
			IFACEMETHODIMP OnShareViolation(IFileDialog *, IShellItem *, FDE_SHAREVIOLATION_RESPONSE *) { return S_OK; };
			IFACEMETHODIMP OnTypeChange(IFileDialog *pfd) { return S_OK; };
			IFACEMETHODIMP OnOverwrite(IFileDialog *, IShellItem *, FDE_OVERWRITE_RESPONSE *) { return S_OK; };

			// IFileDialogControlEvents methods
			IFACEMETHODIMP OnItemSelected(IFileDialogCustomize *pfdc, DWORD dwIDCtl, DWORD dwIDItem) { return S_OK; };
			IFACEMETHODIMP OnButtonClicked(IFileDialogCustomize *, DWORD) { return S_OK; };
			IFACEMETHODIMP OnCheckButtonToggled(IFileDialogCustomize *, DWORD, BOOL) { return S_OK; };
			IFACEMETHODIMP OnControlActivating(IFileDialogCustomize *, DWORD) { return S_OK; };

			CDialogEventHandler() : _cRef(1) { };
		private:
			~CDialogEventHandler() { };
			long _cRef;
		};

		HRESULT CDialogEventHandler_CreateInstance(REFIID riid, void **ppv);
		HRESULT SaveAsDialog(std::string* retval, const COMDLG_FILTERSPEC* types, unsigned int number_of_types, LPCWSTR default_type);
		HRESULT LoadDialog(std::string* retval, const COMDLG_FILTERSPEC* types, unsigned int number_of_types, LPCWSTR default_type);
		void ShowTaskDialog(std::wstring title, std::wstring text);
	};
};