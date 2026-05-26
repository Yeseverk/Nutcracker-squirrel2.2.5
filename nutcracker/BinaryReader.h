#pragma once
#include "Errors.h"
#include "LFile.h"

// ************************************************************************************************************************************
typedef void(*ReaderHooker)(void* obj, void* buffer, int size, bool bString);
class BinaryReader
{
private:
	LFile& m_file;
	int m_charSize = 1;
	bool m_isSquirrel2 = false;
	bool m_skipFirstPart = false;


	static ReaderHooker fnHook;
	static void* s_hookObj;

	// Delete default methods
	BinaryReader() = delete;
	BinaryReader( const BinaryReader& ) = delete;
	BinaryReader& operator = ( const BinaryReader& ) = delete;

public:
	explicit BinaryReader(LFile& in)
		: m_file(in)
	{
	}

	void SetCharSize(int size) { m_charSize = size; }
	int GetCharSize() const { return m_charSize; }

	void SetSquirrel2(bool val) { m_isSquirrel2 = val; }
	bool IsSquirrel2() const { return m_isSquirrel2; }

	void SetSkipFirstPart(bool val) { m_skipFirstPart = val; }
	bool ShouldSkipFirstPart() const { return m_skipFirstPart; }


	// ******************************************************************************
	unsigned int	ReadUInt32( void ){ return ReadValue<unsigned int>(); }
	int				ReadInt32( void ){ return ReadValue<int>(); }
	unsigned short	ReadUInt16( void ){ return ReadValue<unsigned short>(); }
	short int		ReadInt16( void ){ return ReadValue<short int>(); }
	char			ReadByte( void ){ return ReadValue<char>(); }
	float			ReadFloat32( void ){ return ReadValue<float>(); }
	double			ReadFloat64( void ){ return ReadValue<double>(); }
	bool			ReadBool( void ) { return ReadValue<bool>(); }

	template <typename T>
	T ReadValue()
	{
		T value;

		Read((char*)&value, sizeof(T));

		return value;
	}

	// ******************************************************************************
	void Read( void* buffer, int size, bool bString = false )
	{
		if (size < 1)
			return;

		size_t nReaded = m_file.readAs((char*)buffer, size);

		if (nReaded < 0)
			throw Error("I/O Error while reading from file.");

		if (fnHook)
			fnHook(s_hookObj, buffer, size, bString);
	}


	// ******************************************************************************
	void ConfirmOnPart( const char* label = "" )
	{
		int val = ReadInt32();
		if (val != 'PART')
			throw Error("Bad format of source binary file (PART marker was not match at %s). Read 0x%08X, expected 0x%08X", label, val, 'PART');
	}


	// ******************************************************************************
	void ReadSQString(LString& str)
	{
		int len = ReadInt32();
		if (len < 0)
			len = 0;

		if (m_charSize == 2)
		{
			std::vector<wchar_t> wbuf(len);
			if (len > 0)
			{
				Read((void*)wbuf.data(), len * 2, true);
			}
			str.assign(wbuf.data(), len);
		}
		else
		{
			static std::vector<char> buf;
			if (buf.size() < (size_t)len)
				buf.resize(len);
			if (len > 0)
			{
				Read((void*)buf.data(), len, true);
			}
			str.assign(buf.data(), len);
		}
	}


	// ******************************************************************************
	void ReadSQStringObject(LString& str)
	{
		int type = ReadInt32();

		if (type == OT_STRING)
			ReadSQString(str);
		else if (type == OT_NULL)
			str.clear();
		else
			throw Error("Expected string object not found in source binary file.");
	}

	static void SetReaderHook(ReaderHooker fn, void* obj)
	{
		fnHook = fn;
		s_hookObj = s_hookObj;
	}
	static void SetLocale(const char* pName)
	{
		try
		{
			LString::setLocal(std::locale(pName));
			setlocale(LC_ALL, pName);
		}
		catch (std::exception& e)
		{
			throw Error(e.what());
		}
	}
};

__declspec(selectany) void* BinaryReader::s_hookObj = nullptr;

__declspec(selectany) ReaderHooker BinaryReader::fnHook = nullptr;
