#pragma once

#include <Windows.h>
#include <string>
#include <cstdint>

struct ProcessInfo
{
	DWORD pid;
	std::wstring name;
	DWORD parentPid;
	DWORD threadCount;
	SIZE_T workingSetSize;
	double cpuUsage = 0.0;
	std::uint64_t creationTime = 0;
	std::uint64_t kernelTime = 0;
	std::uint64_t userTime = 0;
	bool cpuInfoAvailable = false;
};