#pragma once

#include <cstddef>

class IMemAlloc
{
public:
	virtual void* Alloc(std::size_t size) = 0;
	virtual void* Realloc(void* memory, std::size_t size) = 0;
	virtual void Free(void* memory) = 0;
};

namespace I
{
	inline IMemAlloc* MemAlloc = nullptr;
}
