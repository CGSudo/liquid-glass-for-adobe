// Windows diagnostics shared by the native plug-ins and SDK-free tests.
#pragma once
#include <windows.h>
#include <dbghelp.h>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <initializer_list>

namespace glass_log {
struct Host {
	const char* tag;
	const wchar_t* logStem;
	const char* name;
	const char* version;
};
constexpr Host Config() noexcept;

enum class Level { Error, Warn, Info, Debug };
inline constexpr const char* kLevels[] = { "error", "warn", "info", "debug" };
inline constexpr size_t kCapacity = 64;
inline constexpr LONGLONG kLogBytes = 1024 * 1024;

struct Breadcrumb {
	const char* command; // Labels have static lifetime, including when a crash interrupts a writer.
	int selector = -1, width = 0, height = 0, compWidth = 0, compHeight = 0, depth = 0, params = 0;
	const char* event = "-";
	const char* tab = "-";
	const char* hit = "-";
	int hitIndex = -1;
	char caller[64]{}, selectorName[64]{};
	double artWidthPt = 0, artHeightPt = 0;
};

class Ring {
	struct Slot {
		std::atomic_flag busy = ATOMIC_FLAG_INIT;
		unsigned long long sequence = 0;
		DWORD thread = 0;
		Breadcrumb crumb{};
	};
	std::atomic<unsigned long long> next{0};
	Slot slots[kCapacity];
public:
	void Push(const Breadcrumb& crumb) noexcept
	{
		const auto sequence = next.fetch_add(1, std::memory_order_relaxed) + 1;
		auto& slot = slots[(sequence - 1) % kCapacity];
		if (slot.busy.test_and_set(std::memory_order_acquire)) return;
		if (sequence > slot.sequence) {
			slot.crumb = crumb;
			slot.thread = GetCurrentThreadId();
			slot.sequence = sequence;
		}
		slot.busy.clear(std::memory_order_release);
	}

	template<class Visitor>
	void Visit(Visitor visit) noexcept
	{
		const auto end = next.load(std::memory_order_relaxed);
		for (auto sequence = end > kCapacity ? end - kCapacity + 1 : 1; sequence <= end; ++sequence) {
			auto& slot = slots[(sequence - 1) % kCapacity];
			// A fault may have interrupted a writer, so skip busy slots.
			if (slot.busy.test_and_set(std::memory_order_acquire)) continue;
			const bool valid = slot.sequence == sequence;
			const auto crumb = slot.crumb;
			const auto thread = slot.thread;
			slot.busy.clear(std::memory_order_release);
			if (valid) visit(sequence, thread, crumb);
		}
	}
};

inline Ring breadcrumbs;
inline void Record(const Breadcrumb& crumb) noexcept { breadcrumbs.Push(crumb); }

inline void PrepareThread() noexcept
{
	thread_local bool prepared = false;
	if (prepared) return;
	prepared = true;
	ULONG bytes = 64 * 1024; // Leave room for the handler when a plug-in stack overflows.
	SetThreadStackGuarantee(&bytes);
}

inline void WriteBytes(HANDLE file, const char* data, DWORD size) noexcept
{
	DWORD written;
	WriteFile(file, data, size, &written, nullptr);
}

inline void Print(HANDLE file, const char* format, ...) noexcept
{
	char line[768];
	va_list args;
	va_start(args, format);
	const int length = vsnprintf(line, sizeof line, format, args);
	va_end(args);
	if (length > 0) WriteBytes(file, line, DWORD(length < sizeof line ? length : sizeof line - 1));
}

inline int FormatLine(char* line, size_t size, const SYSTEMTIME& t, DWORD pid, DWORD tid, Level level, const char* message) noexcept
{
	const int prefix = snprintf(line, size, "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ pid=%lu tid=%lu %s %s %s ",
		t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, pid, tid,
		kLevels[static_cast<int>(level)], Config().name, Config().version);
	if (prefix < 0 || size_t(prefix) + 3 > size) return 0;
	size_t end = prefix;
	for (; *message && end + 3 < size; ++message) {
		const auto c = static_cast<unsigned char>(*message);
		line[end++] = c < ' ' ? ' ' : *message;
	}
	line[end++] = '\r';
	line[end++] = '\n';
	line[end] = '\0';
	return int(end);
}

inline INIT_ONCE pathsOnce = INIT_ONCE_STATIC_INIT;
inline wchar_t logPath[MAX_PATH], rotatedPath[MAX_PATH], crashesPath[MAX_PATH];
inline Level logLevel = Level::Info;

inline bool ReadLevel(const char* text, Level& level) noexcept
{
	if (!strncmp(text, "\xef\xbb\xbf", 3)) text += 3;
	char word[16]{};
	if (sscanf_s(text, "%15s", word, unsigned(sizeof word)) != 1) return false;
	for (int i = 0; i < 4; ++i) {
		if (_stricmp(word, kLevels[i]) == 0) {
			level = static_cast<Level>(i);
			return true;
		}
	}
	return false;
}

inline BOOL CALLBACK InitPaths(PINIT_ONCE, PVOID, PVOID*) noexcept
{
	wchar_t root[MAX_PATH]{};
	DWORD length = GetEnvironmentVariableW(L"LG_LOG_DIR", root, MAX_PATH);
	if (!length) {
		length = GetEnvironmentVariableW(L"APPDATA", root, MAX_PATH);
		if (!length || length >= MAX_PATH) return TRUE;
		if (length + 18 >= MAX_PATH) return TRUE;
		wcscat_s(root, L"\\Sudo Liquid Glass");
	}
	// Reports use the same 54-character crash name for both the folder and the file.
	if (length >= MAX_PATH || wcslen(root) + 123 >= MAX_PATH) return TRUE;
	CreateDirectoryW(root, nullptr);
	swprintf_s(logPath, L"%ls\\%ls.log", root, Config().logStem);
	swprintf_s(rotatedPath, L"%ls\\%ls.1.log", root, Config().logStem);
	swprintf_s(crashesPath, L"%ls\\crashes", root);
	char level[64]{};
	length = GetEnvironmentVariableA("LG_LOG_LEVEL", level, sizeof level);
	if (length && length < sizeof level && ReadLevel(level, logLevel)) return TRUE;
	wchar_t config[MAX_PATH];
	swprintf_s(config, L"%ls\\loglevel.txt", root);
	HANDLE file = CreateFileW(config, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file != INVALID_HANDLE_VALUE) {
		DWORD count = 0;
		if (ReadFile(file, level, sizeof level - 1, &count, nullptr)) {
			level[count] = '\0';
			ReadLevel(level, logLevel);
		}
		CloseHandle(file);
	}
	return TRUE;
}

inline void Write(Level level, const char* format, ...) noexcept
{
	InitOnceExecuteOnce(&pathsOnce, InitPaths, nullptr, nullptr);
	if (!*logPath || level > logLevel) return;
	char message[768];
	va_list args;
	va_start(args, format);
	vsnprintf(message, sizeof message, format, args);
	va_end(args);
	char line[896];
	SYSTEMTIME time;
	GetSystemTime(&time);
	const int length = FormatLine(line, sizeof line, time, GetCurrentProcessId(), GetCurrentThreadId(), level, message);
	if (!length) return;

	// Multiple modules or processes for the same host can rotate one log.
	wchar_t mutexName[64];
	swprintf_s(mutexName, L"Local\\CGSudo.LiquidGlass.%hs.Log", Config().tag);
	HANDLE mutex = CreateMutexW(nullptr, FALSE, mutexName);
	if (!mutex) return;
	const DWORD wait = WaitForSingleObject(mutex, 250);
	if (wait == WAIT_OBJECT_0 || wait == WAIT_ABANDONED) {
		const auto open = [] {
			return CreateFileW(logPath, FILE_APPEND_DATA | FILE_READ_ATTRIBUTES,
				FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		};
		HANDLE file = open();
		if (file != INVALID_HANDLE_VALUE) {
			LARGE_INTEGER size;
			if (GetFileSizeEx(file, &size) && size.QuadPart + length > kLogBytes) {
				CloseHandle(file);
				MoveFileExW(logPath, rotatedPath, MOVEFILE_REPLACE_EXISTING);
				file = open();
			}
			if (file != INVALID_HANDLE_VALUE) {
				WriteBytes(file, line, DWORD(length));
				CloseHandle(file);
			}
		}
		ReleaseMutex(mutex);
	}
	CloseHandle(mutex);
}

inline SRWLOCK handlerLock = SRWLOCK_INIT;
inline PVOID handler = nullptr;
inline HMODULE module = nullptr;
inline DWORD imageSize = 0, imageTimestamp = 0;
inline char hostVersion[64] = "unknown", apiVersion[32] = "unknown";
inline std::atomic_flag capturing = ATOMIC_FLAG_INIT;
inline unsigned captureNumber = 0;

inline void ReadHostVersion() noexcept
{
	wchar_t exe[MAX_PATH];
	const DWORD length = GetModuleFileNameW(nullptr, exe, MAX_PATH);
	if (!length || length >= MAX_PATH) return;
	DWORD unused;
	const DWORD size = GetFileVersionInfoSizeW(exe, &unused);
	if (!size) return;
	void* data = HeapAlloc(GetProcessHeap(), 0, size);
	if (!data) return;
	void* value = nullptr;
	UINT bytes = 0;
	if (GetFileVersionInfoW(exe, 0, size, data) && VerQueryValueW(data, L"\\", &value, &bytes) && bytes >= sizeof(VS_FIXEDFILEINFO)) {
		const auto* v = static_cast<const VS_FIXEDFILEINFO*>(value);
		snprintf(hostVersion, sizeof hostVersion, "%u.%u.%u.%u", HIWORD(v->dwFileVersionMS), LOWORD(v->dwFileVersionMS),
			HIWORD(v->dwFileVersionLS), LOWORD(v->dwFileVersionLS));
	}
	HeapFree(GetProcessHeap(), 0, data);
}

inline bool Fatal(DWORD code) noexcept
{
	switch (code) {
	case EXCEPTION_ACCESS_VIOLATION: case EXCEPTION_IN_PAGE_ERROR: case EXCEPTION_STACK_OVERFLOW:
	case EXCEPTION_ILLEGAL_INSTRUCTION: case EXCEPTION_PRIV_INSTRUCTION: case EXCEPTION_DATATYPE_MISALIGNMENT:
	case EXCEPTION_INT_DIVIDE_BY_ZERO: case EXCEPTION_INT_OVERFLOW: case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
	case EXCEPTION_FLT_DENORMAL_OPERAND: case EXCEPTION_FLT_DIVIDE_BY_ZERO: case EXCEPTION_FLT_INEXACT_RESULT:
	case EXCEPTION_FLT_INVALID_OPERATION: case EXCEPTION_FLT_OVERFLOW: case EXCEPTION_FLT_STACK_CHECK:
	case EXCEPTION_FLT_UNDERFLOW: case EXCEPTION_NONCONTINUABLE_EXCEPTION:
		return true;
	default:
		return false;
	}
}

inline HMODULE ModuleAt(const void* address) noexcept
{
	HMODULE owner = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		static_cast<LPCWSTR>(address), &owner);
	return owner;
}

inline const IMAGE_NT_HEADERS& ImageHeaders(HMODULE owner) noexcept
{
	const auto* base = reinterpret_cast<const BYTE*>(owner);
	return *reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
}

inline void PrintFrame(HANDLE file, unsigned frame, const void* address) noexcept
{
	const HMODULE owner = ModuleAt(address);
	wchar_t path[MAX_PATH];
	const DWORD length = owner ? GetModuleFileNameW(owner, path, MAX_PATH) : 0;
	if (!length || length >= MAX_PATH) {
		Print(file, "  #%02u %p\r\n", frame, address);
		return;
	}
	const wchar_t* name = wcsrchr(path, L'\\');
	char utf8[MAX_PATH * 3]{};
	WideCharToMultiByte(CP_UTF8, 0, name ? name + 1 : path, -1, utf8, sizeof utf8, nullptr, nullptr);
	const auto rva = reinterpret_cast<ULONG_PTR>(address) - reinterpret_cast<ULONG_PTR>(owner);
	Print(file, "  #%02u %s+0x%llX [image timestamp %08lX]\r\n", frame, utf8, (unsigned long long)rva,
		ImageHeaders(owner).FileHeader.TimeDateStamp);
}

inline void PruneCrashes() noexcept
{
	wchar_t search[MAX_PATH];
	swprintf_s(search, L"%ls\\crash-*", crashesPath);
	for (;;) {
		WIN32_FIND_DATAW item;
		HANDLE find = FindFirstFileW(search, &item);
		if (find == INVALID_HANDLE_VALUE) return;
		unsigned count = 0;
		wchar_t oldest[96]{};
		do {
			if (!(item.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (item.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
				wcslen(item.cFileName) != 54) continue;
			++count;
			if (!*oldest || wcscmp(item.cFileName, oldest) < 0) wcscpy_s(oldest, item.cFileName);
		} while (FindNextFileW(find, &item));
		FindClose(find);
		if (count <= 10) return;
		wchar_t dir[MAX_PATH], path[MAX_PATH];
		swprintf_s(dir, L"%ls\\%ls", crashesPath, oldest);
		for (const wchar_t* ext : { L"txt", L"dmp" }) {
			swprintf_s(path, L"%ls\\%ls.%ls", dir, oldest, ext);
			DeleteFileW(path);
		}
		if (!RemoveDirectoryW(dir)) return;
	}
}

inline void Capture(EXCEPTION_POINTERS* exception, ULONG_PTR rva) noexcept
{
	SYSTEMTIME time;
	GetSystemTime(&time);
	const DWORD pid = GetCurrentProcessId(), tid = GetCurrentThreadId();
	wchar_t name[80], dir[MAX_PATH], path[MAX_PATH];
	swprintf_s(name, L"crash-%04u%02u%02uT%02u%02u%02u%03uZ-%010lu-%010lu-%06u", time.wYear, time.wMonth,
		time.wDay, time.wHour, time.wMinute, time.wSecond, time.wMilliseconds, pid, tid, ++captureNumber);
	swprintf_s(dir, L"%ls\\%ls", crashesPath, name);
	if (!CreateDirectoryW(dir, nullptr)) return;
	swprintf_s(path, L"%ls\\%ls.txt", dir, name);
	const HANDLE text = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (text == INVALID_HANDLE_VALUE) { RemoveDirectoryW(dir); return; }
	const auto& e = *exception->ExceptionRecord;
	Print(text, "Plugin: %s %s\r\nHost: %s\r\nHost version: %s (effect API %s)\r\nImage timestamp: %08lX\r\nTimestamp UTC: %04u-%02u-%02uT%02u:%02u:%02u.%03uZ\r\nPID: %lu TID: %lu\r\n",
		Config().name, Config().version, Config().tag, hostVersion, apiVersion, imageTimestamp, time.wYear, time.wMonth, time.wDay,
		time.wHour, time.wMinute, time.wSecond, time.wMilliseconds, pid, tid);
	Print(text, "Exception: 0x%08lX\r\nFault RVA: 0x%llX\r\n", e.ExceptionCode, (unsigned long long)rva);
	if (e.ExceptionCode == EXCEPTION_ACCESS_VIOLATION || e.ExceptionCode == EXCEPTION_IN_PAGE_ERROR) {
		if (e.NumberParameters >= 2) {
			const auto op = e.ExceptionInformation[0];
			Print(text, "Access: %s at 0x%llX\r\n", op == 0 ? "read" : op == 1 ? "write" : op == 8 ? "execute" : "unknown",
				(unsigned long long)e.ExceptionInformation[1]);
		}
		if (e.NumberParameters >= 3) Print(text, "I/O status: 0x%llX\r\n", (unsigned long long)e.ExceptionInformation[2]);
	}
#if defined(_M_X64)
	const auto& c = *exception->ContextRecord;
	Print(text, "RIP=%016llX RSP=%016llX RBP=%016llX EFLAGS=%08lX\r\n", c.Rip, c.Rsp, c.Rbp, c.EFlags);
	Print(text, "RAX=%016llX RBX=%016llX RCX=%016llX RDX=%016llX RSI=%016llX RDI=%016llX\r\n", c.Rax, c.Rbx, c.Rcx, c.Rdx, c.Rsi, c.Rdi);
	Print(text, "R8 =%016llX R9 =%016llX R10=%016llX R11=%016llX R12=%016llX R13=%016llX R14=%016llX R15=%016llX\r\n",
		c.R8, c.R9, c.R10, c.R11, c.R12, c.R13, c.R14, c.R15);
#endif
	Print(text, "Breadcrumbs (oldest first, dimensions and depth 0 when unavailable):\r\n");
	breadcrumbs.Visit([&](auto seq, DWORD thread, const Breadcrumb& b) {
		if (*b.caller) {
			Print(text, "  %llu tid=%lu %s %s caller=%s selector=%s\r\n",
				seq, thread, Config().name, b.command, b.caller, b.selectorName);
		} else if (b.artWidthPt || b.artHeightPt) {
			Print(text, "  %llu tid=%lu %s %s art=%gx%g pt pixels=%dx%d params=%d\r\n",
				seq, thread, Config().name, b.command, b.artWidthPt, b.artHeightPt, b.width, b.height, b.params);
		} else {
			Print(text, "  %llu tid=%lu %s %s selector=%d layer=%dx%d comp=%dx%d depth=%d params=%d event=%s tab=%s hit=%s[%d]\r\n",
				seq, thread, Config().name, b.command, b.selector, b.width, b.height, b.compWidth, b.compHeight, b.depth, b.params, b.event, b.tab, b.hit, b.hitIndex);
		}
	});
	Print(text, "Stack (fault first, followed by exception-dispatch stack):\r\n");
	PrintFrame(text, 0, e.ExceptionAddress);
	void* frames[32];
	const USHORT count = RtlCaptureStackBackTrace(2, _countof(frames), frames, nullptr);
	for (USHORT i = 0; i < count; ++i) PrintFrame(text, i + 1, frames[i]);
	FlushFileBuffers(text);

	// shortcut: an in-process DbgHelp dump is best effort; use a separate dumper if host deadlocks are observed.
	wchar_t mutexName[64];
	swprintf_s(mutexName, L"Local\\CGSudo.LiquidGlass.%hs.Dump.%lu", Config().tag, pid);
	HANDLE mutex = CreateMutexW(nullptr, FALSE, mutexName);
	const DWORD wait = mutex ? WaitForSingleObject(mutex, 0) : WAIT_FAILED;
	if (wait == WAIT_OBJECT_0 || wait == WAIT_ABANDONED) {
		swprintf_s(path, L"%ls\\%ls.dmp", dir, name);
		const HANDLE dump = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (dump != INVALID_HANDLE_VALUE) {
			MINIDUMP_EXCEPTION_INFORMATION info{tid, exception, FALSE};
			const BOOL saved = MiniDumpWriteDump(GetCurrentProcess(), pid, dump, MiniDumpWithIndirectlyReferencedMemory, &info, nullptr, nullptr);
			const DWORD error = saved ? 0 : GetLastError();
			CloseHandle(dump);
			if (!saved) { DeleteFileW(path); Print(text, "MiniDumpWriteDump error: 0x%08lX\r\n", error); }
		} else Print(text, "Could not open minidump: %lu\r\n", GetLastError());
		ReleaseMutex(mutex);
	} else Print(text, "Minidump skipped: dump lock unavailable\r\n");
	if (mutex) CloseHandle(mutex);
	CloseHandle(text);
	PruneCrashes();
}

inline LONG CALLBACK OnException(EXCEPTION_POINTERS* exception) noexcept
{
	const auto& e = *exception->ExceptionRecord;
	if (!Fatal(e.ExceptionCode)) return EXCEPTION_CONTINUE_SEARCH;
	const auto rva = reinterpret_cast<ULONG_PTR>(e.ExceptionAddress) - reinterpret_cast<ULONG_PTR>(module);
	if (rva >= imageSize || capturing.test_and_set(std::memory_order_acquire)) return EXCEPTION_CONTINUE_SEARCH;
	// If diagnostics fault on damaged process state, let the original exception reach the host.
	__try {
		if (ModuleAt(e.ExceptionAddress) == module) Capture(exception, rva);
	} __except (EXCEPTION_EXECUTE_HANDLER) {}
	capturing.clear(std::memory_order_release);
	return EXCEPTION_CONTINUE_SEARCH;
}

inline bool Install(int apiMajor, int apiMinor) noexcept
{
	InitOnceExecuteOnce(&pathsOnce, InitPaths, nullptr, nullptr);
	AcquireSRWLockExclusive(&handlerLock);
	if (!handler && *crashesPath && (module = ModuleAt(reinterpret_cast<const void*>(&OnException)))) {
		const auto& nt = ImageHeaders(module);
		imageSize = nt.OptionalHeader.SizeOfImage;
		imageTimestamp = nt.FileHeader.TimeDateStamp;
		snprintf(apiVersion, sizeof apiVersion, "%d.%d", apiMajor, apiMinor);
		ReadHostVersion();
		CreateDirectoryW(crashesPath, nullptr);
		PruneCrashes();
		handler = AddVectoredExceptionHandler(1, OnException);
	}
	const bool installed = handler != nullptr;
	ReleaseSRWLockExclusive(&handlerLock);
	return installed;
}

inline void Remove() noexcept
{
	AcquireSRWLockExclusive(&handlerLock);
	if (handler && RemoveVectoredExceptionHandler(handler)) handler = nullptr;
	ReleaseSRWLockExclusive(&handlerLock);
}
}
