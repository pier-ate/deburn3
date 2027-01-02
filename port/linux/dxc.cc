// The Linux build: Microsoft's shader compiler in process, for port/gfx/shadercache.cpp. Ordinary Linux code: the library's interface is
// C++ with Linux' calling convention and 4-byte wchar_t.
#include <dxc/dxcapi.h>

#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <string>

// HLSL -> SPIR-V. 1: compiled, *data stays valid until this thread's next call; 0: the compiler refused it; -1: there is no compiler
extern "C" int b3dxc_compile(const char *library, const char *profile, const char *hlsl, int spirv, const uint8_t **data, size_t *size)
{
    static DxcCreateInstanceProc create = [&] {
        void *m = dlopen(library, RTLD_NOW | RTLD_LOCAL);
        if (!m)
            fprintf(stderr, "deburn3: shader cache: %s; the dxc program compiles out of process\n", dlerror());
        return m ? (DxcCreateInstanceProc)dlsym(m, "DxcCreateInstance") : nullptr;
    }();
    static thread_local IDxcCompiler3 *compiler;        // one each: its objects are not for several threads at once
    static thread_local IDxcBlob *last;
    if (!create || (!compiler && FAILED(create(CLSID_DxcCompiler, IID_PPV_ARGS(&compiler)))))
        return -1;
    std::wstring target(profile, profile + strlen(profile));
    const wchar_t *args[16];
    unsigned n = 0;
    if (spirv)
        for (const wchar_t *a : {L"-spirv", L"-fspv-target-env=vulkan1.1", L"-fvk-use-dx-layout"})
            args[n++] = a;
    for (const wchar_t *a : {L"-T", target.c_str(), L"-E", L"main", L"-O3"})
        args[n++] = a;
    DxcBuffer source = {hlsl, strlen(hlsl), DXC_CP_UTF8};
    IDxcResult *r = nullptr;
    if (FAILED(compiler->Compile(&source, args, n, nullptr, IID_PPV_ARGS(&r))) || !r)
        return -1;
    HRESULT status = E_FAIL;
    r->GetStatus(&status);
    if (last) {
        last->Release();
        last = nullptr;
    }
    if (SUCCEEDED(status))
        r->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&last), nullptr);
    if (!last || !last->GetBufferSize()) {
        IDxcBlobUtf8 *text = nullptr;
        r->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&text), nullptr);
        if (text) {
            fprintf(stderr, "deburn3: shader cache: %s\n", text->GetStringPointer());
            text->Release();
        }
        r->Release();
        return 0;
    }
    r->Release();
    *data = (const uint8_t *)last->GetBufferPointer();
    *size = last->GetBufferSize();
    return 1;
}
