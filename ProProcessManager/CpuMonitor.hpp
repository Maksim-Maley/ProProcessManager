#pragma once

#include <Windows.h>
#include <cstdint>
#include <vector>
#include <unordered_map>
#include "ProcessInfo.hpp"

struct CpuTimes
{
	std::uint64_t Idle = 0;
	std::uint64_t Kernel = 0;
	std::uint64_t User = 0;
};

struct ProcessTimes
{
	std::uint64_t Creation = 0;
	std::uint64_t Kernel = 0;
	std::uint64_t User = 0;
};

class CpuMonitor
{
private:
	CpuTimes previousTimes;
	CpuTimes currentTimes;
	bool hasPreviousMeasurement = false;
	double cpuUsage = 0.0;
	std::uint64_t systemTotalDelta = 0;
	std::unordered_map<DWORD, ProcessTimes> previousProcessTimes;
public:
	bool GetSystemCpuTimes(CpuTimes& times);
	std::uint64_t FileTimeToUInt64(const FILETIME& ft);
	void Update();
	double GetCpuUsage();
	bool GetProcessCpuTimes(std::vector<ProcessInfo>& processes);
};