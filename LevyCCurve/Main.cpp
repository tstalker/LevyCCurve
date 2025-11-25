#include "wtaPoint.hpp"

constexpr auto DEPTH(12u);
constexpr auto OFFSET_RATIO(.1);

LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
void DrawLevyCurve(HDC, const wta::iPoint_t&, const wta::iPoint_t&, UINT);
void DrawCenteredFractal(HDC, const RECT&);

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
	const WNDCLASSEXW wc
	{
		.cbSize{sizeof(WNDCLASSEXW)},
		.style{CS_HREDRAW | CS_VREDRAW},
		.lpfnWndProc{WindowProc},
		.cbClsExtra{},
		.cbWndExtra{},
		.hInstance{hInstance},
		.hIcon{LoadIconW(nullptr, IDI_APPLICATION)},
		.hCursor{LoadCursorW(nullptr, IDC_ARROW)},
		.hbrBackground{static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))},
		.lpszMenuName{nullptr},
		.lpszClassName{L"LevyCCurveClass"},
		.hIconSm{nullptr}
	};

	if(!RegisterClassExW(&wc))
	{
		return EXIT_FAILURE;
	}

	const wta::iPoint_t dimensions(800, 600);
	auto hwnd(CreateWindowExW(0, wc.lpszClassName, L"Levy C Curve", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		dimensions.getx(), dimensions.gety(), nullptr, nullptr, hInstance, nullptr));

	if(!hwnd)
	{
		return EXIT_FAILURE;
	}

	ShowWindow(hwnd, nCmdShow);
	UpdateWindow(hwnd);

	MSG msg{};

	while(GetMessageW(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	return static_cast<int>(msg.wParam);
}

void DrawCenteredFractal(HDC hdc, const RECT& rc)
{
	const wta::iPoint_t LeftTop(rc.left, rc.top);
	const wta::iPoint_t RightBottom(rc.right, rc.bottom);
	const auto dimensions(RightBottom - LeftTop);
	constexpr auto ratio(1. - 2. * OFFSET_RATIO);
	const auto size(std::lround(ratio * dimensions.min()));
	const auto dim(dimensions - size);
	const auto offset(dim / 2);
	auto pa(offset);
	pa.addy(size);
	const auto pb(offset + size);

	DrawLevyCurve(hdc, pa, pb, DEPTH);
}

void DrawLevyCurve(HDC hdc, const wta::iPoint_t& p0, const wta::iPoint_t& p1, UINT depth)
{
	if(depth)
	{
		const auto pa(p0 + p1);
		const wta::Point_t fpa(pa);
		const auto pb(p1 - p0);
		wta::Point_t fpb(pb);
		fpb /= std::numbers::sqrt2;
		auto pc(fpb);
		pc.swap();
		pc.sety(-pc.gety());
		auto pd(fpa + pc);
		pd /= 2.;
		const auto ipd(pd.getiPoint());

		DrawLevyCurve(hdc, p0, ipd, depth - 1);
		DrawLevyCurve(hdc, ipd, p1, depth - 1);
	}
	else
	{
		MoveToEx(hdc, p0.getx(), p0.gety(), nullptr);
		LineTo(hdc, p1.getx(), p1.gety());
	}
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	LRESULT ret{};

	switch(msg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	case WM_KEYDOWN:
		if(wParam == VK_ESCAPE)
		{
			PostMessageW(hwnd, WM_CLOSE, wParam, lParam);
		}
		break;

	case WM_PAINT:
	{
		PAINTSTRUCT ps{};
		auto hdc(BeginPaint(hwnd, &ps));

		RECT rc{};
		GetClientRect(hwnd, &rc);

		auto pen(CreatePen(PS_SOLID, 1, wta::WHITE));
		auto oldPen(SelectObject(hdc, pen));

		DrawCenteredFractal(hdc, rc);

		SelectObject(hdc, oldPen);
		DeleteObject(pen);
		EndPaint(hwnd, &ps);
		break;
	}

	case WM_SIZE:
		InvalidateRect(hwnd, nullptr, TRUE);
		break;

	default:
		ret = DefWindowProcW(hwnd, msg, wParam, lParam);
	}

	return ret;
}
