#pragma once

#include <cstddef>
#include <cstdint>

struct Color_t
{
	unsigned char r, g, b, a;
};

class CKeyValuesGrowableStringTable;

enum types_t
{
	TYPE_NONE = 0,
	TYPE_STRING,
	TYPE_INT,
	TYPE_FLOAT,
	TYPE_PTR,
	TYPE_WSTRING,
	TYPE_COLOR,
	TYPE_UINT64,
	TYPE_NUMTYPES,
};

class KeyValues
{
	int m_iKeyName;
	char* m_sValue;
	wchar_t* m_wsValue;

	union
	{
		int m_iValue;
		float m_flValue;
		void* m_pValue;
		unsigned char m_Color[4];
	};

	char m_iDataType;
	char m_bHasEscapeSequences;
	char m_bEvaluateConditionals;
	char m_bUnknown;

	KeyValues* m_pPeer;
	KeyValues* m_pSub;
	KeyValues* m_pChain;
	CKeyValuesGrowableStringTable* m_pGrowableStringTable;

public:
	class AutoDelete
	{
		KeyValues* m_pKeyValues;

	public:
		explicit AutoDelete(KeyValues* pKeyValues) : m_pKeyValues(pKeyValues) {}
		explicit AutoDelete(const char* name) : m_pKeyValues(new KeyValues(name)) {}
		~AutoDelete() { if (m_pKeyValues) m_pKeyValues->DeleteThis(); }
		AutoDelete(const AutoDelete&) = delete;
		AutoDelete& operator=(const AutoDelete&) = delete;
		void Assign(KeyValues* pKeyValues) { m_pKeyValues = pKeyValues; }
		KeyValues* operator->() { return m_pKeyValues; }
		operator KeyValues*() { return m_pKeyValues; }
	};

	KeyValues(const char* name);
	void Initialize(const char* name);
	bool LoadFromBuffer(const char* resourceName, const char* buffer, void* fileSystem = nullptr, const char* pathID = nullptr);

	void* operator new(std::size_t size);
	void* operator new(std::size_t size, int blockUse, const char* fileName, int line);
	void operator delete(void* memory);
	void operator delete(void* memory, int blockUse, const char* fileName, int line);

	KeyValues* FindKey(const char* keyName, bool create = false);
	const char* GetName() const;
	void SetName(const char* name);
	int GetNameSymbol() const { return m_iKeyName; }

	int GetInt(const char* keyName, int defaultValue = 0);
	uint64_t GetUint64(const char* keyName, uint64_t defaultValue = 0);
	float GetFloat(const char* keyName, float defaultValue = 0.f);
	const char* GetString(const char* keyName, const char* defaultValue = "");
	const wchar_t* GetWString(const char* keyName, const wchar_t* defaultValue = L"");
	void* GetPtr(const char* keyName, void* defaultValue = nullptr);
	bool GetBool(const char* keyName, bool defaultValue = false);
	Color_t GetColor(const char* keyName);
	bool IsEmpty(const char* keyName);

	void SetWString(const char* keyName, const wchar_t* value);
	void SetString(const char* keyName, const char* value);
	void SetInt(const char* keyName, int value);
	void SetUint64(const char* keyName, uint64_t value);
	void SetFloat(const char* keyName, float value);
	void SetPtr(const char* keyName, void* value);
	void SetColor(const char* keyName, Color_t value);
	void SetBool(const char* keyName, bool value);

	void Clear();
	void DeleteThis();
};

using KeyValuesAD = KeyValues::AutoDelete;

#ifdef _WIN64
static_assert(sizeof(KeyValues) == 72);
#endif
