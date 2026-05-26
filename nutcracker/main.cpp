#include "stdafx.h"
#include "NutScript.h"
#include <windows.h>
#include <shellapi.h>
#include <regex>
#include <fstream>
#include <stdlib.h>
#include "resource.h"

#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

const char* version = "0.03";
const char* nutVersion = "2.2.5";

void Usage( void )
{
	std::cout << "NutCracker Squirrel script decompiler, ver " << version << std::endl;
	std::cout << "for binary nut file version " << nutVersion << std::endl;
	std::cout << std::endl;
	std::cout << "  Usage:" << std::endl;
	std::cout << "    nutcracker [options] <file to decompile>" << std::endl;
	std::cout << "    nutcracker -cmp <file1> <file2>" << std::endl;
	std::cout << std::endl;
	std::cout << "  Options:" << std::endl;
	std::cout << "   -h         Display usage info" << std::endl;
	std::cout << "   -cmp       Compare two binary files" << std::endl;
	std::cout << "   -d <name>  Display debug decompilation for function" << std::endl;
	std::cout << "   -l <locale> Specify locale name for multibyte string convert" << std::endl;
	std::cout << std::endl;
}

int Compare( const char* file1, const char* file2, bool general )
{
	try
	{
		NutScript s1, s2;
		s1.LoadFromFile(file1);
		s2.LoadFromFile(file2);

		if (general)
		{
			std::wstringstream stream;
			bool result = s1.GetMain().DoCompare(s2.GetMain(), "", stream);

			if (result)
				std::cout << "[         ]";
			else
				std::cout << "[! ERROR !]";

			std::cout << " : " << file1 << std::endl;

			return result ? 0 : -1;
		}
		else
		{
			bool result = s1.GetMain().DoCompare(s2.GetMain(), "", std::wcout);
			std::cout << std::endl << "Result: " << (result ? "Ok" : "ERROR") << std::endl;

			return result ? 0 : -1;
		}
	}
	catch( std::exception& ex )
	{
		std::cout << "Error: " << ex.what() << std::endl;
		return -1;
	}
}

void DebugFunctionPrint( const NutFunction& function )
{
	g_DebugMode = true;

	std::wstringstream stream;
	function.GenerateFunctionSource(0, stream);
	std::wcout << stream.str();
}

std::wstring DeobfuscateString(const std::wstring& input) {
    std::wstring result = input;
    std::wregex re(L"this\\.compilestring\\((.*?)\\)\\(\\);");
    std::wsmatch match;
    std::wstring::const_iterator searchStart(result.cbegin());
    std::wstring finalResult;
    
    while (std::regex_search(searchStart, result.cend(), match, re)) {
        finalResult += match.prefix();
        std::wstring payload = match[1];
        
        std::wregex charRe(L"(\\d+)\\.tochar\\(\\)");
        std::wsmatch charMatch;
        std::wstring::const_iterator charStart(payload.cbegin());
        std::wstring decodedString;
        bool success = false;
        
        while (std::regex_search(charStart, payload.cend(), charMatch, charRe)) {
            success = true;
            int c = _wtoi(charMatch[1].str().c_str());
            decodedString += (wchar_t)c;
            charStart = charMatch.suffix().first;
        }
        
        if (success) {
            finalResult += decodedString;
        } else {
            finalResult += match[0];
        }
        
        searchStart = match.suffix().first;
    }
    finalResult += std::wstring(searchStart, result.cend());
    return finalResult;
}

std::wstring DecompileToString(const char* file) {
    std::wstringstream stream;
    try {
        NutScript script;
        script.LoadFromFile(file);
        script.GetMain().GenerateBodySource(0, stream);
        return stream.str();
    } catch(std::exception& ex) {
        std::wstring err = L"Error: ";
        std::string msg = ex.what();
        err += std::wstring(msg.begin(), msg.end());
        return err;
    }
}

int Decompile( const char* file, const char* debugFunction )
{
	std::wstringstream stream;
	try
	{
		NutScript script;
		script.LoadFromFile(file);

		if (debugFunction)
		{
			if (0 == strcmp(debugFunction, "main"))
			{
				DebugFunctionPrint(script.GetMain());
				return 0;
			}
			else
			{
				const NutFunction* func = script.GetMain().FindFunction(debugFunction);
				if (!func)
				{
					std::cout << "Unable to find function \"" << debugFunction << "\"." << std::endl;
					return -2;
				}

				DebugFunctionPrint(*func);
				return 0;
			}
		}

		script.GetMain().GenerateBodySource(0, stream);
		std::wstring decompiled = stream.str();
		std::wstring deobfuscated = DeobfuscateString(decompiled);
		std::wcout << deobfuscated;
	}
	catch( std::exception& ex )
	{
		std::wcout << stream.str();
		std::cout << "Error: " << ex.what() << std::endl;
		return -1;
	}
	return 0;
}

// --- GUI Implementation ---
HWND hEditCode;
HWND hEditFile;
HWND hBtnBrowse;
HWND hBtnSave;
std::wstring currentDecompiledCode;

std::string WideToUTF8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            HFONT hFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
            if (!hFont) hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

            CreateWindowW(L"STATIC", L"\x76EE\x6807\x6587\x4EF6 (.f / .nut): ", WS_VISIBLE | WS_CHILD, 10, 12, 140, 20, hwnd, NULL, NULL, NULL);
            hEditFile = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL | ES_READONLY, 160, 10, 440, 25, hwnd, NULL, NULL, NULL);
            SendMessage(hEditFile, WM_SETFONT, (WPARAM)hFont, FALSE);

            hBtnBrowse = CreateWindowW(L"BUTTON", L"\x6D4F\x89C8\x6587\x4EF6... ", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 610, 10, 80, 25, hwnd, (HMENU)101, NULL, NULL);
            SendMessage(hBtnBrowse, WM_SETFONT, (WPARAM)hFont, FALSE);

            hBtnSave = CreateWindowW(L"BUTTON", L"\x4FDD\x5B58\x89E3\x5BC6\x6E90\x7801 ", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON | WS_DISABLED, 700, 10, 100, 25, hwnd, (HMENU)102, NULL, NULL);
            SendMessage(hBtnSave, WM_SETFONT, (WPARAM)hFont, FALSE);

            hEditCode = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL, 10, 45, 790, 400, hwnd, NULL, NULL, NULL);
            HFONT hCodeFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
            SendMessage(hEditCode, WM_SETFONT, (WPARAM)hCodeFont, FALSE);
            break;
        }
        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            if (wmId == 101) { // Browse
                OPENFILENAMEW ofn;
                wchar_t szFile[260] = {0};
                ZeroMemory(&ofn, sizeof(ofn));
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = hwnd;
                ofn.lpstrFile = szFile;
                ofn.nMaxFile = sizeof(szFile);
                ofn.lpstrFilter = L"Squirrel Compiled (*.f;*.nut)\0*.f;*.nut\0All Files\0*.*\0";
                ofn.nFilterIndex = 1;
                ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
                if (GetOpenFileNameW(&ofn)) {
                    SetWindowTextW(hEditFile, szFile);
                    
                    char fileMb[260];
                    WideCharToMultiByte(CP_ACP, 0, szFile, -1, fileMb, 260, NULL, NULL);
                    
                    std::wstring code = DecompileToString(fileMb);
                    currentDecompiledCode = DeobfuscateString(code);
                    
                    std::wstring codeWithRn;
                    codeWithRn.reserve(currentDecompiledCode.length() + 1024);
                    for (size_t i = 0; i < currentDecompiledCode.length(); ++i) {
                        if (currentDecompiledCode[i] == L'\n' && (i == 0 || currentDecompiledCode[i-1] != L'\r')) {
                            codeWithRn += L"\r\n";
                        } else {
                            codeWithRn += currentDecompiledCode[i];
                        }
                    }
                    
                    SetWindowTextW(hEditCode, codeWithRn.c_str());
                    EnableWindow(hBtnSave, TRUE);
                }
            }
            else if (wmId == 102) { // Save
                OPENFILENAMEW ofn;
                wchar_t szFile[260] = {0};
                ZeroMemory(&ofn, sizeof(ofn));
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = hwnd;
                ofn.lpstrFile = szFile;
                ofn.nMaxFile = sizeof(szFile);
                ofn.lpstrFilter = L"Squirrel Script (*.nut)\0*.nut\0\x6240\x6709\x6587\x4EF6 \0*.*\0";
                ofn.lpstrDefExt = L"nut";
                ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
                if (GetSaveFileNameW(&ofn)) {
                    std::string utf8_str = WideToUTF8(currentDecompiledCode);
                    unsigned char bom[] = { 0xEF, 0xBB, 0xBF };
                    std::ofstream bout(szFile, std::ios::binary);
                    bout.write((char*)bom, 3);
                    bout.write(utf8_str.c_str(), utf8_str.length());
                    bout.close();
                    
                    MessageBoxW(hwnd, L"\x6E90\x7801\x4FDD\x5B58\x6210\x529F!\n\x6587\x4EF6\x5DF2\x751F\x6210. ", L"\x6210\x529F ", MB_OK | MB_ICONINFORMATION);
                }
            }
            break;
        }
        case WM_DROPFILES: {
            HDROP hDrop = (HDROP)wParam;
            wchar_t szFile[260];
            if (DragQueryFileW(hDrop, 0, szFile, 260)) {
                SetWindowTextW(hEditFile, szFile);
                char fileMb[260];
                WideCharToMultiByte(CP_ACP, 0, szFile, -1, fileMb, 260, NULL, NULL);
                std::wstring code = DecompileToString(fileMb);
                currentDecompiledCode = DeobfuscateString(code);
                std::wstring codeWithRn;
                codeWithRn.reserve(currentDecompiledCode.length() + 1024);
                for (size_t i = 0; i < currentDecompiledCode.length(); ++i) {
                    if (currentDecompiledCode[i] == L'\n' && (i == 0 || currentDecompiledCode[i-1] != L'\r')) {
                        codeWithRn += L"\r\n";
                    } else {
                        codeWithRn += currentDecompiledCode[i];
                    }
                }
                SetWindowTextW(hEditCode, codeWithRn.c_str());
                EnableWindow(hBtnSave, TRUE);
            }
            DragFinish(hDrop);
            break;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            break;
        }
        case WM_SIZE: {
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);
            if (hEditCode) {
                MoveWindow(hEditCode, 10, 45, width - 20, height - 55, TRUE);
            }
            break;
        }
    }
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

int RunGUI() {
    HINSTANCE hInstance = GetModuleHandle(NULL);
    const wchar_t CLASS_NAME[] = L"NutCrackerGUIClass";

    WNDCLASSW wc = { };
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon         = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_ICON1));

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_ACCEPTFILES, CLASS_NAME, L"NutCracker \x6781\x901F\x8131\x58F3\x89E3\x5BC6\x5DE5\x5177 - by Yeser",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 840, 600,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) return 0;

    ShowWindow(hwnd, SW_SHOW);

    MSG msg = { };
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

int main(int argc, char* argv[])
{
	BinaryReader::SetLocale(".OCP");

	if (argc <= 1) {
		return RunGUI();
	}

    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        FILE* fpOut;
        FILE* fpErr;
        freopen_s(&fpOut, "CONOUT$", "w", stdout);
        freopen_s(&fpErr, "CONOUT$", "w", stderr);
        std::wcout.clear();
        std::cout.clear();
    }

	const char* debugFunction = NULL;
	int retCode = -1;

	for( int i = 1; i < argc; ++i)
	{
		if (0 == _stricmp(argv[i], "-h"))
		{
			Usage();
			retCode = 0;
			break;
		}
		else if (0 == _stricmp(argv[i], "-d"))
		{
			if ((argc - i) < 2)
			{
				Usage();
				retCode = -1;
				break;
			}
			debugFunction = argv[i + 1];
			i += 1;
		}
		else if (0 == _stricmp(argv[i], "-l"))
		{
			if ((argc - i) < 2)
			{
				Usage();
				retCode = -1;
				break;
			}

			try
			{
				BinaryReader::SetLocale(argv[i + 1]);
			}
			catch (std::exception& ex)
			{
				std::cout << "Error: " << ex.what() << std::endl;
			}
			i += 1;
		}
		else if (0 == _stricmp(argv[i], "-cmp"))
		{
			if ((argc - i) < 3)
			{
				Usage();
				retCode = -1;
				break;
			}
			retCode = Compare(argv[i + 1], argv[i + 2], false);
			break;
		}
		else if (0 == _stricmp(argv[i], "-cmpg"))
		{
			if ((argc - i) < 3)
			{
				Usage();
				retCode = -1;
				break;
			}
			retCode = Compare(argv[i + 1], argv[i + 2], true);
			break;
		}
		else
		{
			retCode = Decompile(argv[i], debugFunction);
			break;
		}
	}

	if (retCode == -1 && argc <= 1) {
		Usage();
	}
	
	return retCode;
}