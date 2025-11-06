#include <windows.h>
#include <strsafe.h>
#include <cmath>

#include "SimConnect.h"

constexpr UINT WM_SIMCONNECT = WM_USER + 0x0400;

constexpr int clientW = 400;
constexpr int clientH = 400;

HANDLE  hSimConnect = NULL;
HWND hWnd = NULL;
HFONT hFont = NULL;

float fSimSpeed = std::nanf("");

void CALLBACK Dispatch(SIMCONNECT_RECV* pData, DWORD cbData, void* pContext) {

	switch (pData->dwID)
	{
	case SIMCONNECT_RECV_ID_EVENT_FRAME:
	{
		float fNewSimSpeed = ((SIMCONNECT_RECV_EVENT_FRAME*)pData)->fSimSpeed;
		if (fNewSimSpeed != fSimSpeed)
		{
			fSimSpeed = fNewSimSpeed;
			InvalidateRect(hWnd, NULL, TRUE);
		}
	}
	break;
	case SIMCONNECT_RECV_ID_QUIT:
		PostMessage(hWnd, WM_CLOSE, 0, 0);
		break;
	default:
		break;
	}

}

void TeardownSimConnect()
{
	if (hSimConnect)
	{
		SimConnect_UnsubscribeFromSystemEvent(hSimConnect, 0);
		SimConnect_Close(hSimConnect);
		hSimConnect = NULL;
	}
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);

		// Fill background white
		RECT r;
		GetClientRect(hWnd, &r);
		HBRUSH white = (HBRUSH)GetStockObject(WHITE_BRUSH);
		FillRect(hdc, &r, white);

		HFONT oldFont = (HFONT)SelectObject(hdc, hFont);
		SetBkMode(hdc, TRANSPARENT);

		if (std::isnan(fSimSpeed) || fSimSpeed < 0.f || fSimSpeed > 1024.f)
		{
			SetTextColor(hdc, RGB(255, 0, 0));
			DrawTextW(hdc, L"N/A", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		}
		else
		{
			fSimSpeed == 1.0 ? SetTextColor(hdc, RGB(0, 160, 0)) : SetTextColor(hdc, RGB(0, 0, 0));
			char buf[8] = {};
			int len = 0;

			if (fSimSpeed >= 1.f)
				len = sprintf_s(buf, sizeof(buf), "%.f", fSimSpeed);
			else
				len = sprintf_s(buf, sizeof(buf), "1/%.f", 1.0f / fSimSpeed);

			DrawTextA(hdc, buf, len, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		}
		SelectObject(hdc, oldFont);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_SIZE:
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	case WM_DESTROY:
		TeardownSimConnect();
		PostQuitMessage(0);
		return 0;

	case WM_SIMCONNECT:
		SimConnect_CallDispatch(hSimConnect, Dispatch, NULL);
		break;
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPSTR lpCmdLine,
	_In_ int nShowCmd) {
	const wchar_t CLASS_NAME[] = L"SimRateViewer";



	WNDCLASS wc = {};
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = CLASS_NAME;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

	RegisterClass(&wc);

	DWORD style = WS_OVERLAPPEDWINDOW;
	RECT rc = { 0, 0, clientW, clientH };
	AdjustWindowRect(&rc, style, FALSE);
	int winW = rc.right - rc.left;
	int winH = rc.bottom - rc.top;

	hWnd = CreateWindowEx(
		0,
		CLASS_NAME,
		L"Sim Rate Viewer",
		style,
		CW_USEDEFAULT, CW_USEDEFAULT, winW, winH,
		nullptr,
		nullptr,
		hInstance,
		nullptr
	);

	if (!hWnd) return 0;

	if (SUCCEEDED(SimConnect_Open(&hSimConnect, "Sim Rate Viewer", hWnd, WM_SIMCONNECT, 0, 0)))
	{
		SimConnect_SubscribeToSystemEvent(hSimConnect, 0, "Frame");

		hFont = CreateFontW(-120, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
			CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

		ShowWindow(hWnd, nShowCmd);
		// Message loop
		MSG msg;
		while (GetMessage(&msg, nullptr, 0, 0)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		DeleteObject(hFont);
		TeardownSimConnect();

		return (int)msg.wParam;
	}
	MessageBoxA(NULL, "Could not connect to MSFS via SimConnect", "Sim Rate Viewer", MB_OK);
	return 1;
}
