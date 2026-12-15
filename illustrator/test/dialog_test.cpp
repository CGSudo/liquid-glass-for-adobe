// Runs the settings window without Illustrator: applies the "Ice" preset, saves a screenshot, presses OK, then
// checks the values that come back. Build and run with run_test.ps1.
#include "../Source/GlassLogHost.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <thread>
#include <string>

const float kDefaults[kParamCount] = { -45, 0.75f, 80, 16, 20, 3, 30, 0.06f, 1.2f, 1, 1, 1, 0, 0, 24, 8, 0, 1.5f, 0, 40, 24,
	0.32f, 1.2f, 1.5f, 1, 0, 12, 1, 1, 1,
	0, 0, 1, 0.2f, 0, -45, 1, 1, 1, 1, 1, 1,
	0, 0.5f, 18, 0, 0, 0,
	0, 10, 1, 1, 1, 1, 1, 1, 0, 0, 24, 0, 0, 135 };
static int previews = 0;

// Screenshot of the window once the page has drawn, to `out` (BMP).
static void Shoot(const char* out)
{
	Sleep(2500);
	HWND w = FindWindowW(L"SudoLiquidGlassPanel", nullptr);
	if (!w) return;
	RECT r;
	GetWindowRect(w, &r);
	int W = r.right - r.left, H = r.bottom - r.top;
	HDC sdc = GetDC(nullptr), dc = CreateCompatibleDC(sdc);
	HBITMAP bmp = CreateCompatibleBitmap(sdc, W, H);
	SelectObject(dc, bmp);
	PrintWindow(w, dc, 2 /* PW_RENDERFULLCONTENT */);
	BITMAPINFOHEADER bi{ sizeof bi, W, -H, 1, 32, BI_RGB };
	std::string px(size_t(W) * H * 4, '\0');
	GetDIBits(dc, bmp, 0, H, &px[0], (BITMAPINFO*)&bi, DIB_RGB_COLORS);
	BITMAPFILEHEADER fh{ 0x4d42, DWORD(sizeof fh + sizeof bi + px.size()), 0, 0, sizeof fh + sizeof bi };
	if (FILE* f = fopen(out, "wb")) {
		fwrite(&fh, sizeof fh, 1, f);
		fwrite(&bi, sizeof bi, 1, f);
		fwrite(px.data(), 1, px.size(), f);
		fclose(f);
	}
	DeleteObject(bmp);
	DeleteDC(dc);
	ReleaseDC(nullptr, sdc);
}

int main(int argc, char** argv)
{
	constexpr auto logger = glass_log::Config();
	static_assert(logger.tag[0] == 'A' && logger.tag[1] == 'I' && logger.tag[2] == '\0');
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
	float p[kParamCount];
	memcpy(p, kDefaults, sizeof p);
	p[3] = 40; // a size-scaled edge width: presets must keep it
	DialogHost h;
	h.testDataDir = _wgetenv(L"LG_LOG_DIR");
	h.preview = [](const float*, void*) { previews++; };
	h.panelContext = [](void*) { return PanelContext{ true, 2, { 255, 255, 255 } }; };
	h.selfTest = LR"JS(
		try {
			if ($("letters").style.display === "none" || $("row20").parentNode !== $("context")
				|| $("suggestion").textContent !== "Try Smoked" || params[12] !== 0) {
				throw new Error("Panel context did not initialize");
			}
			for (const row of document.querySelectorAll(".row")) {
				const info = row.querySelector(".row-info");
				const entry = info && HELP[info.dataset.setting];
				if (!entry || !entry.text) throw new Error("Missing Illustrator row help");
			}
			document.querySelector('.card[data-name="Ice"]').click();
			$("more").firstElementChild.click();
			const effects = [...document.querySelectorAll("#moreFolders .disclosure")]
				.find((button) => button.lastElementChild.textContent === "Effects");
			effects.click();
			const stroke = effects.nextElementSibling.querySelector('.effect-head [data-setting="stroke-width"]').closest(".row");
			stroke.querySelector(".switch input").click();
			const blend = effects.nextElementSibling.querySelector('[data-setting="inner-glow-blend"]').closest(".row").querySelector("select");
			blend.value = "1";
			blend.dispatchEvent(new Event("change"));
			stroke.scrollIntoView();
			setTimeout(() => $("ok").click(), 4000);
		} catch (error) {
			send("cancel");
			throw error;
		}
	)JS";
	std::thread shot(Shoot, argc > 1 ? argv[1] : "panel.bmp");
	bool ok = RunDialog(p, h);
	shot.join();
	bool opened = false, closed = false, receivedOk = false;
	glass_log::breadcrumbs.Visit([&](auto, DWORD, const glass_log::Breadcrumb& crumb) {
		opened |= !strcmp(crumb.command, "settings window open");
		closed |= !strcmp(crumb.command, "settings window close");
		receivedOk |= !strcmp(crumb.command, "WebView2 message") && !strcmp(crumb.event, "ok");
	});
	printf("AI breadcrumbs: open=%d WebView2 OK=%d close=%d\n", opened, receivedOk, closed);
	printf("ok=%d previews=%d edge=%g tint=%g glow=%g glowSize=%g blend=%g stroke=%g shadow=%g\n", ok, previews, p[3], p[12],
		p[25], p[26], p[30], p[31], p[13]);
	bool pass = opened && receivedOk && closed && ok && previews > 0 && p[3] == 40 && p[12] > 0.34f && p[12] < 0.36f && p[25] > 0.39f && p[26] == 14 &&
		p[30] == 1 && p[31] == 2 && p[13] == 0;
	puts(pass ? "PASS" : "FAIL");
	return pass ? 0 : 1;
}
