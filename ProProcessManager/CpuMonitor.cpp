#include "CpuMonitor.hpp"

std::uint64_t CpuMonitor::FileTimeToUInt64(const FILETIME& ft)
{
	ULARGE_INTEGER timeValue{};

	timeValue.LowPart = ft.dwLowDateTime;
	timeValue.HighPart = ft.dwHighDateTime;

	return timeValue.QuadPart;
}

bool CpuMonitor::GetSystemCpuTimes(CpuTimes& times)
{
	FILETIME idleTime{}, kernelTime{}, userTime{};

	BOOL result = GetSystemTimes(&idleTime, &kernelTime, &userTime);

	if (!result)
	{
		DWORD errorCode = GetLastError();
		return false;
	}
		
	times.Idle = FileTimeToUInt64(idleTime);
	times.Kernel = FileTimeToUInt64(kernelTime);
	times.User = FileTimeToUInt64(userTime);
	return true;
}

void CpuMonitor::Update()
{
	systemTotalDelta = 0;

	if (!GetSystemCpuTimes(currentTimes))
	{
		DWORD errorCode = GetLastError();
		return; // Добавить вывод ошибки
	}

	if (hasPreviousMeasurement == false)
	{
		previousTimes = currentTimes;
		hasPreviousMeasurement = true;
		return;
	}

	std::uint64_t idleDelta, kernelDelta, userDelta;

	if (currentTimes.Idle >= previousTimes.Idle && currentTimes.Kernel >= previousTimes.Kernel && currentTimes.User >= previousTimes.User)
	{
		idleDelta = currentTimes.Idle - previousTimes.Idle;
		kernelDelta = currentTimes.Kernel - previousTimes.Kernel;
		userDelta = currentTimes.User - previousTimes.User;
		previousTimes = currentTimes;
	}
	else
	{
		previousTimes = currentTimes;
		return;
	}

	const std::uint64_t totalDelta = kernelDelta + userDelta;

	if (totalDelta == 0)
	{
		return;
	}

	if (idleDelta > totalDelta)
	{
		return;
	}

	systemTotalDelta = totalDelta;

	const std::uint64_t busyDelta = totalDelta - idleDelta;

	cpuUsage = static_cast<double>(busyDelta) / totalDelta * 100;
}

double CpuMonitor::GetCpuUsage()
{
	return cpuUsage;
}

bool CpuMonitor::GetProcessCpuTimes(std::vector<ProcessInfo>& processes)
{
	bool allProcessesUpdated = true;
	for (ProcessInfo& process : processes)
	{
		process.cpuInfoAvailable = false;

		FILETIME CreationTime{}, ExitTime{}, KernelTime{}, UserTime{};

		HANDLE processHandle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process.pid);

		if (processHandle == nullptr)
		{
			DWORD errorCode = GetLastError();
			allProcessesUpdated = false;
			process.cpuInfoAvailable = false;
			continue;
		}

		BOOL result = GetProcessTimes(processHandle, &CreationTime, &ExitTime, &KernelTime, &UserTime);

		if (!result)
		{
			DWORD errorCode = GetLastError();
			CloseHandle(processHandle);
			allProcessesUpdated = false;
			process.cpuInfoAvailable = false;
			continue;
		}
		
		process.creationTime = FileTimeToUInt64(CreationTime);
		process.kernelTime = FileTimeToUInt64(KernelTime);
		process.userTime = FileTimeToUInt64(UserTime);

		CloseHandle(processHandle);

		auto it = previousProcessTimes.find(process.pid);
		if (it == previousProcessTimes.end())
		{
			previousProcessTimes.emplace(
				process.pid,
				ProcessTimes{
					process.creationTime,
					process.kernelTime,
					process.userTime
				}
			);

			process.cpuInfoAvailable = false;
		}
		else
		{
			std::uint64_t previousKernel = it->second.Kernel;
			std::uint64_t previousUser = it->second.User;
			std::uint64_t previousCreation = it->second.Creation;

			if (process.creationTime != previousCreation)
			{
				process.cpuInfoAvailable = false;

				it->second.Creation = process.creationTime;
				it->second.Kernel = process.kernelTime;
				it->second.User = process.userTime;
			}
			else
			{
				if (process.kernelTime >= previousKernel &&
					process.userTime >= previousUser)
				{
					std::uint64_t kernelDelta = process.kernelTime - previousKernel;
					std::uint64_t userDelta = process.userTime - previousUser;

					const std::uint64_t processDelta = kernelDelta + userDelta;

					it->second.Kernel = process.kernelTime;
					it->second.User = process.userTime;
					it->second.Creation = process.creationTime;

					if (systemTotalDelta != 0)
					{
						process.cpuUsage = static_cast<double>(processDelta) / systemTotalDelta * 100.0;

						process.cpuInfoAvailable = true;
					}
					
				}
				else
				{
					process.cpuInfoAvailable = false;

					it->second.Creation = process.creationTime;
					it->second.Kernel = process.kernelTime;
					it->second.User = process.userTime;
				}
			}
		}
	}
	return allProcessesUpdated;
}
