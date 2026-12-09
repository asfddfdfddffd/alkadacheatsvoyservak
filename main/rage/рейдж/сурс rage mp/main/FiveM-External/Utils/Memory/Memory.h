#pragma once
#include <iostream>
#include <Windows.h>
#include <TlHelp32.h>
#include <string>
#include <vector>

#define physical_read   0xa91f72c
#define physical_write  0xc19a341
#define code_security   0xb91ac76
#define code_virtual  CTL_CODE(FILE_DEVICE_UNKNOWN, 0xac23f19, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define code_physical CTL_CODE(FILE_DEVICE_UNKNOWN, 0xc3429b2, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define code_image    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x91bc7a2, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)

typedef struct _virtual_request {
	INT32 security_code;
	INT32 process_id;
	INT32 virtual_mode;
	ULONGLONG address;
	ULONGLONG buffer;
	ULONGLONG size;
} virtual_request, * p_virtual_request;

typedef struct _physical_request {
	INT32 security_code;
	INT32 process_id;
	INT32 physical_mode;
	ULONGLONG address;
	ULONGLONG buffer;
	ULONGLONG size;
} physical_request, * p_physical_request;

typedef struct _image_request {
	INT32 security_code;
	INT32 process_id;
	ULONGLONG* address;
} image_request, * p_image_request;

namespace driver
{
	extern HANDLE driver_handle;
	extern INT32 process_id;

	bool find_driver();
	INT32 find_process(LPCTSTR process_name);

	void read_physical_memory(PVOID address, PVOID buffer, DWORD size);
	void write_physical_memory(PVOID address, PVOID buffer, DWORD size);

	uintptr_t find_image();
}

class Memory
{
private:
	std::wstring TargetClass;

public:
	uint64_t BaseAddress;
	uint64_t MultiplayerBase;
	uint64_t SharpBase;
	uint64_t ClientBase;
	bool Init();

	bool IsDriverLoaded();
	bool LoadDriver();
	bool UnloadDriver();
	bool AttachToGame();
	bool IsGameRunning();
	uintptr_t GetModuleBase(const std::string& moduleName);

	template <typename T>
	T Read(const uintptr_t& address) const noexcept
	{
		T value = { };
		driver::read_physical_memory((PVOID)address, &value, sizeof(T));
		return value;
	}
	template<typename T>
	void Write(uint64_t address, T buffer) {
		driver::write_physical_memory((PVOID)address, &buffer, sizeof(T));
	}

	void ReadBuffer(uintptr_t address, void* buffer, size_t size) const noexcept {
		driver::read_physical_memory((PVOID)address, buffer, (DWORD)size);
	}

	void WriteBuffer(uintptr_t address, const void* buffer, size_t size) const noexcept {
		driver::write_physical_memory((PVOID)address, (PVOID)buffer, (DWORD)size);
	}

	std::string ReadString(uintptr_t address, size_t maxLen = 32) const noexcept {
		char buf[64] = { 0 };
		if (maxLen > sizeof(buf) - 1) maxLen = sizeof(buf) - 1;
		driver::read_physical_memory((PVOID)address, buf, (DWORD)maxLen);
		buf[maxLen] = '\0';
		return std::string(buf);
	}

	// Pattern scan в памяти игры (через ReadProcessMemory - читаем код секцию GTA5.exe)
	// pattern: "f3 0f 11 47 ? f3 0f 10 44 24 ?" — '?' = wildcard
	uintptr_t PatternScan(const char* pattern, uintptr_t start = 0, size_t scanSize = 0x6000000) const noexcept;

};

extern Memory m;