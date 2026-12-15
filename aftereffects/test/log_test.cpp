#ifdef LG_LOG_AI_TEST
#include "GlassLog.h"
namespace glass_log {
constexpr Host Config() noexcept { return { "AI", L"ai", "Liquid Glass", "1.2.3" }; }
}
#else
#include "../Source/GlassLogHost.h"
#endif
#include <string>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); return 1; } } while (0)

__declspec(noinline) static void NullWrite(volatile LONG* address)
{
	*address = 1;
}

__declspec(noinline) static DWORD HandleFault(bool local)
{
	__try {
		if (local) {
			LONG* volatile address = nullptr;
			NullWrite(address);
		} else RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return GetExceptionCode();
	}
	return 0;
}

int main(int argc, char** argv)
{
	using namespace glass_log;
	wchar_t root[MAX_PATH];
	const DWORD length = GetEnvironmentVariableW(L"LG_LOG_DIR", root, MAX_PATH);
	CHECK(length > 0 && length < MAX_PATH);
	if (argc == 2 && !strcmp(argv[1], "--crash")) {
		PrepareThread();
		CHECK(Install(1, 2));
		CHECK(Install(1, 2));
		CHECK(HandleFault(false) == EXCEPTION_ACCESS_VIOLATION);
		Record({ "PF_Cmd_EVENT", 15, 1920, 1080, 1920, 1080, 32, 110, "draw", "Lens", "control", 3 });
#ifdef LG_LOG_AI_TEST
		Breadcrumb entry{ "Plug-in message" };
		strcpy_s(entry.caller, "Live Effect");
		strcpy_s(entry.selectorName, "Go");
		Record(entry);
		Breadcrumb render{ "lg_render" };
		render.artWidthPt = 125.5;
		render.artHeightPt = 60;
		render.width = 251;
		render.height = 120;
		render.params = 62;
		Record(render);
#endif
		CHECK(HandleFault(true) == EXCEPTION_ACCESS_VIOLATION);
		Remove();
		CHECK(HandleFault(true) == EXCEPTION_ACCESS_VIOLATION);
		puts("SEH handled local and foreign exceptions");
		return 0;
	}

	const SYSTEMTIME time{2026, 12, 2, 15, 5, 4, 3, 2};
	char line[256];
	CHECK(FormatLine(line, sizeof line, time, 123, 456, Level::Warn, "message\r\ncontinued") > 0);
	char expected[256];
#ifdef LG_LOG_AI_TEST
	snprintf(expected, sizeof expected, "2026-12-15T05:04:03.002Z pid=123 tid=456 warn Liquid Glass 1.2.3 message  continued\r\n");
	const wchar_t* activeName = L"ai.log", *rotatedName = L"ai.1.log";
#else
	snprintf(expected, sizeof expected, "2026-12-15T05:04:03.002Z pid=123 tid=456 warn " LG_NAME " " LG_VERSION " message  continued\r\n");
	const wchar_t* activeName = L"ae.log", *rotatedName = L"ae.1.log";
#endif
	CHECK(!strcmp(line, expected));
	Level level = Level::Info;
	CHECK(ReadLevel("\xef\xbb\xbf  DeBuG\r\n", level) && level == Level::Debug);
	CHECK(!ReadLevel("verbose", level));

	Ring ring;
	for (int i = 0; i < 100; ++i) ring.Push({ "render", i });
	size_t count = 0;
	bool ordered = true;
	ring.Visit([&](auto seq, DWORD tid, const Breadcrumb& crumb) {
		ordered &= seq == 101 - kCapacity + count && crumb.selector == int(seq) - 1 && tid == GetCurrentThreadId();
		++count;
	});
	CHECK(ordered && count == kCapacity);

	InitOnceExecuteOnce(&pathsOnce, InitPaths, nullptr, nullptr);
	CHECK(logLevel == Level::Warn);
	wchar_t expectedPath[MAX_PATH];
	swprintf_s(expectedPath, L"%ls\\%ls", root, activeName);
	CHECK(!wcscmp(logPath, expectedPath));
	swprintf_s(expectedPath, L"%ls\\%ls", root, rotatedName);
	CHECK(!wcscmp(rotatedPath, expectedPath));
	const HANDLE existing = CreateFileW(logPath, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
	CHECK(existing != INVALID_HANDLE_VALUE);
	LARGE_INTEGER size{};
	size.QuadPart = kLogBytes;
	const BOOL setSize = SetFilePointerEx(existing, size, nullptr, FILE_BEGIN) && SetEndOfFile(existing);
	CloseHandle(existing);
	CHECK(setSize);
	Write(Level::Info, "below threshold");
	CHECK(GetFileAttributesW(rotatedPath) == INVALID_FILE_ATTRIBUTES);
	Write(Level::Warn, "rotation marker");
	WIN32_FILE_ATTRIBUTE_DATA attrs{};
	CHECK(GetFileAttributesExW(rotatedPath, GetFileExInfoStandard, &attrs) && attrs.nFileSizeLow == kLogBytes);
	const HANDLE current = CreateFileW(logPath, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	CHECK(current != INVALID_HANDLE_VALUE);
	char content[256]{};
	DWORD read = 0;
	const BOOL gotLine = ReadFile(current, content, sizeof content - 1, &read, nullptr);
	CloseHandle(current);
	CHECK(gotLine && strstr(content, " warn ") && strstr(content, "rotation marker\r\n") && !strstr(content, "below threshold"));
	puts("log format, threshold, rotation and breadcrumb order passed");
	return 0;
}
