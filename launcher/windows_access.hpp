// ROCLIC
#pragma once
#include <atomic>
#include <commctrl.h>
#include <new>
#include <uiautomation.h>

namespace vimp {
class AccessibleName final : public IRawElementProviderSimple {
    std::atomic<ULONG> references_{1};
    HWND window_;
    const wchar_t *label_;

  public:
    AccessibleName(HWND window, const wchar_t *label) : window_(window), label_(label) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **result) override {
        if (!result)
            return E_POINTER;
        *result = nullptr;
        if (id != IID_IUnknown && id != IID_IRawElementProviderSimple)
            return E_NOINTERFACE;
        *result = static_cast<IRawElementProviderSimple *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++references_; }
    ULONG STDMETHODCALLTYPE Release() override {
        auto count = --references_;
        if (!count)
            delete this;
        return count;
    }
    HRESULT STDMETHODCALLTYPE get_ProviderOptions(ProviderOptions *options) override {
        *options = ProviderOptions_ServerSideProvider;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetPatternProvider(PATTERNID, IUnknown **pattern) override {
        *pattern = nullptr;
        return S_OK;
    }
    // ROCLIC
    HRESULT STDMETHODCALLTYPE GetPropertyValue(PROPERTYID id, VARIANT *value) override {
        VariantInit(value);
        if (id == UIA_NamePropertyId) {
            value->vt = VT_BSTR;
            value->bstrVal = SysAllocString(label_);
            if (!value->bstrVal)
                return E_OUTOFMEMORY;
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_HostRawElementProvider(IRawElementProviderSimple **host) override {
        return UiaHostProviderFromHwnd(window_, host);
    }
};

inline LRESULT CALLBACK accessible_control(HWND control, UINT message, WPARAM wparam,
                                           LPARAM lparam, UINT_PTR id, DWORD_PTR data) {
    if (message == WM_GETOBJECT && static_cast<LONG>(lparam) == UiaRootObjectId) {
        auto provider = new (std::nothrow) AccessibleName(control, reinterpret_cast<const wchar_t *>(data));
        if (provider) {
            auto result = UiaReturnRawElementProvider(control, wparam, lparam, provider);
            provider->Release();
            return result;
        }
    }
    if (message == WM_NCDESTROY) {
        UiaReturnRawElementProvider(control, 0, 0, nullptr);
        RemoveWindowSubclass(control, accessible_control, id);
    }
    return DefSubclassProc(control, message, wparam, lparam);
}
} // namespace vimp
// ROCLIC
