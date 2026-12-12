#include "KeyValues.h"

#include "../SDK.h"
#include "IKeyValuesSystem.h"
#include "IMemAlloc.h"

#include <vector>

SIGNATURE(KeyValues_Initialize, "engine.dll", "40 53 48 83 EC ? 48 8B D9 48 8B C2 33 C9 B2 01 80 63 23 FC");
SIGNATURE(KeyValues_LoadFromBuffer, "engine.dll", "4C 89 4C 24 ? 48 89 4C 24 ? 55 56");
SIGNATURE(KeyValues_GetSymbolForStringClassic, "engine.dll", "48 89 5C 24 ? 57 48 83 EC ? 0F B6 DA 48 8B F9");
SIGNATURE(KeyValues_GetStringForSymbolClassic, "engine.dll", "40 53 48 83 EC ? 8B D9 FF 15");
SIGNATURE(KeyValues_FindKey, "client.dll", "48 8B C4 53 55 56 48 81 EC ? ? ? ? 41 0F B6 E8");

namespace
{
	int UnicodeToUTF8(const wchar_t* unicode, char* ansi, int ansiBufferSize)
	{
		const int result = WideCharToMultiByte(CP_UTF8, 0, unicode, -1, ansi, ansiBufferSize, nullptr, nullptr);
		ansi[ansiBufferSize - 1] = 0;
		return result;
	}

	int UTF8ToUnicode(const char* ansi, wchar_t* unicode, int unicodeBufferSizeInBytes)
	{
		const int chars = MultiByteToWideChar(CP_UTF8, 0, ansi, -1, unicode, unicodeBufferSizeInBytes / sizeof(wchar_t));
		unicode[(unicodeBufferSizeInBytes / sizeof(wchar_t)) - 1] = 0;
		return chars;
	}

	void FreeKeyValuesString(void* memory)
	{
		if (memory)
			I::MemAlloc->Free(memory);
	}
}

KeyValues::KeyValues(const char* name)
{
	Initialize(name);
}

void KeyValues::Initialize(const char* name)
{
#ifdef _WIN64
	using FN = KeyValues*(__fastcall*)(KeyValues*, const char*);
#else
	using FN = KeyValues*(__thiscall*)(KeyValues*, const char*);
#endif
	reinterpret_cast<FN>(Sigs::KeyValues_Initialize.Get())(this, name);
}

bool KeyValues::LoadFromBuffer(const char* resourceName, const char* buffer, void* fileSystem, const char* pathID)
{
#ifdef _WIN64
	using FN = bool(__fastcall*)(KeyValues*, const char*, const char*, void*, const char*);
#else
	using FN = bool(__thiscall*)(KeyValues*, const char*, const char*, void*, const char*);
#endif
	return reinterpret_cast<FN>(Sigs::KeyValues_LoadFromBuffer.Get())(this, resourceName, buffer, fileSystem, pathID);
}

void* KeyValues::operator new(std::size_t size)
{
	return I::KeyValuesSystem->AllocKeyValuesMemory(static_cast<int>(size));
}

void* KeyValues::operator new(std::size_t size, int, const char*, int)
{
	return I::KeyValuesSystem->AllocKeyValuesMemory(static_cast<int>(size));
}

void KeyValues::operator delete(void* memory)
{
	I::KeyValuesSystem->FreeKeyValuesMemory(memory);
}

void KeyValues::operator delete(void* memory, int, const char*, int)
{
	I::KeyValuesSystem->FreeKeyValuesMemory(memory);
}

KeyValues* KeyValues::FindKey(const char* keyName, bool create)
{
#ifdef _WIN64
	using FN = KeyValues*(__fastcall*)(KeyValues*, const char*, bool);
#else
	using FN = KeyValues*(__thiscall*)(KeyValues*, const char*, bool);
#endif
	return reinterpret_cast<FN>(Sigs::KeyValues_FindKey.Get())(this, keyName, create);
}

const char* KeyValues::GetName() const
{
#ifdef _WIN64
	using FN = const char*(__fastcall*)(int);
#else
	using FN = const char*(__cdecl*)(int);
#endif
	return reinterpret_cast<FN>(Sigs::KeyValues_GetStringForSymbolClassic.Get())(m_iKeyName);
}

void KeyValues::SetName(const char* name)
{
#ifdef _WIN64
	using FN = int(__fastcall*)(const char*, bool);
#else
	using FN = int(__cdecl*)(const char*, bool);
#endif
	m_iKeyName = reinterpret_cast<FN>(Sigs::KeyValues_GetSymbolForStringClassic.Get())(name, true);
}

int KeyValues::GetInt(const char* keyName, int defaultValue)
{
	KeyValues* data = FindKey(keyName);
	if (!data)
		return defaultValue;

	switch (data->m_iDataType)
	{
	case TYPE_STRING: return atoi(data->m_sValue);
	case TYPE_WSTRING: return _wtoi(data->m_wsValue);
	case TYPE_FLOAT: return static_cast<int>(data->m_flValue);
	case TYPE_UINT64: return 0;
	case TYPE_INT:
	case TYPE_PTR:
	default: return data->m_iValue;
	}
}

uint64_t KeyValues::GetUint64(const char* keyName, uint64_t defaultValue)
{
	KeyValues* data = FindKey(keyName);
	if (!data)
		return defaultValue;

	switch (data->m_iDataType)
	{
	case TYPE_STRING: return static_cast<uint64_t>(_atoi64(data->m_sValue));
	case TYPE_WSTRING: return static_cast<uint64_t>(_wtoi64(data->m_wsValue));
	case TYPE_FLOAT: return static_cast<uint64_t>(data->m_flValue);
	case TYPE_UINT64: return *reinterpret_cast<uint64_t*>(data->m_sValue);
	case TYPE_INT:
	case TYPE_PTR:
	default: return static_cast<uint64_t>(data->m_iValue);
	}
}

float KeyValues::GetFloat(const char* keyName, float defaultValue)
{
	KeyValues* data = FindKey(keyName);
	if (!data)
		return defaultValue;

	switch (data->m_iDataType)
	{
	case TYPE_STRING: return static_cast<float>(atof(data->m_sValue));
	case TYPE_WSTRING: return static_cast<float>(_wtof(data->m_wsValue));
	case TYPE_FLOAT: return data->m_flValue;
	case TYPE_INT: return static_cast<float>(data->m_iValue);
	case TYPE_UINT64: return static_cast<float>(*reinterpret_cast<uint64_t*>(data->m_sValue));
	case TYPE_PTR:
	default: return 0.f;
	}
}

const char* KeyValues::GetString(const char* keyName, const char* defaultValue)
{
	KeyValues* data = FindKey(keyName);
	if (!data)
		return defaultValue;

	char buffer[64];
	switch (data->m_iDataType)
	{
	case TYPE_FLOAT:
		snprintf(buffer, sizeof(buffer), "%f", data->m_flValue);
		SetString(keyName, buffer);
		break;
	case TYPE_PTR:
		snprintf(buffer, sizeof(buffer), "%lld", static_cast<int64_t>(reinterpret_cast<std::uintptr_t>(data->m_pValue)));
		SetString(keyName, buffer);
		break;
	case TYPE_INT:
		snprintf(buffer, sizeof(buffer), "%d", data->m_iValue);
		SetString(keyName, buffer);
		break;
	case TYPE_UINT64:
		snprintf(buffer, sizeof(buffer), "%llu", *reinterpret_cast<unsigned long long*>(data->m_sValue));
		SetString(keyName, buffer);
		break;
	case TYPE_WSTRING:
	{
		char wideBuffer[512];
		if (!UnicodeToUTF8(data->m_wsValue, wideBuffer, sizeof(wideBuffer)))
			return defaultValue;
		SetString(keyName, wideBuffer);
		break;
	}
	case TYPE_STRING:
		break;
	default:
		return defaultValue;
	}

	return data->m_sValue;
}

const wchar_t* KeyValues::GetWString(const char* keyName, const wchar_t* defaultValue)
{
	KeyValues* data = FindKey(keyName);
	if (!data)
		return defaultValue;

	wchar_t buffer[64];
	switch (data->m_iDataType)
	{
	case TYPE_FLOAT:
		swprintf(buffer, std::size(buffer), L"%f", data->m_flValue);
		SetWString(keyName, buffer);
		break;
	case TYPE_PTR:
		swprintf(buffer, std::size(buffer), L"%lld", static_cast<int64_t>(reinterpret_cast<std::uintptr_t>(data->m_pValue)));
		SetWString(keyName, buffer);
		break;
	case TYPE_INT:
		swprintf(buffer, std::size(buffer), L"%d", data->m_iValue);
		SetWString(keyName, buffer);
		break;
	case TYPE_UINT64:
		swprintf(buffer, std::size(buffer), L"%llu", *reinterpret_cast<unsigned long long*>(data->m_sValue));
		SetWString(keyName, buffer);
		break;
	case TYPE_WSTRING:
		break;
	case TYPE_STRING:
	{
		const std::size_t bufferSize = strlen(data->m_sValue) + 1;
		std::vector<wchar_t> wideBuffer(bufferSize);
		if (!UTF8ToUnicode(data->m_sValue, wideBuffer.data(), static_cast<int>(bufferSize * sizeof(wchar_t))))
			return defaultValue;
		SetWString(keyName, wideBuffer.data());
		break;
	}
	default:
		return defaultValue;
	}

	return data->m_wsValue;
}

void* KeyValues::GetPtr(const char* keyName, void* defaultValue)
{
	KeyValues* data = FindKey(keyName);
	if (data && data->m_iDataType == TYPE_PTR)
		return data->m_pValue;
	return defaultValue;
}

bool KeyValues::GetBool(const char* keyName, bool defaultValue)
{
	return FindKey(keyName) ? GetInt(keyName) != 0 : defaultValue;
}

Color_t KeyValues::GetColor(const char* keyName)
{
	Color_t color{ 0, 0, 0, 0 };
	KeyValues* data = FindKey(keyName);
	if (!data)
		return color;

	if (data->m_iDataType == TYPE_COLOR)
	{
		color.r = data->m_Color[0];
		color.g = data->m_Color[1];
		color.b = data->m_Color[2];
		color.a = data->m_Color[3];
	}
	else if (data->m_iDataType == TYPE_FLOAT)
		color.r = static_cast<unsigned char>(data->m_flValue);
	else if (data->m_iDataType == TYPE_INT)
		color.r = static_cast<unsigned char>(data->m_iValue);
	else if (data->m_iDataType == TYPE_STRING)
	{
		float a = 0.f, b = 0.f, c = 0.f, d = 0.f;
		sscanf_s(data->m_sValue, "%f %f %f %f", &a, &b, &c, &d);
		color.r = static_cast<unsigned char>(a);
		color.g = static_cast<unsigned char>(b);
		color.b = static_cast<unsigned char>(c);
		color.a = static_cast<unsigned char>(d);
	}
	return color;
}

bool KeyValues::IsEmpty(const char* keyName)
{
	KeyValues* data = FindKey(keyName);
	return !data || (data->m_iDataType == TYPE_NONE && !data->m_pSub);
}

void KeyValues::SetWString(const char* keyName, const wchar_t* value)
{
	KeyValues* data = FindKey(keyName, true);
	if (!data)
		return;

	FreeKeyValuesString(data->m_wsValue);
	FreeKeyValuesString(data->m_sValue);
	data->m_sValue = nullptr;
	data->m_wsValue = nullptr;

	if (!value)
		value = L"";
	const int length = static_cast<int>(wcslen(value));
	data->m_wsValue = static_cast<wchar_t*>(I::MemAlloc->Alloc((length + 1) * sizeof(wchar_t)));
	if (!data->m_wsValue)
		return;
	memcpy(data->m_wsValue, value, (length + 1) * sizeof(wchar_t));
	data->m_iDataType = TYPE_WSTRING;
}

void KeyValues::SetString(const char* keyName, const char* value)
{
	KeyValues* data = FindKey(keyName, true);
	if (!data)
		return;
	if (data->m_iDataType == TYPE_STRING && data->m_sValue == value)
		return;

	FreeKeyValuesString(data->m_sValue);
	FreeKeyValuesString(data->m_wsValue);
	data->m_wsValue = nullptr;
	data->m_sValue = nullptr;

	if (!value)
		value = "";
	const int length = static_cast<int>(strlen(value));
	data->m_sValue = static_cast<char*>(I::MemAlloc->Alloc(length + 1));
	if (!data->m_sValue)
		return;
	memcpy(data->m_sValue, value, length + 1);
	data->m_iDataType = TYPE_STRING;
}

void KeyValues::SetInt(const char* keyName, int value)
{
	KeyValues* data = FindKey(keyName, true);
	if (!data)
		return;
	FreeKeyValuesString(data->m_sValue);
	FreeKeyValuesString(data->m_wsValue);
	data->m_sValue = nullptr;
	data->m_wsValue = nullptr;
	data->m_iValue = value;
	data->m_iDataType = TYPE_INT;
}

void KeyValues::SetUint64(const char* keyName, uint64_t value)
{
	KeyValues* data = FindKey(keyName, true);
	if (!data)
		return;
	FreeKeyValuesString(data->m_sValue);
	FreeKeyValuesString(data->m_wsValue);
	data->m_wsValue = nullptr;
	data->m_sValue = nullptr;
	data->m_sValue = static_cast<char*>(I::MemAlloc->Alloc(sizeof(uint64_t)));
	if (!data->m_sValue)
		return;
	*reinterpret_cast<uint64_t*>(data->m_sValue) = value;
	data->m_iDataType = TYPE_UINT64;
}

void KeyValues::SetFloat(const char* keyName, float value)
{
	KeyValues* data = FindKey(keyName, true);
	if (!data)
		return;
	FreeKeyValuesString(data->m_sValue);
	FreeKeyValuesString(data->m_wsValue);
	data->m_sValue = nullptr;
	data->m_wsValue = nullptr;
	data->m_flValue = value;
	data->m_iDataType = TYPE_FLOAT;
}

void KeyValues::SetPtr(const char* keyName, void* value)
{
	KeyValues* data = FindKey(keyName, true);
	if (!data)
		return;
	FreeKeyValuesString(data->m_sValue);
	FreeKeyValuesString(data->m_wsValue);
	data->m_sValue = nullptr;
	data->m_wsValue = nullptr;
	data->m_pValue = value;
	data->m_iDataType = TYPE_PTR;
}

void KeyValues::SetColor(const char* keyName, Color_t value)
{
	KeyValues* data = FindKey(keyName, true);
	if (!data)
		return;
	FreeKeyValuesString(data->m_sValue);
	FreeKeyValuesString(data->m_wsValue);
	data->m_sValue = nullptr;
	data->m_wsValue = nullptr;
	data->m_iDataType = TYPE_COLOR;
	data->m_Color[0] = value.r;
	data->m_Color[1] = value.g;
	data->m_Color[2] = value.b;
	data->m_Color[3] = value.a;
}

void KeyValues::SetBool(const char* keyName, bool value)
{
	SetInt(keyName, value ? 1 : 0);
}

void KeyValues::Clear()
{
	FreeKeyValuesString(m_sValue);
	FreeKeyValuesString(m_wsValue);
	m_sValue = nullptr;
	m_wsValue = nullptr;
	delete m_pSub;
	m_pSub = nullptr;
	m_iDataType = TYPE_NONE;
}

void KeyValues::DeleteThis()
{
	delete this;
}
