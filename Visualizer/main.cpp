#define _WIN32_DCOM
#include <windows.h>
#include <wbemidl.h>
#include <comdef.h>
#include <iostream>
#include <string>
#pragma comment(lib, "wbemuuid.lib")

void display(IWbemServices* svc, const wchar_t* title, const wchar_t* query,
             const wchar_t* const* fields, size_t count) {
    std::wcout << L"\n=== " << title << L" ===\n";
    IEnumWbemClassObject* items = nullptr;
    HRESULT hr = svc->ExecQuery(_bstr_t(L"WQL"), _bstr_t(query),
        WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &items);
    if (FAILED(hr) || !items) { std::wcout << L"Unavailable\n"; return; }
    IWbemClassObject* item = nullptr;
    ULONG returned = 0;
    while (SUCCEEDED(items->Next(WBEM_INFINITE, 1, &item, &returned)) && returned) {
        for (size_t i = 0; i < count; ++i) {
            VARIANT v; VariantInit(&v);
            std::wcout << fields[i] << L": ";
            if (SUCCEEDED(item->Get(fields[i], 0, &v, nullptr, nullptr)) && v.vt != VT_NULL && v.vt != VT_EMPTY) {
                _variant_t val(v);
                try { std::wcout << static_cast<const wchar_t*>(_bstr_t(val)); }
                catch (...) { std::wcout << L"(unavailable)"; }
            } else {
                std::wcout << L"(unavailable)";
            }
            std::wcout << L"\n";
            VariantClear(&v);
        }
        item->Release();
        item = nullptr;
    }
    items->Release();
}

int wmain() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) return 1;
    hr = CoInitializeSecurity(nullptr, -1, nullptr, nullptr, RPC_C_AUTHN_LEVEL_DEFAULT,
        RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE, nullptr);
    if (FAILED(hr) && hr != RPC_E_TOO_LATE) { CoUninitialize(); return 1; }
    IWbemLocator* locator = nullptr;
    hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
        IID_IWbemLocator, reinterpret_cast<void**>(&locator));
    if (FAILED(hr)) { CoUninitialize(); return 1; }
    IWbemServices* service = nullptr;
    hr = locator->ConnectServer(_bstr_t(L"ROOT\\CIMV2"), nullptr, nullptr,
        nullptr, 0, nullptr, nullptr, &service);
    if (SUCCEEDED(hr)) {
        hr = CoSetProxyBlanket(service, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE,
            nullptr, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
            nullptr, EOAC_NONE);
        if (SUCCEEDED(hr)) {
            const wchar_t* system[] = {L"Manufacturer", L"Model"};
            display(service, L"Computer", L"SELECT Manufacturer,Model FROM Win32_ComputerSystem", system, 2);
            const wchar_t* bios[] = {L"Manufacturer", L"SerialNumber", L"SMBIOSBIOSVersion"};
            display(service, L"BIOS", L"SELECT Manufacturer,SerialNumber,SMBIOSBIOSVersion FROM Win32_BIOS", bios, 3);
            const wchar_t* board[] = {L"Manufacturer", L"Product", L"SerialNumber"};
            display(service, L"Motherboard", L"SELECT Manufacturer,Product,SerialNumber FROM Win32_BaseBoard", board, 3);
            const wchar_t* uuid[] = {L"UUID"};
            display(service, L"UUID", L"SELECT UUID FROM Win32_ComputerSystemProduct", uuid, 1);
            const wchar_t* disk[] = {L"Model", L"SerialNumber"};
            display(service, L"Disks", L"SELECT Model,SerialNumber FROM Win32_DiskDrive", disk, 2);
            const wchar_t* net[] = {L"Name", L"MACAddress"};
            display(service, L"Network adapters", L"SELECT Name,MACAddress FROM Win32_NetworkAdapter WHERE MACAddress IS NOT NULL", net, 2);
        }
        service->Release();
    }
    locator->Release();
    CoUninitialize();
    std::wcout << L"\nRead only. Press Enter to exit...\n";
    std::wstring ignored; std::getline(std::wcin, ignored);
    return 0;
}
