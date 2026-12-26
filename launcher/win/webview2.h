/* SPDX-License-Identifier: GPL-3.0-or-later
 * The few WebView2 calls the launcher makes, as COM declares them: each interface's methods in their order, the ones not
 * used as unnamed slots. The control comes with Windows 11 and Edge; WebView2Loader.dll (Microsoft, BSD) finds it. */
#pragma once
#include <unknwn.h>

#define WV_SLOT(n) virtual HRESULT STDMETHODCALLTYPE Slot##n() = 0;
struct WvToken { __int64 value; };
struct WvColor { BYTE a, r, g, b; };

struct WvSettings : IUnknown {
    WV_SLOT(0) WV_SLOT(1) WV_SLOT(2) WV_SLOT(3) WV_SLOT(4) WV_SLOT(5) WV_SLOT(6)
    virtual HRESULT STDMETHODCALLTYPE put_IsStatusBarEnabled(BOOL) = 0;
    WV_SLOT(8)
    virtual HRESULT STDMETHODCALLTYPE put_AreDevToolsEnabled(BOOL) = 0;
    WV_SLOT(10)
    virtual HRESULT STDMETHODCALLTYPE put_AreDefaultContextMenusEnabled(BOOL) = 0;
    WV_SLOT(12) WV_SLOT(13) WV_SLOT(14)
    virtual HRESULT STDMETHODCALLTYPE put_IsZoomControlEnabled(BOOL) = 0;
};
struct WvMessageArgs : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE get_Source(LPWSTR *) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_WebMessageAsJson(LPWSTR *) = 0;
};
struct WvNavigationArgs : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE get_Uri(LPWSTR *) = 0;
    WV_SLOT(1) WV_SLOT(2) WV_SLOT(3) WV_SLOT(4)
    virtual HRESULT STDMETHODCALLTYPE put_Cancel(BOOL) = 0;
};
struct WvView : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE get_Settings(WvSettings **) = 0;
    WV_SLOT(1)
    virtual HRESULT STDMETHODCALLTYPE Navigate(LPCWSTR) = 0;
    WV_SLOT(3)
    virtual HRESULT STDMETHODCALLTYPE add_NavigationStarting(IUnknown *, WvToken *) = 0;
    WV_SLOT(5) WV_SLOT(6) WV_SLOT(7) WV_SLOT(8) WV_SLOT(9) WV_SLOT(10) WV_SLOT(11) WV_SLOT(12) WV_SLOT(13) WV_SLOT(14) WV_SLOT(15)
    WV_SLOT(16) WV_SLOT(17) WV_SLOT(18) WV_SLOT(19) WV_SLOT(20) WV_SLOT(21) WV_SLOT(22) WV_SLOT(23) WV_SLOT(24) WV_SLOT(25)
    WV_SLOT(26) WV_SLOT(27) WV_SLOT(28)
    virtual HRESULT STDMETHODCALLTYPE PostWebMessageAsJson(LPCWSTR) = 0;
    WV_SLOT(30)
    virtual HRESULT STDMETHODCALLTYPE add_WebMessageReceived(IUnknown *, WvToken *) = 0;
};
struct WvController : IUnknown {
    WV_SLOT(0)
    virtual HRESULT STDMETHODCALLTYPE put_IsVisible(BOOL) = 0;
    WV_SLOT(2)
    virtual HRESULT STDMETHODCALLTYPE put_Bounds(RECT) = 0;
    WV_SLOT(4) WV_SLOT(5) WV_SLOT(6) WV_SLOT(7) WV_SLOT(8)
    virtual HRESULT STDMETHODCALLTYPE MoveFocus(int) = 0;
    WV_SLOT(10) WV_SLOT(11) WV_SLOT(12) WV_SLOT(13) WV_SLOT(14) WV_SLOT(15) WV_SLOT(16) WV_SLOT(17) WV_SLOT(18) WV_SLOT(19)
    virtual HRESULT STDMETHODCALLTYPE NotifyParentWindowPositionChanged() = 0;
    virtual HRESULT STDMETHODCALLTYPE Close() = 0;
    virtual HRESULT STDMETHODCALLTYPE get_CoreWebView2(WvView **) = 0;
};
struct WvController4 : WvController {
    /* Controller2 */
    virtual HRESULT STDMETHODCALLTYPE get_DefaultBackgroundColor(WvColor *) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_DefaultBackgroundColor(WvColor) = 0;
    /* Controller3 */
    WV_SLOT(30) WV_SLOT(31) WV_SLOT(32) WV_SLOT(33) WV_SLOT(34) WV_SLOT(35) WV_SLOT(36) WV_SLOT(37)
    /* Controller4 */
    virtual HRESULT STDMETHODCALLTYPE get_AllowExternalDrop(BOOL *) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_AllowExternalDrop(BOOL) = 0;
};
struct WvEnvironment : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CreateCoreWebView2Controller(HWND, IUnknown *) = 0;
};
static const GUID kController4 = { 0x97d418d5, 0xa426, 0x4e49, { 0xa1, 0x51, 0xe1, 0xa1, 0x0f, 0x32, 0x7d, 0x9e } };
static const GUID kOnEnvironment = { 0x4e8a3389, 0xc9d8, 0x4bd2, { 0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x4d } };
static const GUID kOnController = { 0x6c4819f3, 0xc9b7, 0x4260, { 0x81, 0x27, 0xc9, 0xf5, 0xbd, 0xe7, 0xf6, 0x8c } };
static const GUID kOnMessage = { 0x57213f19, 0x00e6, 0x49fa, { 0x8e, 0x07, 0x89, 0x8e, 0xa0, 0x1e, 0xcb, 0xd2 } };
static const GUID kOnNavigation = { 0x9adbe429, 0xf36d, 0x432b, { 0x9d, 0xdc, 0xf8, 0x88, 0x1f, 0xbd, 0x76, 0xe3 } };
typedef HRESULT(STDAPICALLTYPE *WvCreate)(LPCWSTR browser, LPCWSTR data, IUnknown *options, IUnknown *done);

/* every handler has one method, Invoke, with two arguments (an HRESULT is passed as a pointer-sized value) */
struct WvInvoke : IUnknown { virtual HRESULT STDMETHODCALLTYPE Invoke(void *, void *) = 0; };
template <class F> struct WvHandler final : WvInvoke {
    F f;
    GUID own;
    LONG refs = 1;
    WvHandler(const GUID &id, F g) : f(g), own(id) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override {
        if (id != IID_IUnknown && id != own) { *out = nullptr; return E_NOINTERFACE; }
        AddRef();
        *out = this;
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override { LONG n = InterlockedDecrement(&refs); if (!n) delete this; return (ULONG)n; }
    HRESULT STDMETHODCALLTYPE Invoke(void *a, void *b) override { return f(a, b); }
};
template <class F> IUnknown *wv_handler(const GUID &id, F f) { return new WvHandler<F>(id, f); }
